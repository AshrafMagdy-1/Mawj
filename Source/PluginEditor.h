#pragma once
#include "PluginProcessor.h"

class MawjAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit MawjAudioProcessorEditor (MawjAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void refreshProfileDetails();
    MawjAudioProcessor& processor;
    juce::Label title, subtitle, profileLabel, profileInfo, status;
    juce::ComboBox profiles;
    juce::TextEditor degreeList;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MawjAudioProcessorEditor)
};
