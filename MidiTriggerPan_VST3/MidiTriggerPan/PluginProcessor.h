#pragma once
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

class MidiTriggerPanProcessor : public juce::AudioProcessor
{
public:
    MidiTriggerPanProcessor();
    ~MidiTriggerPanProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MIDI Trigger Pan"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Lock-free telemetry for the 60 FPS 80s Analog GUI
    std::atomic<float> currentPanUI { 0.0f };
    std::atomic<bool> midiTriggeredUI { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void handleTrigger (int midiNote, float width);

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPan { 0.0f };
    float currentSide = 1.0f;
    double currentSampleRate = 44100.0;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiTriggerPanProcessor)
};
