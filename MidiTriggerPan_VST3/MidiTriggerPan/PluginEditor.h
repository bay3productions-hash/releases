#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class Analog80sLookAndFeel : public juce::LookAndFeel_V4
{
public:
    Analog80sLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;
};

class MidiTriggerPanEditor : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit MidiTriggerPanEditor (MidiTriggerPanProcessor&);
    ~MidiTriggerPanEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawScrew (juce::Graphics& g, float cx, float cy) const;
    void drawPanMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const;

    MidiTriggerPanProcessor& processorRef;
    Analog80sLookAndFeel analogLookAndFeel;

    juce::ComboBox modeSelector;
    juce::Slider widthKnob;
    juce::Slider glideKnob;
    juce::Slider noteKnob;

    juce::Label modeLabel, widthLabel, glideLabel, noteLabel;

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboBoxAttachment> modeAttachment;
    std::unique_ptr<SliderAttachment>   widthAttachment;
    std::unique_ptr<SliderAttachment>   glideAttachment;
    std::unique_ptr<SliderAttachment>   noteAttachment;

    float displayedPan = 0.0f;
    float trigLedBrightness = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiTriggerPanEditor)
};
