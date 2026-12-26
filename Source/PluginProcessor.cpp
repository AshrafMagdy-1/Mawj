#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <MawjProfilesData.h>
#include <algorithm>
#include <cmath>
#include <utility>

MawjAudioProcessor::MawjAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::mono(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "MawjParameters", createParameterLayout())
{
    loadBundledProfiles();
    if (getSelectedProfileData() == nullptr && ! profileData.empty())
        setSelectedProfile (profileData.front().displayName());
}

juce::AudioProcessorValueTreeState::ParameterLayout MawjAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "correction", 1 }, "Correction",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "speedMs", 1 }, "Retune Speed",
        juce::NormalisableRange<float> (5.0f, 250.0f, 1.0f), 45.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "toleranceCents", 1 }, "Tolerance",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 20.0f));
    return layout;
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
        const auto tonic = profile.tonic.toUpperCase();
        if (tonic.startsWith ("C")) profile.tonicPitchClass = 0;
        else if (tonic.startsWith ("D")) profile.tonicPitchClass = 2;
        else if (tonic.startsWith ("E")) profile.tonicPitchClass = 4;
        else if (tonic.startsWith ("F")) profile.tonicPitchClass = 5;
        else if (tonic.startsWith ("G")) profile.tonicPitchClass = 7;
        else if (tonic.startsWith ("A")) profile.tonicPitchClass = 9;
        else if (tonic.startsWith ("B")) profile.tonicPitchClass = 11;
        if (tonic.length() > 1)
        {
            if (tonic[1] == '#') profile.tonicPitchClass = (profile.tonicPitchClass + 1) % 12;
            if (tonic[1] == 'B') profile.tonicPitchClass = (profile.tonicPitchClass + 11) % 12;
        }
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

void MawjAudioProcessor::prepareToPlay (double sampleRate, int)
{
    pitchTracker.prepare (sampleRate);
    const int channelCount = std::clamp (getTotalNumOutputChannels(), 1, 2);
    shifter.presetDefault (channelCount, sampleRate);
    inputBuffer.setSize (channelCount, 32768, false, false, true);
    shiftedBuffer.setSize (channelCount, 32768, false, false, true);
    setLatencySamples (shifter.inputLatency() + shifter.outputLatency());
    smoothedShiftCents = 0.0;
}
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
    const int samples = buffer.getNumSamples();
    const int inputChannels = getTotalNumInputChannels();
    const int outputChannels = getTotalNumOutputChannels();
    if (inputChannels > 0) pitchTracker.process (buffer.getReadPointer (0), samples);

    const double sampleRate = getSampleRate();
    const double detectedHz = pitchTracker.getFrequencyHz();
    const double confidence = pitchTracker.getConfidence();
    double wantedShiftCents = 0.0;
    if (confidence >= 0.55 && detectedHz > 0.0)
    {
        const double offset = getCorrectionOffsetCents (detectedHz);
        const auto* tolerance = parameters.getRawParameterValue ("toleranceCents");
        const auto* amount = parameters.getRawParameterValue ("correction");
        const double deadband = tolerance != nullptr ? (double) tolerance->load() : 20.0;
        const double strength = amount != nullptr ? (double) amount->load() * 0.01 : 1.0;
        if (std::abs (offset) > deadband)
            wantedShiftCents = -std::copysign (std::abs (offset) - deadband, offset) * strength;
    }
    const auto* speed = parameters.getRawParameterValue ("speedMs");
    const double speedSeconds = (speed != nullptr ? (double) speed->load() : 45.0) * 0.001;
    const double smoothing = sampleRate > 0.0
        ? std::exp (-(double) samples / (sampleRate * std::max (0.005, speedSeconds))) : 0.0;
    smoothedShiftCents = wantedShiftCents + smoothing * (smoothedShiftCents - wantedShiftCents);
    shifter.setTransposeSemitones ((float) (smoothedShiftCents / 100.0),
                                   sampleRate > 0.0 ? (float) (8000.0 / sampleRate) : 0.0f);

    const int channels = std::min ({ outputChannels, inputBuffer.getNumChannels(), 2 });
    if (samples <= inputBuffer.getNumSamples() && samples <= shiftedBuffer.getNumSamples() && channels > 0)
    {
        float* inPointers[2] {};
        float* outPointers[2] {};
        for (int channel = 0; channel < channels; ++channel)
        {
            const int sourceChannel = std::min (channel, std::max (0, inputChannels - 1));
            if (inputChannels > 0) inputBuffer.copyFrom (channel, 0, buffer, sourceChannel, 0, samples);
            else inputBuffer.clear (channel, 0, samples);
            inPointers[channel] = inputBuffer.getWritePointer (channel);
            outPointers[channel] = shiftedBuffer.getWritePointer (channel);
        }
        shifter.process (inPointers, samples, outPointers, samples);
        for (int channel = 0; channel < channels; ++channel)
            buffer.copyFrom (channel, 0, shiftedBuffer, channel, 0, samples);
    }
    for (int channel = channels; channel < outputChannels; ++channel)
        buffer.clear (channel, 0, samples);
}
juce::AudioProcessorEditor* MawjAudioProcessor::createEditor() { return new MawjAudioProcessorEditor (*this); }
void MawjAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    state.setProperty ("selectedProfile", selectedProfile, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}
void MawjAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.isValid())
        {
            setSelectedProfile (state.getProperty ("selectedProfile", selectedProfile).toString());
            state.removeProperty ("selectedProfile", nullptr);
            parameters.replaceState (state);
        }
    }
}
void MawjAudioProcessor::setSelectedProfile (const juce::String& name)
{
    for (size_t i = 0; i < profileData.size(); ++i)
        if (profileData[i].displayName() == name)
        {
            selectedProfile = name;
            selectedProfileIndex.store ((int) i, std::memory_order_relaxed);
            return;
        }
}
const MawjProfile* MawjAudioProcessor::getSelectedProfileData() const
{
    const int index = selectedProfileIndex.load (std::memory_order_relaxed);
    return index >= 0 && index < (int) profileData.size() ? &profileData[(size_t) index] : nullptr;
}
double MawjAudioProcessor::getCorrectionOffsetCents (double frequencyHz) const noexcept
{
    if (frequencyHz <= 0.0) return 0.0;
    const int index = selectedProfileIndex.load (std::memory_order_relaxed);
    if (index < 0 || index >= (int) profileData.size()) return 0.0;
    const auto& profile = profileData[(size_t) index];
    const double inputCents = 6900.0 + 1200.0 * std::log2 (frequencyHz / profile.referenceHz);
    const double tonicCents = 6900.0 + (double) (60 + profile.tonicPitchClass - 69) * 100.0;
    double nearestDistance = 1.0e12;
    double nearestOffset = 0.0;
    for (const auto& degree : profile.degrees)
    {
        if (! degree.enabled) continue;
        for (int octave = -4; octave <= 4; ++octave)
        {
            const double offset = inputCents - (tonicCents + degree.cents + (double) octave * 1200.0);
            if (std::abs (offset) < nearestDistance)
            {
                nearestDistance = std::abs (offset);
                nearestOffset = offset;
            }
        }
    }
    return nearestOffset;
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
    const double inputCents = 6900.0 + 1200.0 * std::log2 (result.frequencyHz / profile->referenceHz);
    const double tonicCents = 6900.0 + (double) (60 + profile->tonicPitchClass - 69) * 100.0;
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

