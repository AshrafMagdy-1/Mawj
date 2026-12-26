#pragma once
#include "PluginProcessor.h"

class MawjAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MawjAudioProcessorEditor (MawjAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
private:
    void refreshProfileDetails();
    MawjAudioProcessor& processor;
    juce::Label title, subtitle, profileLabel, profileInfo, status, livePitch;
    juce::Label correctionLabel, speedLabel, toleranceLabel;
    juce::ComboBox profiles;
    juce::TextEditor degreeList;
    juce::Slider correctionSlider, speedSlider, toleranceSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> correctionAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> speedAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> toleranceAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MawjAudioProcessorEditor)
};

