#pragma once
#include "PluginProcessor.h"
#include "MonolithLookAndFeel.h"

// Todo se dibuja en las coordenadas de la maqueta (x 42..1302, y 47..699)
class MonolithPanel final : public juce::Component, private juce::Timer
{
public:
    explicit MonolithPanel (MonolithAudioProcessor&);
    ~MonolithPanel() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void chooseImpulseResponse();

    // Fondo estatico cacheado en una imagen
    struct Chassis final : juce::Component
    {
        Chassis() { setBufferedToImage (true); setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics&) override;
    };

    struct CabButton final : juce::Button
    {
        CabButton() : juce::Button ("CAB") {}
        void paintButton (juce::Graphics&, bool, bool) override;
        using juce::Button::clicked;
        void clicked (const juce::ModifierKeys&) override;
        std::function<void()> onLoad, onRemove;
        bool lit = false;
    };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    MonolithAudioProcessor& processor;
    MonolithLookAndFeel look;
    Chassis chassis;
    juce::TooltipWindow tooltips { this };

    std::array<juce::Slider, 9> knobs;
    std::array<std::unique_ptr<SliderAttachment>, 9> knobAttachments;
    juce::Slider voicing;
    std::unique_ptr<SliderAttachment> voicingAttachment;
    juce::ToggleButton power, standby, active;
    std::unique_ptr<ButtonAttachment> powerAttachment, standbyAttachment, activeAttachment;

    CabButton cab;
    juce::Label irName;
    std::unique_ptr<juce::FileChooser> chooser;

    std::array<float, 2> inLevel {}, outLevel {};
    float gateLed = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonolithPanel)
};

class MonolithAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit MonolithAudioProcessorEditor (MonolithAudioProcessor&);
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff15161a)); }
    void resized() override;

private:
    MonolithPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonolithAudioProcessorEditor)
};
