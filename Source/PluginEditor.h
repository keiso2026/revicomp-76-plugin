#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class ReviComp76AudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ReviComp76AudioProcessorEditor (ReviComp76AudioProcessor& processor);
    ~ReviComp76AudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label, const juce::String& name, int textBoxWidth, int textBoxHeight);
    void rebuildPresetMenu(); void refreshPresetSelectionDisplay(); void handlePresetSelection();
    void saveUserPresetFlow(); void deleteUserPresetFlow(); void updateABButtons(); void updateRatioButtons();
    ReviComp76AudioProcessor& audioProcessor;
    juce::Label titleLabel, presetLabel, versionLabel, ratioLabel, grLabel, grValueLabel;
    juce::ComboBox presetBox;
    juce::ToggleButton powerToggle { "ON" };
    juce::TextButton abButtonA { "A" }, abCopyButton, abButtonB { "B" };
    juce::TextButton ratioButtons[4];
    juce::ToggleButton allToggle { "ALL" };
    double grLevel = 0.0;
    juce::ProgressBar grBar { grLevel };
    juce::StringArray userPresetNames;
    juce::String currentUserPresetName;
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel inputSlider, attackSlider, releaseSlider, mixSlider, outputSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> inputAttachment, attackAttachment, releaseAttachment, mixAttachment, outputAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReviComp76AudioProcessorEditor)
};
