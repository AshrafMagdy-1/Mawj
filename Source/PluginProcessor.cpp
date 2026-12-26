#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <MawjProfilesData.h>

MawjAudioProcessor::MawjAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::mono(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    loadBundledProfiles();
    if (getSelectedProfileData() == nullptr && ! profileData.empty())
        selectedProfile = profileData.front().displayName();
}

void MawjAudioProcessor::loadBundledProfiles()
{
    for (int i = 0; i < MawjProfiles::namedResourceListSize; ++i)
    {
        const auto* resourceName = MawjProfiles::namedResourceList[i];
        const juce::String originalFile = MawjProfiles::originalFilenames[i];
        if (! originalFile.endsWithIgnoreCase (".json") || ! originalFile.contains ("-")) continue;
        int size = 0;
        const auto* data = MawjProfiles::getNamedResource (resourceName, size);
        if (data == nullptr || size <= 0) continue;
        const auto parsed = juce::JSON::parse (juce::String::fromUTF8 (data, size));
        if (! parsed.isObject()) continue;
        MawjProfile profile;
        profile.name = parsed.getProperty ("name", {}).toString();
        profile.tonic = parsed.getProperty ("tonic", {}).toString();
        profile.family = parsed.getProperty ("family", {}).toString();
        profile.description = parsed.getProperty ("description", {}).toString();
        const auto degreeArray = parsed.getProperty ("degrees", {}).getArray();
        if (profile.name.isEmpty() || profile.tonic.isEmpty() || degreeArray == nullptr) continue;
        for (const auto& item : *degreeArray)
        {
            if (! item.isObject()) continue;
            MawjDegree degree;
            degree.label = item.getProperty ("label", {}).toString();
            degree.cents = (double) item.getProperty ("cents", 0.0);
            degree.toleranceCents = (double) item.getProperty ("toleranceCents", 25.0);
            degree.enabled = (bool) item.getProperty ("enabled", true);
            if (degree.label.isNotEmpty()) profile.degrees.push_back (degree);
        }
        if (! profile.degrees.empty()) profileData.push_back (std::move (profile));
    }
}

void MawjAudioProcessor::prepareToPlay (double, int) {}
void MawjAudioProcessor::releaseResources() {}
bool MawjAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    return (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo())
        && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
}
void MawjAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    // Profile inspection milestone: audio still passes through unchanged.
    for (int channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());
}
juce::AudioProcessorEditor* MawjAudioProcessor::createEditor() { return new MawjAudioProcessorEditor (*this); }
void MawjAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("MawjState");
    state.setProperty ("profile", selectedProfile, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}
void MawjAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName ("MawjState")) setSelectedProfile (xml->getStringAttribute ("profile", selectedProfile));
}
void MawjAudioProcessor::setSelectedProfile (const juce::String& name)
{
    for (const auto& profile : profileData)
        if (profile.displayName() == name) { selectedProfile = name; return; }
}
const MawjProfile* MawjAudioProcessor::getSelectedProfileData() const
{
    for (const auto& profile : profileData)
        if (profile.displayName() == selectedProfile) return &profile;
    return nullptr;
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MawjAudioProcessor(); }



