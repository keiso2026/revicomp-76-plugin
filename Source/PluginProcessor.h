#pragma once
#include <JuceHeader.h>
#include "ParameterSnapshot.h"
#include "Comp76DSP.h"
class ReviComp76AudioProcessor final : public juce::AudioProcessor
{
public:
    ReviComp76AudioProcessor(); ~ReviComp76AudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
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
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    float getCurrentGRdB() const { return currentGRdB.load(); } // negative or 0
    rc76::ParameterSnapshot captureParameterSnapshot();
    void applyParameterSnapshot (const rc76::ParameterSnapshot& snapshot);
    int getActiveABSlot() const { return activeABSlot; }
    void setActiveABSlot (int slot);
    void copyABSlotAToB();
    const rc76::ParameterSnapshot& getABSlot (int slot) const { return slot == 1 ? abSlotB : abSlotA; }
    juce::StringArray getUserPresetNames() const { return rc76::listUserPresetNames(); }
    bool userPresetExists (const juce::String& name) const { return rc76::userPresetExists (name); }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name) { return rc76::deleteUserPreset (name); }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID = "bypass";
    static constexpr const char* inputParameterID = "input";
    static constexpr const char* attackParameterID = "attack";
    static constexpr const char* releaseParameterID = "release";
    static constexpr const char* ratioParameterID = "ratio";
    static constexpr const char* allParameterID = "all";
    static constexpr const char* mixParameterID = "mix";
    static constexpr const char* outputParameterID = "output";
    static constexpr const char* presetParameterID = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter=nullptr; std::atomic<float>* inputParameter=nullptr;
    std::atomic<float>* attackParameter=nullptr; std::atomic<float>* releaseParameter=nullptr;
    std::atomic<float>* ratioParameter=nullptr; std::atomic<float>* allParameter=nullptr;
    std::atomic<float>* mixParameter=nullptr; std::atomic<float>* outputParameter=nullptr;
    std::atomic<float>* presetParameter=nullptr;
    int lastPreset=-1;
    rc76::ParameterSnapshot abSlotA, abSlotB; int activeABSlot=0;
    double currentSampleRate=44100.0;
    float detectorEnv=0.0f; std::atomic<float> currentGRdB{0.0f}; float meterGR=0.0f;
    juce::dsp::Oversampling<float> oversampling { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    juce::AudioBuffer<float> wetBuffer;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedInputGain, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReviComp76AudioProcessor)
};
