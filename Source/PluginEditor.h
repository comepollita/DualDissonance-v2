#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DualDissonanceAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit DualDissonanceAudioProcessorEditor (DualDissonanceAudioProcessor&);
    ~DualDissonanceAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    DualDissonanceAudioProcessor& processor;
    juce::Image background;
    struct InvisibleKnobLookAndFeel : juce::LookAndFeel_V4
    {
        void drawRotarySlider (juce::Graphics&, int, int, int, int, float,
                               float, float, juce::Slider&) override {}
    } lookAndFeel;

    juce::Slider downPitch, downMix, masterMix, upPitch, upMix, rate, amount;
    juce::ToggleButton syncButton;
    juce::ComboBox divisionBox;
    juce::TextButton editDown { "EDITAR DOWN" }, editUp { "EDITAR UP" };
    juce::Label downInfo, upInfo;
    juce::String voice { "DOWN" };
    void selectVoice (const juce::String&);
    juce::Slider inputFader, inputKnob;
    juce::Label inputTitle, inputValue, inputMixValue;
    juce::TextButton satButton { "SATURACION" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aInputPitch, aInputMix;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aSaturation;
    bool boundSync = false;
    struct Watcher : juce::Timer { std::function<void()> tick; void timerCallback() override { tick(); } } watcher;
    juce::Label downPitchValue, downMixValue, masterValue, upPitchValue, upMixValue, rateValue, amountValue;

    std::unique_ptr<SliderAttachment> aDownPitch, aDownMix, aMaster, aUpPitch, aUpMix, aRate, aAmount;
    std::unique_ptr<ButtonAttachment> aSync;
    std::unique_ptr<ComboAttachment> aDivision;

    void styleSlider (juce::Slider&, juce::Label&, const juce::String& suffix);
    void updateReadouts();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DualDissonanceAudioProcessorEditor)
};
