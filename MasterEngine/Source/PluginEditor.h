#pragma once
#include "PluginProcessor.h"
#include "UI/UIComponents.h"

class MasterEngineEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MasterEngineEditor (MasterEngineProcessor&);
    ~MasterEngineEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showSection (int index);

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    void setupKnob (Knob&, const juce::String& text, const char* paramId, const juce::String& tooltip);

    MasterEngineProcessor& processor;
    me::ui::MeLookAndFeel laf;
    juce::TooltipWindow tooltips { this, 600 };

    static inline const juce::StringArray sectionNames { "MASTERING", "GAIN STAGING", "SONIC DNA", "ANALYZER", "SETTINGS" };
    juce::OwnedArray<juce::TextButton> navButtons;
    int currentSection = 0;

    Knob inKnob, outKnob;
    me::ui::LevelMeter inMeter, outMeter;
    juce::ToggleButton bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    juce::Rectangle<float> contentPanel, inPanel, outPanel;
    juce::ComponentBoundsConstrainer constrainer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasterEngineEditor)
};
