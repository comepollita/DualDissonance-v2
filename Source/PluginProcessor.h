#pragma once
#include <JuceHeader.h>

class DualDissonanceAudioProcessor : public juce::AudioProcessor
{
public:
    DualDissonanceAudioProcessor();
    ~DualDissonanceAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DUAL DISSONANCE"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct Voice
    {
        double phase = 0.0, lfo = 0.0, lfoHz = 1.0;
        juce::SmoothedValue<float> pitch, mix, amount;
    };
    Voice down, up;
    std::array<std::vector<float>, 2> delay;
    int writePos = 0;
    float window = 2048.0f;
    double sr = 44100.0;
    juce::SmoothedValue<float> master;

    float param (const juce::String& id) const { return parameters.getRawParameterValue (id)->load(); }
    float readVoice (const std::vector<float>&, double phase) const;
    // Efecto de entrada (antes de todo) y saturación de salida.
    std::array<std::vector<float>, 2> inputDelay;
    double inputPhase = 0.0;
    juce::SmoothedValue<float> inputPitch, inputMix, saturation;
    std::array<juce::IIRFilter, 2> bandHigh, bandLow, dcBlock;
    void updateVoice (Voice&, const juce::String& prefix);
    double nextRatio (Voice&);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DualDissonanceAudioProcessor)
};
