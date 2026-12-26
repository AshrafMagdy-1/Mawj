#include "PluginEditor.h"

MawjAudioProcessorEditor::MawjAudioProcessorEditor (MawjAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (680, 690);
    startTimerHz (20);
    title.setText ("Mawj", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (30.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, juce::Colour (0xffe8eef5));
    addAndMakeVisible (title);
    subtitle.setText ("VOCAL TUNING  ·  MAQAM PROFILES", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions (11.0f)));
    subtitle.setColour (juce::Label::textColourId, juce::Colour (0xff8b98a5));
    addAndMakeVisible (subtitle);
    profileLabel.setText ("SCALE PROFILE", juce::dontSendNotification);
    profileLabel.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    profileLabel.setColour (juce::Label::textColourId, juce::Colour (0xff82909d));
    addAndMakeVisible (profileLabel);
    int itemId = 1;
    for (const auto& profile : processor.getProfiles()) profiles.addItem (profile.displayName(), itemId++);
    profiles.setText (processor.getSelectedProfile(), juce::dontSendNotification);
    profiles.onChange = [this] { processor.setSelectedProfile (profiles.getText()); refreshProfileDetails(); };
    addAndMakeVisible (profiles);

    livePitch.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    livePitch.setColour (juce::Label::textColourId, juce::Colour (0xff56d6c2));
    addAndMakeVisible (livePitch);

    profileInfo.setFont (juce::Font (juce::FontOptions (11.0f)));
    profileInfo.setColour (juce::Label::textColourId, juce::Colour (0xffb7c5cd));
    profileInfo.setJustificationType (juce::Justification::topLeft);
    profileInfo.setMinimumHorizontalScale (0.8f);
    addAndMakeVisible (profileInfo);

    degreeList.setMultiLine (true);
    degreeList.setReadOnly (true);
    degreeList.setCaretVisible (false);
    degreeList.setScrollbarsShown (true);
    degreeList.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
    degreeList.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0d131a));
    degreeList.setColour (juce::TextEditor::textColourId, juce::Colour (0xffd8e2e9));
    degreeList.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff293440));
    addAndMakeVisible (degreeList);

    auto configureSlider = [] (juce::Slider& slider, const juce::String& suffix)
    {
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 48, 20);
        slider.setTextValueSuffix (suffix);
        slider.setColour (juce::Slider::trackColourId, juce::Colour (0xff56d6c2));
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffd8e2e9));
        slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0d131a));
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff293440));
    };
    configureSlider (correctionSlider, "%");
    configureSlider (speedSlider, " ms");
    configureSlider (toleranceSlider, " cents");
    addAndMakeVisible (correctionSlider);
    addAndMakeVisible (speedSlider);
    addAndMakeVisible (toleranceSlider);
    correctionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, "correction", correctionSlider);
    speedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, "speedMs", speedSlider);
    toleranceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, "toleranceCents", toleranceSlider);
    for (auto* label : { &correctionLabel, &speedLabel, &toleranceLabel })
    {
        label->setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
        label->setColour (juce::Label::textColourId, juce::Colour (0xff82909d));
        addAndMakeVisible (*label);
    }
    correctionLabel.setText ("AMOUNT", juce::dontSendNotification);
    speedLabel.setText ("RETUNE SPEED", juce::dontSendNotification);
    toleranceLabel.setText ("TOLERANCE", juce::dontSendNotification);

    status.setText ("PITCH CORRECTION  ·  LIVE MONOPHONIC MODE", juce::dontSendNotification);
    status.setFont (juce::Font (juce::FontOptions (10.0f)));
    status.setColour (juce::Label::textColourId, juce::Colour (0xffe5b66c));
    addAndMakeVisible (status);
    refreshProfileDetails();
}

