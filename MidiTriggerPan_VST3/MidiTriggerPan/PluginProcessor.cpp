#include "PluginProcessor.h"
#include "PluginEditor.h"

MidiTriggerPanProcessor::MidiTriggerPanProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MidiTriggerPanProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "mode", 1 }, "Trigger Mode",
        juce::StringArray { "Ping-Pong (L/R)", "Random Position", "Note Pitch (Low=L, High=R)" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "width", 1 }, "Pan Width",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "smoothMs", 1 }, "Glide Time (ms)",
        juce::NormalisableRange<float> (1.0f, 500.0f, 0.5f, 0.4f), 25.0f));

    params.push_back (std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { "filterNote", 1 }, "Trigger Note (-1 = Any)", -1, 127, -1));

    return { params.begin(), params.end() };
}

bool MidiTriggerPanProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo())
        return false;
    return (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void MidiTriggerPanProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    const float smoothSec = apvts.getRawParameterValue ("smoothMs")->load() * 0.001f;
    smoothedPan.reset (currentSampleRate, smoothSec);
    smoothedPan.setCurrentAndTargetValue (0.0f);
}

void MidiTriggerPanProcessor::handleTrigger (int midiNote, float width)
{
    const int mode = static_cast<int> (apvts.getRawParameterValue ("mode")->load());
    float target = 0.0f;

    if (mode == 0)
    {
        currentSide = -currentSide;
        target = currentSide * width;
    }
    else if (mode == 1)
    {
        target = (rng.nextFloat() * 2.0f - 1.0f) * width;
    }
    else if (mode == 2)
    {
        const float norm = juce::jlimit (0.0f, 1.0f, (midiNote - 36.0f) / 48.0f);
        target = (norm * 2.0f - 1.0f) * width;
    }

    smoothedPan.setTargetValue (target);
    midiTriggeredUI.store (true, std::memory_order_relaxed);
}

void MidiTriggerPanProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int totalIn    = getTotalNumInputChannels();
    const int totalOut   = getTotalNumOutputChannels();

    if (totalIn == 1 && totalOut == 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    const float width     = apvts.getRawParameterValue ("width")->load();
    const float smoothSec = apvts.getRawParameterValue ("smoothMs")->load() * 0.001f;
    const int filterNote  = static_cast<int> (apvts.getRawParameterValue ("filterNote")->load());

    smoothedPan.reset (currentSampleRate, smoothSec);

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    int currentSample = 0;

    auto renderSpan = [&] (int startSample, int endSample)
    {
        for (int s = startSample; s < endSample; ++s)
        {
            const float pan   = smoothedPan.getNextValue();
            const float angle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;

            const float gainL = std::cos (angle) * juce::MathConstants<float>::sqrt2;
            const float gainR = std::sin (angle) * juce::MathConstants<float>::sqrt2;

            left[s]  *= gainL;
            right[s] *= gainR;
        }
    };

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        const int eventSample = juce::jlimit (0, numSamples, metadata.samplePosition);

        if (msg.isNoteOn())
        {
            if (filterNote < 0 || msg.getNoteNumber() == filterNote)
            {
                renderSpan (currentSample, eventSample);
                currentSample = eventSample;
                handleTrigger (msg.getNoteNumber(), width);
            }
        }
    }

    renderSpan (currentSample, numSamples);
    currentPanUI.store (smoothedPan.getCurrentValue(), std::memory_order_relaxed);
    midiMessages.clear();
}

juce::AudioProcessorEditor* MidiTriggerPanProcessor::createEditor()
{
    return new MidiTriggerPanEditor (*this);
}

void MidiTriggerPanProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MidiTriggerPanProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MidiTriggerPanProcessor();
}
