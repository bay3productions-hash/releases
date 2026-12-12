#include "PluginEditor.h"

namespace Palette80s
{
    const juce::Colour chassis       { 0xff22252a };
    const juce::Colour rackEar       { 0xff16181c };
    const juce::Colour bezelBg       { 0xff0d0f12 };
    const juce::Colour bezelBorder   { 0xff363b42 };
    const juce::Colour silkCream     { 0xffebe4d3 };
    const juce::Colour silkMuted     { 0xff9e998e };
    const juce::Colour stripeCoral   { 0xffe05a3f };
    const juce::Colour stripeAmber   { 0xffe8a13a };
    const juce::Colour readoutAmber  { 0xffffb347 };
}

Analog80sLookAndFeel::Analog80sLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,       Palette80s::readoutAmber);
    setColour (juce::Slider::textBoxBackgroundColourId, Palette80s::bezelBg);
    setColour (juce::Slider::textBoxOutlineColourId,    Palette80s::bezelBorder);
    setColour (juce::ComboBox::backgroundColourId,      Palette80s::bezelBg);
    setColour (juce::ComboBox::textColourId,            Palette80s::readoutAmber);
    setColour (juce::ComboBox::outlineColourId,         Palette80s::bezelBorder);
    setColour (juce::PopupMenu::backgroundColourId,     Palette80s::rackEar);
    setColour (juce::PopupMenu::textColourId,           Palette80s::silkCream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette80s::stripeCoral);
}

void Analog80sLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float startAngle, float endAngle,
                                             juce::Slider&)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto center = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.36f;

    const int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float prop  = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float angle = startAngle + prop * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
        const bool isMajor = (i == 0 || i == 5 || i == 10);

        const float r1 = radius + 5.0f;
        const float r2 = radius + (isMajor ? 11.0f : 8.0f);

        g.setColour (isMajor ? Palette80s::silkCream : Palette80s::silkMuted);
        g.drawLine (center.x + std::cos (angle) * r1, center.y + std::sin (angle) * r1,
                    center.x + std::cos (angle) * r2, center.y + std::sin (angle) * r2,
                    isMajor ? 1.6f : 1.0f);
    }

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (center.x - radius, center.y - radius + 3.0f, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xff17191c));
    g.fillEllipse (center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colour (0xff3a3f47));
    g.drawEllipse (center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

    const float capRadius = radius * 0.72f;
    juce::ColourGradient capGrad (juce::Colour (0xffd2d6dc), center.x, center.y - capRadius,
                                  juce::Colour (0xff8a9099), center.x, center.y + capRadius, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (center.x - capRadius, center.y - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    g.setColour (juce::Colour (0xff25282e));
    g.drawEllipse (center.x - capRadius, center.y - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.0f);

    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.6f, -radius + 2.0f, 3.2f, radius * 0.62f, 1.2f);
    g.setColour (Palette80s::stripeCoral);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (center.x, center.y));
}

void Analog80sLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                         int, int, int, int, juce::ComboBox&)
{
    const auto boxBounds = juce::Rectangle<int> (0, 0, width, height).toFloat().reduced (0.5f);
    g.setColour (Palette80s::bezelBg);
    g.fillRoundedRectangle (boxBounds, 3.0f);

    g.setColour (Palette80s::bezelBorder);
    g.drawRoundedRectangle (boxBounds, 3.0f, 1.2f);

    juce::Path arrow;
    const float cx = static_cast<float> (width) - 14.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    arrow.addTriangle (cx - 4.0f, cy - 2.5f, cx + 4.0f, cy - 2.5f, cx, cy + 3.5f);
    g.setColour (Palette80s::stripeAmber);
    g.fillPath (arrow);
}