void MawjAudioProcessorEditor::refreshProfileDetails()
{
    if (const auto* profile = processor.getSelectedProfileData())
    {
        profileInfo.setText (profile->family + "  ·  " + profile->description, juce::dontSendNotification);
        juce::String text ("DEGREE                              CENTS FROM TONIC     TOLERANCE\n");
        text += "────────────────────────────────────────────────────────────\n";
        for (const auto& degree : profile->degrees)
        {
            if (! degree.enabled) continue;
            text += degree.label.paddedRight (' ', 31)
                 + juce::String (degree.cents, 1).paddedLeft (' ', 8) + "¢"
                 + juce::String (degree.toleranceCents, 0).paddedLeft (' ', 17) + "¢\n";
        }
        degreeList.setText (text, juce::dontSendNotification);
    }
    else
    {
        profileInfo.setText ("No tuning profile data found.", juce::dontSendNotification);
        degreeList.clear();
    }
}

void MawjAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0a0d12));
    g.setColour (juce::Colour (0xff111720));
    g.fillRoundedRectangle (16.0f, 16.0f, (float) getWidth() - 32.0f, (float) getHeight() - 32.0f, 12.0f);
    g.setColour (juce::Colour (0xff26313e));
    g.drawRoundedRectangle (16.0f, 16.0f, (float) getWidth() - 32.0f, (float) getHeight() - 32.0f, 12.0f, 1.0f);
    g.setColour (juce::Colour (0xff17302f));
    g.fillRoundedRectangle (42.0f, 98.0f, (float) getWidth() - 84.0f, 78.0f, 8.0f);
    g.setColour (juce::Colour (0xff56d6c2));
    g.fillRoundedRectangle (42.0f, 98.0f, 3.0f, 78.0f, 1.5f);
    g.setColour (juce::Colour (0xffd5f7f1));
    g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
    g.drawText ("Maqam profiles, ready to inspect.", 60, 109, getWidth() - 120, 22, juce::Justification::left);
    g.setColour (juce::Colour (0xffa7bbb8));
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText ("Live pitch", 60, 136, 82, 18, juce::Justification::left);
    g.setColour (juce::Colour (0xff82909d));
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    g.drawText ("PROFILE NOTES", 42, 248, getWidth() - 84, 16, juce::Justification::left);
    g.drawText ("DEGREES", 42, 320, getWidth() - 84, 16, juce::Justification::left);
    g.drawText ("CORRECTION", 42, 540, getWidth() - 84, 16, juce::Justification::left);
}

void MawjAudioProcessorEditor::resized()
{
    title.setBounds (42, 34, 150, 38);
    subtitle.setBounds (43, 68, 320, 18);
    profileLabel.setBounds (42, 185, 160, 16);
    profiles.setBounds (42, 202, getWidth() - 84, 34);
    livePitch.setBounds (142, 136, getWidth() - 202, 19);
    profileInfo.setBounds (42, 265, getWidth() - 84, 45);
    degreeList.setBounds (42, 340, getWidth() - 84, 190);
    correctionLabel.setBounds (42, 560, 170, 14);
    speedLabel.setBounds (224, 560, 170, 14);
    toleranceLabel.setBounds (406, 560, 170, 14);
    correctionSlider.setBounds (42, 578, 170, 30);
    speedSlider.setBounds (224, 578, 170, 30);
    toleranceSlider.setBounds (406, 578, 170, 30);
    status.setBounds (42, getHeight() - 54, getWidth() - 84, 18);
}



void MawjAudioProcessorEditor::timerCallback()
{
    const auto pitch = processor.getLivePitch();
    if (pitch.frequencyHz <= 0.0 || pitch.note.isEmpty())
    {
        livePitch.setText ("Waiting for a clear voiced note", juce::dontSendNotification);
        return;
    }
    const auto centsText = juce::String (pitch.offsetCents >= 0.0 ? "+" : "") + juce::String (pitch.offsetCents, 1) + "¢";
    livePitch.setText (pitch.note + "   " + juce::String (pitch.frequencyHz, 1) + " Hz   ·   "
                       + pitch.targetDegree + "   " + centsText,
                       juce::dontSendNotification);
}
