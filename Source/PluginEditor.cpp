#include "PluginProcessor.h"
#include "PluginEditor.h"
// Layout (window 680x420, padding 16 -> inner 648 wide, y 16..404):
//  title 30 + gap6 + selector 28 + gap10 + rowA knobs 110 (label20+slider90)
//  + gap8 + ratio row 36 + gap8 + rowB 110 (Mix knob 180 + GR meter 288 + Output knob 180 = 648)
//  = 346 <= 388, version label in bottom strip y 404..418.
//  Selector: Preset label 56+6+combo 200 + gap8 + A26+4+copy22+4+B26 + gap8 + ON 76 = 436 <= 648.
//  Ratio row: label 60 + 4x70 buttons + ALL 80 + 5 gaps x8 = 460 <= 648.
//  RowA: 3 knobs x 216 = 648. RowB text boxes 90 wide inside 180 columns.
ReviComp76AudioProcessorEditor::ReviComp76AudioProcessorEditor (ReviComp76AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();
    titleLabel.setText ("ReviComp 76", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);
    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    presetBox.onChange = [this] { handlePresetSelection(); };
    for (auto* b : { &abButtonA, &abButtonB })
    {
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
        b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4da3ff));
        b->setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
        b->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (*b);
    }
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    abCopyButton.setButtonText (juce::String::fromUTF8 ("→"));
    abCopyButton.setTitle ("Copy A to B"); abCopyButton.setTooltip ("Copy A to B");
    abCopyButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
    abCopyButton.setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAToB(); updateABButtons(); };
    addAndMakeVisible (abCopyButton);
    updateABButtons();
    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    powerToggle.setToggleState (apvts.getRawParameterValue (ReviComp76AudioProcessor::bypassParameterID)->load() < 0.5f, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviComp76AudioProcessor::bypassParameterID))
        { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f)); param->endChangeGesture(); }
    };
    addAndMakeVisible (powerToggle);
    setupRotarySlider (inputSlider.slider, inputSlider.label, "Input", 90, 20);
    setupRotarySlider (attackSlider.slider, attackSlider.label, "Attack", 90, 20);
    setupRotarySlider (releaseSlider.slider, releaseSlider.label, "Release", 90, 20);
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 90, 20);
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output", 90, 20);
    inputAttachment = std::make_unique<SliderAttachment> (apvts, ReviComp76AudioProcessor::inputParameterID, inputSlider.slider);
    attackAttachment = std::make_unique<SliderAttachment> (apvts, ReviComp76AudioProcessor::attackParameterID, attackSlider.slider);
    releaseAttachment = std::make_unique<SliderAttachment> (apvts, ReviComp76AudioProcessor::releaseParameterID, releaseSlider.slider);
    mixAttachment = std::make_unique<SliderAttachment> (apvts, ReviComp76AudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment = std::make_unique<SliderAttachment> (apvts, ReviComp76AudioProcessor::outputParameterID, outputSlider.slider);
    ratioLabel.setText ("Ratio", juce::dontSendNotification);
    ratioLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    ratioLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (ratioLabel);
    static const char* ratioNames[4] = { "4", "8", "12", "20" };
    for (int i = 0; i < 4; ++i)
    {
        ratioButtons[i].setButtonText (ratioNames[i]);
        ratioButtons[i].setClickingTogglesState (true);
        ratioButtons[i].setRadioGroupId (1001);
        ratioButtons[i].setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
        ratioButtons[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4da3ff));
        ratioButtons[i].setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
        ratioButtons[i].setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        ratioButtons[i].onClick = [this, i]
        {
            if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviComp76AudioProcessor::ratioParameterID))
            { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 ((float) i)); param->endChangeGesture(); }
        };
        addAndMakeVisible (ratioButtons[i]);
    }
    allToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    allToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffff7043));
    allToggle.onClick = [this]
    {
        const bool on = allToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviComp76AudioProcessor::allParameterID))
        { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 (on ? 1.0f : 0.0f)); param->endChangeGesture(); }
    };
    addAndMakeVisible (allToggle);
    updateRatioButtons();
    grLabel.setText ("GR", juce::dontSendNotification);
    grLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    grLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (grLabel);
    grBar.setColour (juce::ProgressBar::backgroundColourId, juce::Colour (0xff2a2a2e));
    grBar.setColour (juce::ProgressBar::foregroundColourId, juce::Colour (0xffff7043));
    grBar.setPercentageDisplay (false);
    addAndMakeVisible (grBar);
    grValueLabel.setText ("0.0 dB", juce::dontSendNotification);
    grValueLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    grValueLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (grValueLabel);
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);
    setSize (680, 420);
    startTimerHz (15);
}
ReviComp76AudioProcessorEditor::~ReviComp76AudioProcessorEditor() { stopTimer(); }
void ReviComp76AudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label, const juce::String& name, int tw, int th)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, tw, th);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4da3ff));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}
void ReviComp76AudioProcessorEditor::timerCallback()
{
    const bool on = audioProcessor.getValueTreeState().getRawParameterValue (ReviComp76AudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != on) powerToggle.setToggleState (on, juce::dontSendNotification);
    const bool allOn = audioProcessor.getValueTreeState().getRawParameterValue (ReviComp76AudioProcessor::allParameterID)->load() > 0.5f;
    if (allToggle.getToggleState() != allOn) allToggle.setToggleState (allOn, juce::dontSendNotification);
    updateABButtons(); updateRatioButtons();
    if (currentUserPresetName.isEmpty()) refreshPresetSelectionDisplay();
    const float gr = audioProcessor.getCurrentGRdB(); // 0..-20 approx
    grLevel = juce::jlimit (0.0, 1.0, (double) (-gr / 20.0f));
    grValueLabel.setText (juce::String (gr, 1) + " dB", juce::dontSendNotification);
}
void ReviComp76AudioProcessorEditor::updateRatioButtons()
{
    const int idx = (int) audioProcessor.getValueTreeState().getRawParameterValue (ReviComp76AudioProcessor::ratioParameterID)->load();
    for (int i = 0; i < 4; ++i)
        if (ratioButtons[i].getToggleState() != (i == idx)) ratioButtons[i].setToggleState (i == idx, juce::dontSendNotification);
}
namespace { constexpr int userPresetIdBase = 1000; constexpr int saveActionId = 9001; constexpr int deleteActionId = 9002;
const juce::StringArray factoryPresetNames { "Init","Vocal Presence","Vocal Aggressive","Drum Smash","Drum Room Punch","Bass Tighten","Acoustic Guitar","Electric Guitar Crunch","Snare Crack","Parallel Pop Vocal","Limiter Wall","Gentle Levelling" }; }
void ReviComp76AudioProcessorEditor::rebuildPresetMenu()
{
    userPresetNames = audioProcessor.getUserPresetNames();
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < factoryPresetNames.size(); ++i) presetBox.addItem (factoryPresetNames[i], i + 1);
    if (! userPresetNames.isEmpty()) { presetBox.addSeparator(); presetBox.addSectionHeading ("User Presets"); for (int i = 0; i < userPresetNames.size(); ++i) presetBox.addItem ("User: " + userPresetNames[i], userPresetIdBase + i); }
    presetBox.addSeparator();
    presetBox.addItem ("Save Current as User Preset...", saveActionId);
    presetBox.addItem ("Delete User Preset...", deleteActionId);
    refreshPresetSelectionDisplay();
}
void ReviComp76AudioProcessorEditor::refreshPresetSelectionDisplay()
{
    int wantedId = 0;
    if (currentUserPresetName.isNotEmpty()) { const int idx = userPresetNames.indexOf (currentUserPresetName); if (idx >= 0) wantedId = userPresetIdBase + idx; else currentUserPresetName.clear(); }
    if (wantedId == 0) { const int fi = (int) audioProcessor.getValueTreeState().getRawParameterValue (ReviComp76AudioProcessor::presetParameterID)->load(); wantedId = juce::jlimit (0, factoryPresetNames.size() - 1, fi) + 1; }
    if (presetBox.getSelectedId() != wantedId) presetBox.setSelectedId (wantedId, juce::dontSendNotification);
}
void ReviComp76AudioProcessorEditor::handlePresetSelection()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1 && id <= factoryPresetNames.size()) { currentUserPresetName.clear(); if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviComp76AudioProcessor::presetParameterID)) { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 ((float) (id - 1))); param->endChangeGesture(); } return; }
    if (id >= userPresetIdBase && id < userPresetIdBase + userPresetNames.size()) { const auto name = userPresetNames[id - userPresetIdBase]; if (audioProcessor.loadUserPreset (name)) currentUserPresetName = name; refreshPresetSelectionDisplay(); return; }
    if (id == saveActionId) { saveUserPresetFlow(); return; }
    if (id == deleteActionId) { deleteUserPresetFlow(); return; }
}
void ReviComp76AudioProcessorEditor::saveUserPresetFlow()
{
    auto* window = new juce::AlertWindow ("Save User Preset", "Enter a name for the current settings:", juce::AlertWindow::NoIcon);
    window->addTextEditor ("name", currentUserPresetName);
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create ([this, window] (int result)
    {
        if (result != 1) { refreshPresetSelectionDisplay(); return; }
        const auto name = rc76::sanitiseUserPresetName (window->getTextEditorContents ("name"));
        if (name.isEmpty()) { refreshPresetSelectionDisplay(); return; }
        auto doSave = [this, name] { if (audioProcessor.saveUserPreset (name)) currentUserPresetName = name; rebuildPresetMenu(); };
        if (audioProcessor.userPresetExists (name) && name != currentUserPresetName)
            juce::AlertWindow::showOkCancelBox (juce::AlertWindow::QuestionIcon, "Overwrite User Preset?", "A user preset named \"" + name + "\" already exists. Overwrite it?", "Overwrite", "Cancel", nullptr, juce::ModalCallbackFunction::create ([this, doSave] (int c) { if (c == 1) doSave(); else refreshPresetSelectionDisplay(); }));
        else doSave();
    }), true);
}
void ReviComp76AudioProcessorEditor::deleteUserPresetFlow()
{
    if (userPresetNames.isEmpty()) { juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon, "Delete User Preset", "There are no user presets to delete."); refreshPresetSelectionDisplay(); return; }
    auto* window = new juce::AlertWindow ("Delete User Preset", "Choose the user preset to delete:", juce::AlertWindow::NoIcon);
    window->addComboBox ("presetList", userPresetNames);
    if (currentUserPresetName.isNotEmpty()) if (auto* box = window->getComboBoxComponent ("presetList")) box->setSelectedItemIndex (userPresetNames.indexOf (currentUserPresetName), juce::dontSendNotification);
    window->addButton ("Delete", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create ([this, window] (int result)
    {
        if (result != 1) { refreshPresetSelectionDisplay(); return; }
        juce::String name;
        if (auto* box = window->getComboBoxComponent ("presetList")) { const int idx = box->getSelectedItemIndex(); if (idx >= 0 && idx < userPresetNames.size()) name = userPresetNames[idx]; }
        if (name.isEmpty()) { refreshPresetSelectionDisplay(); return; }
        juce::AlertWindow::showOkCancelBox (juce::AlertWindow::WarningIcon, "Delete User Preset?", "Delete the user preset \"" + name + "\"? This cannot be undone.", "Delete", "Cancel", nullptr, juce::ModalCallbackFunction::create ([this, name] (int c) { if (c == 1) { audioProcessor.deleteUserPreset (name); if (currentUserPresetName == name) currentUserPresetName.clear(); } rebuildPresetMenu(); }));
    }), true);
}
void ReviComp76AudioProcessorEditor::updateABButtons()
{
    const bool aActive = audioProcessor.getActiveABSlot() == 0;
    if (abButtonA.getToggleState() != aActive) abButtonA.setToggleState (aActive, juce::dontSendNotification);
    if (abButtonB.getToggleState() == aActive) abButtonB.setToggleState (! aActive, juce::dontSendNotification);
}
void ReviComp76AudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }
void ReviComp76AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 648 wide
    titleLabel.setBounds (area.removeFromTop (30)); area.removeFromTop (6);
    auto selectorRow = area.removeFromTop (28);
    powerToggle.setBounds (selectorRow.removeFromRight (76)); selectorRow.removeFromRight (8);
    abButtonB.setBounds (selectorRow.removeFromRight (26)); selectorRow.removeFromRight (4);
    abCopyButton.setBounds (selectorRow.removeFromRight (22)); selectorRow.removeFromRight (4);
    abButtonA.setBounds (selectorRow.removeFromRight (26)); selectorRow.removeFromRight (8);
    presetLabel.setBounds (selectorRow.removeFromLeft (56)); selectorRow.removeFromLeft (6);
    presetBox.setBounds (selectorRow.removeFromLeft (200));
    area.removeFromTop (10);
    auto rowA = area.removeFromTop (110);
    const int knobA = rowA.getWidth() / 3; // 216
    for (auto* item : { &inputSlider, &attackSlider, &releaseSlider }) { auto col = rowA.removeFromLeft (knobA); item->label.setBounds (col.removeFromTop (20)); item->slider.setBounds (col.removeFromTop (90)); }
    area.removeFromTop (8);
    auto ratioRow = area.removeFromTop (36);
    ratioLabel.setBounds (ratioRow.removeFromLeft (60)); ratioRow.removeFromLeft (8);
    for (int i = 0; i < 4; ++i) { ratioButtons[i].setBounds (ratioRow.removeFromLeft (70)); ratioRow.removeFromLeft (8); }
    allToggle.setBounds (ratioRow.removeFromLeft (80));
    area.removeFromTop (8);
    auto rowB = area.removeFromTop (110);
    { auto col = rowB.removeFromLeft (180); mixSlider.label.setBounds (col.removeFromTop (20)); mixSlider.slider.setBounds (col.removeFromTop (90)); }
    { auto col = rowB.removeFromLeft (288); grLabel.setBounds (col.removeFromTop (20)); grBar.setBounds (col.removeFromTop (24).reduced (8, 2)); grValueLabel.setBounds (col.removeFromTop (20)); }
    { auto col = rowB.removeFromLeft (180); outputSlider.label.setBounds (col.removeFromTop (20)); outputSlider.slider.setBounds (col.removeFromTop (90)); }
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
