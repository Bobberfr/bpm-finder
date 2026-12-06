#include "PluginEditor.h"

KeyTempoAnalyzerAudioProcessorEditor::KeyTempoAnalyzerAudioProcessorEditor(KeyTempoAnalyzerAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(520, 330);
    auto setup = [](juce::Label& label, const juce::String& text, float size, juce::Justification just)
    {
        label.setText(text, juce::dontSendNotification);
        label.setFont(juce::Font(size, juce::Font::bold));
        label.setJustificationType(just);
        label.setColour(juce::Label::textColourId, juce::Colour(0xfff2f2f7));
    };
    setup(brand, "WIT AUDIO  /  KEYTEMPO ANALYZER", 16.0f, juce::Justification::centredLeft);
    setup(keyLabel, "--", 64.0f, juce::Justification::centred);
    setup(modeLabel, "WAITING FOR AUDIO", 15.0f, juce::Justification::centred);
    setup(bpmLabel, "--", 54.0f, juce::Justification::centred);
    setup(keyConfidenceLabel, "KEY CONFIDENCE  --", 12.0f, juce::Justification::centred);
    setup(bpmConfidenceLabel, "TEMPO CONFIDENCE  --", 12.0f, juce::Justification::centred);
    setup(statusLabel, "PLAY AUDIO — BUILDING ANALYSIS", 12.0f, juce::Justification::centred);
    for (auto* c : { &brand, &keyLabel, &modeLabel, &bpmLabel, &keyConfidenceLabel, &bpmConfidenceLabel, &statusLabel })
        addAndMakeVisible(c);
    resetButton.onClick = [this] { processor.resetAnalysis(); };
    resetButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff303746));
    resetButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff2f2f7));
    addAndMakeVisible(resetButton);
    startTimerHz(8);
}

void KeyTempoAnalyzerAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff10131b));
    g.setColour(juce::Colour(0xff242b3a));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(12.0f), 14.0f);
    g.setColour(juce::Colour(0xff8b7cff));
    g.fillRoundedRectangle(24.0f, 66.0f, 220.0f, 3.0f, 2.0f);
    g.fillRoundedRectangle(276.0f, 66.0f, 220.0f, 3.0f, 2.0f);
    g.setColour(juce::Colour(0xff394154));
    g.drawVerticalLine(260, 86.0f, 270.0f);
}

void KeyTempoAnalyzerAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(24);
    brand.setBounds(area.removeFromTop(34));
    area.removeFromTop(22);
    auto results = area.removeFromTop(178);
    auto left = results.removeFromLeft(results.getWidth() / 2);
    results.removeFromLeft(16);
    keyLabel.setBounds(left.removeFromTop(92));
    modeLabel.setBounds(left.removeFromTop(30));
    keyConfidenceLabel.setBounds(left);
    bpmLabel.setBounds(results.removeFromTop(92));
    results.removeFromTop(30);
    bpmConfidenceLabel.setBounds(results.removeFromTop(30));
    statusLabel.setBounds(area.removeFromTop(28));
    resetButton.setBounds(area.removeFromBottom(34).withSizeKeepingCentre(170, 32));
}

void KeyTempoAnalyzerAudioProcessorEditor::timerCallback()
{
    keyLabel.setText(processor.getDetectedKey(), juce::dontSendNotification);
    modeLabel.setText(processor.getDetectedMode(), juce::dontSendNotification);
    bpmLabel.setText(processor.getDetectedBpm(), juce::dontSendNotification);
    keyConfidenceLabel.setText("KEY CONFIDENCE  " + processor.getKeyConfidence(), juce::dontSendNotification);
    bpmConfidenceLabel.setText("TEMPO CONFIDENCE  " + processor.getBpmConfidence(), juce::dontSendNotification);
    statusLabel.setText(processor.getAnalysisStatus(), juce::dontSendNotification);
}