MidiTriggerPanEditor::MidiTriggerPanEditor (MidiTriggerPanProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&analogLookAndFeel);
    setSize (540, 300);

    modeSelector.addItemList ({ "PING-PONG", "RANDOM", "KEYTRACK" }, 1);
    addAndMakeVisible (modeSelector);
    modeAttachment = std::make_unique<ComboBoxAttachment> (processorRef.apvts, "mode", modeSelector);

    auto setupKnob = [this] (juce::Slider& knob, const juce::String& suffix)
    {
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 20);
        knob.setTextValueSuffix (suffix);
        addAndMakeVisible (knob);
    };

    setupKnob (widthKnob, "");
    setupKnob (glideKnob, " ms");
    setupKnob (noteKnob, "");

    widthAttachment = std::make_unique<SliderAttachment> (processorRef.apvts, "width", widthKnob);
    glideAttachment = std::make_unique<SliderAttachment> (processorRef.apvts, "smoothMs", glideKnob);
    noteAttachment  = std::make_unique<SliderAttachment> (processorRef.apvts, "filterNote", noteKnob);

    widthKnob.textFromValueFunction = [] (double val)
    {
        return juce::String (juce::roundToInt (val * 100.0)) + "%";
    };
    widthKnob.valueFromTextFunction = [] (const juce::String& text)
    {
        return text.trimCharactersAtEnd ("%").getDoubleValue() * 0.01;
    };
    widthKnob.updateText();

    noteKnob.textFromValueFunction = [] (double val)
    {
        const int note = juce::roundToInt (val);
        if (note < 0)
            return juce::String ("ANY");
        return juce::MidiMessage::getMidiNoteName (note, true, true, 3) + " (" + juce::String (note) + ")";
    };
    noteKnob.valueFromTextFunction = [] (const juce::String& text)
    {
        if (text.trim().equalsIgnoreCase ("ANY"))
            return -1.0;
        return static_cast<double> (text.getIntValue());
    };
    noteKnob.updateText();

    auto setupLabel = [this] (juce::Label& lbl, const juce::String& text)
    {
        lbl.setText (text, juce::dontSendNotification);
        lbl.setJustificationType (juce::Justification::centred);
        lbl.setColour (juce::Label::textColourId, Palette80s::silkCream);
        lbl.setFont (juce::FontOptions (11.5f).withStyle ("Bold"));
        addAndMakeVisible (lbl);
    };

    setupLabel (modeLabel,  "TRIGGER MODE");
    setupLabel (widthLabel, "PAN WIDTH");
    setupLabel (glideLabel, "GLIDE TIME");
    setupLabel (noteLabel,  "TRIG NOTE");

    startTimerHz (60);
}

MidiTriggerPanEditor::~MidiTriggerPanEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MidiTriggerPanEditor::timerCallback()
{
    displayedPan = processorRef.currentPanUI.load (std::memory_order_relaxed);

    if (processorRef.midiTriggeredUI.exchange (false, std::memory_order_relaxed))
        trigLedBrightness = 1.0f;
    else
        trigLedBrightness *= 0.86f;

    repaint();
}

void MidiTriggerPanEditor::drawScrew (juce::Graphics& g, float cx, float cy) const
{
    g.setColour (juce::Colour (0xff0c0d0f));
    g.fillEllipse (cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
    g.setColour (juce::Colour (0xff2e3238));
    g.drawEllipse (cx - 4.5f, cy - 4.5f, 9.0f, 9.0f, 1.0f);
    g.setColour (juce::Colour (0xff15171a));
    g.drawLine (cx - 2.8f, cy - 2.8f, cx + 2.8f, cy + 2.8f, 1.3f);
}

void MidiTriggerPanEditor::drawPanMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    g.setColour (Palette80s::bezelBg);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (Palette80s::bezelBorder);
    g.drawRoundedRectangle (bounds, 4.0f, 1.5f);

    g.setColour (Palette80s::silkMuted);
    g.setFont (10.5f);
    const float labelY = bounds.getY() + 6.0f;
    const float padX   = 22.0f;
    const float trackW = bounds.getWidth() - padX * 2.0f;
    const float leftX  = bounds.getX() + padX;

    auto drawMark = [&] (float normPos, const juce::String& txt)
    {
        const float mx = leftX + normPos * trackW;
        g.drawText (txt, juce::Rectangle<float> (mx - 15.0f, labelY, 30.0f, 12.0f),
                    juce::Justification::centred, false);
    };

    drawMark (0.0f,  "L");
    drawMark (0.25f, "50");
    drawMark (0.5f,  "C");
    drawMark (0.75f, "50");
    drawMark (1.0f,  "R");

    const int numSegments = 21;
    const float gap       = 4.0f;
    const float segW      = (trackW - gap * (numSegments - 1)) / static_cast<float> (numSegments);
    const float segH      = 18.0f;
    const float segY      = bounds.getBottom() - segH - 10.0f;

    const float activeIdx = ((displayedPan + 1.0f) * 0.5f) * static_cast<float> (numSegments - 1);

    for (int i = 0; i < numSegments; ++i)
    {
        const float sx = leftX + static_cast<float> (i) * (segW + gap);
        const juce::Rectangle<float> segRect (sx, segY, segW, segH);

        juce::Colour ledCol = Palette80s::stripeAmber;
        if (i == 10)
            ledCol = juce::Colour (0xffffd166);
        else if (i <= 2 || i >= 18)
            ledCol = Palette80s::stripeCoral;

        const float dist = std::abs (static_cast<float> (i) - activeIdx);
        const float intensity = juce::jlimit (0.0f, 1.0f, 1.0f - (dist / 1.45f));

        g.setColour (ledCol.withAlpha (0.12f));
        g.fillRoundedRectangle (segRect, 1.5f);

        if (intensity > 0.02f)
        {
            g.setColour (ledCol.withAlpha (intensity * 0.30f));
            g.fillRoundedRectangle (segRect.expanded (2.5f), 3.0f);

            g.setColour (ledCol.interpolatedWith (juce::Colours::white, intensity * 0.28f)
                               .withAlpha (0.35f + intensity * 0.65f));
            g.fillRoundedRectangle (segRect, 1.5f);
        }
    }
}

