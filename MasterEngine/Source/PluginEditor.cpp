#include "PluginEditor.h"

using namespace me::ui;

MasterEngineEditor::MasterEngineEditor (MasterEngineProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);

    for (int i = 0; i < sectionNames.size(); ++i)
    {
        auto* b = navButtons.add (new juce::TextButton (sectionNames[i]));
        b->setClickingTogglesState (true);
        b->setRadioGroupId (1001);
        b->setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b->setColour (juce::TextButton::buttonOnColourId, colours::panel.withAlpha (0.22f));
        b->setColour (juce::TextButton::textColourOffId, colours::textDim);
        b->setColour (juce::TextButton::textColourOnId, colours::text);
        b->onClick = [this, i] { showSection (i); };
        addAndMakeVisible (b);
    }
    navButtons[0]->setToggleState (true, juce::dontSendNotification);

    setupKnob (inKnob,  "INPUT",  me::param::inputGain,  "Input gain trim in dB (applied before processing).");
    setupKnob (outKnob, "OUTPUT", me::param::outputGain, "Output gain in dB (applied after processing).");

    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    inMeter.setTooltip  ("Input peak level (after input gain). Click to reset hold/clip.");
    outMeter.setTooltip ("Output peak level. Click to reset hold/clip.");

    bypassButton.setTooltip ("Bypass all processing (click-free).");
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, me::param::bypass, bypassButton);
    addAndMakeVisible (bypassButton);

    constrainer.setMinimumSize (640, 400);
    constrainer.setMaximumSize (1800, 1100);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (900, 560);

    startTimerHz (30);
}

MasterEngineEditor::~MasterEngineEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MasterEngineEditor::setupKnob (Knob& k, const juce::String& text, const char* paramId, const juce::String& tooltip)
{
    k.slider.setTextValueSuffix (" dB");
    k.slider.setDoubleClickReturnValue (true, 0.0);
    k.slider.setTooltip (tooltip);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.slider.setNumDecimalPlacesToDisplay (1);
    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (font (12.0f, true));
    k.label.setColour (juce::Label::textColourId, colours::textDim);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramId, k.slider);
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
}

void MasterEngineEditor::showSection (int index)
{
    currentSection = index;
    repaint();
}

void MasterEngineEditor::timerCallback()
{
    constexpr float dt = 1.0f / 30.0f;
    inMeter.pushPeak  (processor.takeInputPeak(),  dt);
    outMeter.pushPeak (processor.takeOutputPeak(), dt);
}

void MasterEngineEditor::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (colours::bgTop, 0, 0, colours::bgBottom, 0, r.getBottom(), false));
    g.fillAll();

    // subtle blue/violet glow, top-left
    g.setGradientFill (juce::ColourGradient (colours::blue.withAlpha (0.10f), 0, 0,
                                             juce::Colours::transparentBlack, r.getWidth() * 0.6f, r.getHeight() * 0.5f, true));
    g.fillAll();

    // title
    g.setColour (colours::text);
    g.setFont (font (20.0f, true));
    g.drawText ("MASTER ENGINE", 28, 14, 260, 28, juce::Justification::centredLeft);
    g.setColour (colours::textDim);
    g.setFont (font (11.0f));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("SONIC DNA\xE2\x84\xA2")), 28, 38, 200, 16, juce::Justification::centredLeft);

    drawGlassPanel (g, inPanel);
    drawGlassPanel (g, outPanel);
    drawGlassPanel (g, contentPanel);

    g.setColour (colours::textDim);
    g.setFont (font (13.0f));
    auto c = contentPanel.toNearestInt();

    if (currentSection == 0)
    {
        g.setColour (colours::text);
        g.setFont (font (16.0f, true));
        g.drawText ("Pass-through (Stage 1)", c.removeFromTop (c.getHeight() / 2).withTrimmedBottom (4), juce::Justification::centredBottom);
        g.setColour (colours::textDim);
        g.setFont (font (13.0f));
        g.drawText ("Audio passes through with input and output gain only.\n"
                    "Spectrum analyzer, loudness meters and the six engines are not implemented yet.",
                    c.withTrimmedTop (4), juce::Justification::centredTop);
    }
    else
    {
        g.setColour (colours::text);
        g.setFont (font (16.0f, true));
        g.drawText (sectionNames[currentSection], c.removeFromTop (c.getHeight() / 2).withTrimmedBottom (4), juce::Justification::centredBottom);
        g.setColour (colours::textDim);
        g.setFont (font (13.0f));
        g.drawText ("Not implemented yet.", c.withTrimmedTop (4), juce::Justification::centredTop);
    }
}

void MasterEngineEditor::resized()
{
    auto r = getLocalBounds().reduced (20);

    auto header = r.removeFromTop (56);
    bypassButton.setBounds (header.removeFromRight (90).withSizeKeepingCentre (90, 28));

    auto nav = r.removeFromTop (34).withTrimmedTop (4);
    const int navW = juce::jmin (130, nav.getWidth() / navButtons.size());
    for (auto* b : navButtons) b->setBounds (nav.removeFromLeft (navW).reduced (2, 0));

    r.removeFromTop (10);
    const int sideW = juce::jlimit (130, 200, r.getWidth() / 5);
    auto left  = r.removeFromLeft (sideW);
    auto right = r.removeFromRight (sideW);
    r.reduce (10, 0);
    contentPanel = r.toFloat();
    inPanel  = left.toFloat();
    outPanel = right.toFloat();

    auto layoutSide = [] (juce::Rectangle<int> area, Knob& k, LevelMeter& m)
    {
        area.reduce (12, 12);
        k.label.setBounds (area.removeFromTop (18));
        const int knobH = juce::jmin (area.getHeight() / 2, area.getWidth());
        k.slider.setBounds (area.removeFromTop (knobH + 24));
        area.removeFromTop (8);
        m.setBounds (area.withSizeKeepingCentre (juce::jmin (28, area.getWidth()), area.getHeight()));
    };
    layoutSide (left,  inKnob,  inMeter);
    layoutSide (right, outKnob, outMeter);
}
