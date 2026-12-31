#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "DSP/AmpCore.h"
#include "DSP/NoiseGate.h"
#include <array>
#include <atomic>

class MonolithAudioProcessor final : public juce::AudioProcessor
{
public:
    MonolithAudioProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                     { return true; }
    const juce::String getName() const override         { return "MONOLITH"; }
    bool acceptsMidi() const override                   { return false; }
    bool producesMidi() const override                  { return false; }
    double getTailLengthSeconds() const override        { return 0.5; }
    int getNumPrograms() override                       { return 1; }
    int getCurrentProgram() override                    { return 0; }
    void setCurrentProgram (int) override               {}
    const juce::String getProgramName (int) override    { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    bool loadImpulseResponse (const juce::File&);
    void clearImpulseResponse();
    juce::String getImpulseResponseName() const;

    juce::AudioProcessorValueTreeState apvts;

    // Lecturas para la interfaz (sin bloqueos)
    std::array<std::atomic<float>, 2> inputPeak {}, outputPeak {};
    std::atomic<float> gateReductionDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void installImpulseResponse (const juce::File&);
    mono::AmpSettings readSettings() const;

    // Un canal completo e independiente (L o R)
    struct Channel
    {
        explicit Channel (juce::dsp::ConvolutionMessageQueue& q) : cab (q) {}

        mono::NoiseGate gate;
        juce::dsp::Oversampling<float> oversampling { 1, 2,   // 2 etapas = 4x
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
        mono::AmpCore amp;
        juce::dsp::Convolution cab;
        mono::Biquad fallbackHp, fallbackLp1, fallbackLp2;    // usado si no hay IR
    };

    juce::dsp::ConvolutionMessageQueue irQueue;              // debe declararse antes que los canales
    std::array<std::unique_ptr<Channel>, 2> channels;

    juce::CriticalSection irLock;                            // nunca se toma en processBlock
    std::atomic<bool> hasIr { false };
    juce::SmoothedValue<float> outputGain;
    int maxBlock = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonolithAudioProcessor)
};
