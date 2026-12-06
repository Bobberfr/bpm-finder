#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>
#include <atomic>

class KeyTempoAnalyzerAudioProcessor : public juce::AudioProcessor
{
public:
    KeyTempoAnalyzerAudioProcessor();
    ~KeyTempoAnalyzerAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "KeyTempo Analyzer"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    juce::String getDetectedKey() const;
    juce::String getDetectedMode() const;
    juce::String getKeyConfidence() const;
    juce::String getDetectedBpm() const;
    juce::String getBpmConfidence() const;
    juce::String getAnalysisStatus() const;
    void resetAnalysis();

private:
    static constexpr int fftOrder = 12;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int hopSize = fftSize / 2;
    static constexpr int maxOnsets = 4096;

    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize> fftData {};
    std::array<float, 12> chroma {};
    std::array<float, fftSize> previousMagnitude {};
    std::array<float, maxOnsets> onsetStrength {};
    std::atomic<int> onsetWrite { 0 };

    double currentSampleRate = 44100.0;
    int samplesUntilFft = 0;
    int fftFill = 0;
    int samplesSinceReport = 0;
    double analyzedSeconds = 0.0;
    float previousEnergy = 0.0f;

    std::atomic<int> keyIndex { -1 };
    std::atomic<int> modeIndex { -1 }; // 0 major, 1 minor
    std::atomic<float> keyConfidence { 0.0f };
    std::atomic<float> bpm { 0.0f };
    std::atomic<float> bpmConfidence { 0.0f };
    std::atomic<bool> hasEnoughAudio { false };
    std::atomic<bool> isAnalyzing { false };

    void analyzeFrame();
    void updateEstimates();
    void estimateKey();
    void estimateTempo();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyTempoAnalyzerAudioProcessor)
};