void MidiTriggerPanEditor::paint (juce::Graphics& g)
{
    g.fillAll (Palette80s::chassis);

    g.setColour (juce::Colours::white.withAlpha (0.018f));
    for (int y = 0; y < getHeight(); y += 3)
        g.drawHorizontalLine (y, 24.0f, static_cast<float> (getWidth() - 24));

    g.setColour (Palette80s::rackEar);
    g.fillRect (0, 0, 22, getHeight());
    g.fillRect (getWidth() - 22, 0, 22, getHeight());

    drawScrew (g, 11.0f, 18.0f);
    drawScrew (g, 11.0f, static_cast<float> (getHeight() - 18));
    drawScrew (g, static_cast<float> (getWidth() - 11), 18.0f);
    drawScrew (g, static_cast<float> (getWidth() - 11), static_cast<float> (getHeight() - 18));

    g.setColour (Palette80s::silkCream);
    g.setFont (juce::FontOptions (18.0f).withStyle ("Bold"));
    g.drawText ("MIDI TRIGGER PAN", 38, 14, 260, 22, juce::Justification::centredLeft);

    g.setColour (Palette80s::silkMuted);
    g.setFont (11.0f);
    g.drawText ("MTP-80  //  STEREO AUTO-PANNER", 38, 34, 260, 14, juce::Justification::centredLeft);

    g.setColour (Palette80s::stripeCoral);
    g.fillRect (38.0f, 54.0f, static_cast<float> (getWidth() - 76), 2.5f);
    g.setColour (Palette80s::stripeAmber);
    g.fillRect (38.0f, 58.5f, static_cast<float> (getWidth() - 76), 1.5f);

    const float ledX = static_cast<float> (getWidth()) - 52.0f;
    const float ledY = 28.0f;
    g.setColour (Palette80s::silkMuted);
    g.setFont (juce::FontOptions (10.5f).withStyle ("Bold"));
    g.drawText ("TRIG", static_cast<int> (ledX - 44.0f), static_cast<int> (ledY - 7.0f),
                38, 14, juce::Justification::centredRight);

    g.setColour (Palette80s::bezelBg);
    g.fillEllipse (ledX - 7.0f, ledY - 7.0f, 14.0f, 14.0f);

    const juce::Colour lampBase (0xff4a1612);
    const juce::Colour lampLit  (0xffff4d2e);
    if (trigLedBrightness > 0.05f)
    {
        g.setColour (lampLit.withAlpha (trigLedBrightness * 0.38f));
        g.fillEllipse (ledX - 11.0f, ledY - 11.0f, 22.0f, 22.0f);
    }
    g.setColour (lampBase.interpolatedWith (lampLit, trigLedBrightness));
    g.fillEllipse (ledX - 4.5f, ledY - 4.5f, 9.0f, 9.0f);

    drawPanMeter (g, juce::Rectangle<float> (38.0f, 72.0f, static_cast<float> (getWidth() - 76), 54.0f));

    g.setColour (Palette80s::bezelBorder);
    g.drawHorizontalLine (138, 38.0f, static_cast<float> (getWidth() - 38));
}

void MidiTriggerPanEditor::resized()
{
    auto area = getLocalBounds().reduced (38, 0);
    area.removeFromTop (148);

    const int colW = area.getWidth() / 4;

    auto col1 = area.removeFromLeft (colW);
    auto col2 = area.removeFromLeft (colW);
    auto col3 = area.removeFromLeft (colW);
    auto col4 = area;

    modeLabel.setBounds  (col1.removeFromTop (18));
    widthLabel.setBounds (col2.removeFromTop (18));
    glideLabel.setBounds (col3.removeFromTop (18));
    noteLabel.setBounds  (col4.removeFromTop (18));

    modeSelector.setBounds (col1.withSizeKeepingCentre (col1.getWidth() - 10, 28));
    widthKnob.setBounds    (col2.reduced (6, 4));
    glideKnob.setBounds    (col3.reduced (6, 4));
    noteKnob.setBounds     (col4.reduced (6, 4));
}
