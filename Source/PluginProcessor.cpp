#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const juce::Identifier irPathId { "irPath" };
}

MonolithAudioProcessor::MonolithAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MONOLITH", createLayout())
{
    for (auto& c : channels)
        c = std::make_unique<Channel> (irQueue);
}

juce::AudioProcessorValueTreeState::ParameterLayout MonolithAudioProcessor::createLayout()
{
    using Float = juce::AudioParameterFloat;
    using Bool = juce::AudioParameterBool;
    using ID = juce::ParameterID;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto knob = [&layout] (const char* id, const char* name, float def)
    {
        layout.add (std::make_unique<Float> (ID { id, 1 }, name,
                                             juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), def));
    };

    juce::NormalisableRange<float> gateRange (-80.0f, 0.0f, 0.1f);
    gateRange.setSkewForCentre (-50.0f);
    layout.add (std::make_unique<Float> (ID { "gate", 1 }, "Noise Reduction", gateRange, -60.0f,
                                         juce::AudioParameterFloatAttributes().withLabel ("dB")));
    knob ("overdrive", "Overdrive", 10.0f);
    layout.add (std::make_unique<Bool> (ID { "odActive", 1 }, "Overdrive Active", true));
    knob ("gain", "Gain", 6.5f);
    knob ("bass", "Bass", 5.0f);
    knob ("mid", "Mid", 4.5f);
    knob ("treble", "Treble", 5.5f);
    knob ("presence", "Presence", 5.0f);
    knob ("master", "Master", 5.0f);
    layout.add (std::make_unique<Float> (ID { "output", 1 }, "Output",
                                         juce::NormalisableRange<float> (-60.0f, 12.0f, 0.1f, 2.0f), -12.0f,
                                         juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ID { "voicing", 1 }, "Voicing",
                                         juce::StringArray { "Raw", "Vintage", "Modern" }, 2));
    layout.add (std::make_unique<Bool> (ID { "power", 1 }, "Power", true));
    layout.add (std::make_unique<Bool> (ID { "standby", 1 }, "Standby (On = suena)", true));
    return layout;
}

mono::AmpSettings MonolithAudioProcessor::readSettings() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    mono::AmpSettings s;
    s.overdrive = v ("overdrive") * 0.1f;
    s.odActive  = v ("odActive") > 0.5f;
    s.gain      = v ("gain") * 0.1f;
    s.bass      = v ("bass") * 0.1f;
    s.mid       = v ("mid") * 0.1f;
    s.treble    = v ("treble") * 0.1f;
    s.presence  = v ("presence") * 0.1f;
    s.master    = v ("master") * 0.1f;
    s.voicing   = static_cast<mono::Voicing> (juce::roundToInt (v ("voicing")));
    return s;
}

bool MonolithAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MonolithAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl (irLock);
    maxBlock = juce::jmax (1, samplesPerBlock);

    // Cargar antes de prepare() garantiza que el IR este activo desde el primer bloque
    const juce::File ir (apvts.state.getProperty (irPathId).toString());
    if (hasIr && ir.existsAsFile())
        installImpulseResponse (ir);

    const auto settings = readSettings();
    const juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (maxBlock), 1 };

    for (auto& c : channels)
    {
        c->oversampling.initProcessing (static_cast<size_t> (maxBlock));
        c->gate.prepare (sampleRate);
        c->amp.prepare (sampleRate * 4.0, settings);
        c->cab.prepare (spec);
        c->fallbackHp.highPass (sampleRate, 75.0);
        c->fallbackLp1.lowPass (sampleRate, juce::jmin (5200.0, sampleRate * 0.45), 0.9);
        c->fallbackLp2.lowPass (sampleRate, juce::jmin (6500.0, sampleRate * 0.45), 0.6);
    }

    setLatencySamples (juce::roundToInt (channels[0]->oversampling.getLatencyInSamples()));
    outputGain.reset (sampleRate, 0.02);
    outputGain.setCurrentAndTargetValue (0.0f);   // fundido de entrada
    reset();
}

void MonolithAudioProcessor::reset()
{
    for (auto& c : channels)
    {
        c->gate.reset(); c->oversampling.reset(); c->amp.reset(); c->cab.reset();
        c->fallbackHp.reset(); c->fallbackLp1.reset(); c->fallbackLp2.reset();
    }
}

void MonolithAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || maxBlock == 0 || total == 0)
    {
        buffer.clear();
        return;
    }

    const auto settings = readSettings();
    const float threshold = apvts.getRawParameterValue ("gate")->load();
    const bool live = apvts.getRawParameterValue ("power")->load() > 0.5f
                   && apvts.getRawParameterValue ("standby")->load() > 0.5f;
    outputGain.setTargetValue (live ? juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load(), -60.0f)
                                    : 0.0f);
    const bool useIr = hasIr.load();
    float reduction = 0.0f;

    for (size_t ch = 0; ch < 2; ++ch)
    {
        auto& c = *channels[ch];
        float* data = buffer.getWritePointer (static_cast<int> (ch));
        inputPeak[ch].store (buffer.getMagnitude (static_cast<int> (ch), 0, total));
        c.gate.setThreshold (threshold);
        c.amp.apply (settings);

        // Por trozos: tolera hosts que envian bloques mayores de lo anunciado
        for (int start = 0; start < total; start += maxBlock)
        {
            const int n = juce::jmin (maxBlock, total - start);

            for (int i = start; i < start + n; ++i)
                data[i] = c.gate.process (std::isfinite (data[i]) ? data[i] : 0.0f);

            float* pointers[] { data + start };
            juce::dsp::AudioBlock<float> block (pointers, 1, static_cast<size_t> (n));

            auto up = c.oversampling.processSamplesUp (block);
            c.amp.process (up.getChannelPointer (0), static_cast<int> (up.getNumSamples()));
            c.oversampling.processSamplesDown (block);

            if (useIr)
                c.cab.process (juce::dsp::ProcessContextReplacing<float> (block));
            else
                for (int i = start; i < start + n; ++i)
                    data[i] = c.fallbackLp2.process (c.fallbackLp1.process (c.fallbackHp.process (data[i])));
        }

        reduction = juce::jmax (reduction, c.gate.getReductionDb());
    }

    // Misma rampa de salida para ambos canales
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (1);
    for (int i = 0; i < total; ++i)
    {
        const float g = outputGain.getNextValue();
        left[i] *= g;
        right[i] *= g;
    }

    for (int ch = 0; ch < 2; ++ch)
        outputPeak[static_cast<size_t> (ch)].store (buffer.getMagnitude (ch, 0, total));
    gateReductionDb.store (reduction);
}

void MonolithAudioProcessor::installImpulseResponse (const juce::File& file)
{
    for (auto& c : channels)
        c->cab.loadImpulseResponse (file, juce::dsp::Convolution::Stereo::no,
                                    juce::dsp::Convolution::Trim::yes, 0,
                                    juce::dsp::Convolution::Normalise::yes);
}

bool MonolithAudioProcessor::loadImpulseResponse (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));

    // Rechaza archivos ilegibles, vacios o de mas de 10 s
    if (reader == nullptr || reader->lengthInSamples <= 0
        || static_cast<double> (reader->lengthInSamples) > reader->sampleRate * 10.0)
        return false;

    const juce::ScopedLock sl (irLock);
    apvts.state.setProperty (irPathId, file.getFullPathName(), nullptr);
    installImpulseResponse (file);   // la lectura y preparacion van en el hilo de la cola
    hasIr = true;
    return true;
}

void MonolithAudioProcessor::clearImpulseResponse()
{
    const juce::ScopedLock sl (irLock);
    hasIr = false;
    apvts.state.removeProperty (irPathId, nullptr);
}

juce::String MonolithAudioProcessor::getImpulseResponseName() const
{
    const auto path = apvts.state.getProperty (irPathId).toString();
    if (path.isEmpty())
        return "IR: (filtro interno)";

    const juce::File file (path);
    if (! file.existsAsFile())
        return "IR no encontrado: " + file.getFileName();
    return "IR: " + file.getFileName();
}

void MonolithAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MonolithAudioProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));

    const auto path = apvts.state.getProperty (irPathId).toString();
    hasIr = false;
    if (path.isNotEmpty() && juce::File::isAbsolutePath (path))
        loadImpulseResponse (juce::File (path));
}

juce::AudioProcessorEditor* MonolithAudioProcessor::createEditor() { return new MonolithAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()            { return new MonolithAudioProcessor(); }
