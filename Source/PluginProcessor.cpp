#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <MawjProfilesData.h>
#include <cmath>
#include <utility>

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
        profile.referenceHz = (double) parsed.getProperty ("referenceHz", 440.0);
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

void MawjAudioProcessor::prepareToPlay (double sampleRate, int) { pitchTracker.prepare (sampleRate); }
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
    // Track the first channel for the live meter. Audio remains unchanged.
    if (buffer.getNumChannels() > 0) pitchTracker.process (buffer.getReadPointer (0), buffer.getNumSamples());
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




MawjLivePitch MawjAudioProcessor::getLivePitch() const
{
    MawjLivePitch result;
    result.frequencyHz = pitchTracker.getFrequencyHz();
    result.confidence = pitchTracker.getConfidence();
    if (result.frequencyHz <= 0.0 || result.confidence < 0.55) return result;

    static const char* noteNames[] = { "C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B" };
    const double midiFloat = 69.0 + 12.0 * std::log2 (result.frequencyHz / 440.0);
    const int midi = (int) std::lround (midiFloat);
    const int pitchClass = (midi % 12 + 12) % 12;
    result.note = juce::String (noteNames[pitchClass]) + juce::String (midi / 12 - 1);

    const auto* profile = getSelectedProfileData();
    if (profile == nullptr || profile->degrees.empty()) return result;
    int tonicPitchClass = 0;
    const auto tonic = profile->tonic.toUpperCase();
    if (tonic.startsWith ("C")) tonicPitchClass = 0;
    else if (tonic.startsWith ("D")) tonicPitchClass = 2;
    else if (tonic.startsWith ("E")) tonicPitchClass = 4;
    else if (tonic.startsWith ("F")) tonicPitchClass = 5;
    else if (tonic.startsWith ("G")) tonicPitchClass = 7;
    else if (tonic.startsWith ("A")) tonicPitchClass = 9;
    else if (tonic.startsWith ("B")) tonicPitchClass = 11;
    if (tonic.length() > 1)
    {
        if (tonic[1] == '#') tonicPitchClass = (tonicPitchClass + 1) % 12;
        if (tonic[1] == 'B') tonicPitchClass = (tonicPitchClass + 11) % 12;
    }

    const double inputCents = 6900.0 + 1200.0 * std::log2 (result.frequencyHz / profile->referenceHz);
    const double tonicCents = 6900.0 + (double) (60 + tonicPitchClass - 69) * 100.0;
    double nearestDistance = 1.0e12;
    for (const auto& degree : profile->degrees)
    {
        if (! degree.enabled) continue;
        for (int octave = -4; octave <= 4; ++octave)
        {
            const double target = tonicCents + degree.cents + (double) octave * 1200.0;
            const double distance = inputCents - target;
            if (std::abs (distance) < nearestDistance)
            {
                nearestDistance = std::abs (distance);
                result.offsetCents = distance;
                result.targetDegree = degree.label;
            }
        }
    }
    return result;
}

