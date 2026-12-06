#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class KeyTempoAnalyzerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit KeyTempoAnalyzerAudioProcessorEditor(KeyTempoAnalyzerAudioProcessor&);
    ~KeyTempoAnalyzerAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    KeyTempoAnalyzerAudioProcessor& processor;
    juce::Label brand, keyLabel, modeLabel, bpmLabel, keyConfidenceLabel, bpmConfidenceLabel, statusLabel;
    juce::TextButton resetButton { "RESET ANALYSIS" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyTempoAnalyzerAudioProcessorEditor)
};
