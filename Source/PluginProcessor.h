#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <signalsmith-stretch.h>
#include <atomic>
#include <vector>
#include "PitchTracker.h"

struct MawjDegree
{
    juce::String label;
    double cents = 0.0;
    double toleranceCents = 25.0;
    bool enabled = true;
};

struct MawjProfile
{
    double referenceHz = 440.0;
    int tonicPitchClass = 0;
    juce::String name;
    juce::String tonic;
    juce::String family;
    juce::String description;
    std::vector<MawjDegree> degrees;
    juce::String displayName() const { return name + " · " + tonic; }
};

struct MawjLivePitch
{
    double frequencyHz = 0.0;
    double confidence = 0.0;
    double offsetCents = 0.0;
    juce::String note;
    juce::String targetDegree;
};

class MawjAudioProcessor final : public juce::AudioProcessor
{
public:
    MawjAudioProcessor();
    ~MawjAudioProcessor() override = default;
    void prepareToPlay (double, int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Mawj"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double get tailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    const std::vector<MawjProfile>& getProfiles() const { return profileData; }
    juce::String getSelectedProfile() const { return selectedProfile; }
    void setSelectedProfile (const juce::String&);
    const MawjProfile* getSelectedProfileData() const;
    MawjLivePitch getLivePitch() const;
    double getCorrectionOffsetCents (double frequencyHz) const noexcept;
    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void loadBundledProfiles();
    std::vector<MawjProfile> profileData;
    MawjPitchTracker pitchTracker;
    signalsmith::stretch::SignalsmithStretch<float> shifter;
    juce::AudioBuffer<float> inputBuffer;
    juce::AudioBuffer<float> shiftedBuffer;
    double smoothedShiftCents = 0.0;
    std::atomic<int> selectedProfileIndex { -1 };
    juce::String selectedProfile { "Bayati · D" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MawjAudioProcessor)
};

