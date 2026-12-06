#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <numeric>

namespace
{
    const std::array<const char*, 12> noteNames {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    // Krumhansl-Schmuckler tonal profiles, rotated for each tonic.
    const std::array<float, 12> majorProfile {
        6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f,
        2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f
    };
    const std::array<float, 12> minorProfile {
        6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f,
        2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f
    };

    float correlation(const std::array<float, 12>& a, const std::array<float, 12>& b)
    {
        float ma = 0.0f, mb = 0.0f;
        for (int i = 0; i < 12; ++i) { ma += a[(size_t)i]; mb += b[(size_t)i]; }
        ma /= 12.0f; mb /= 12.0f;
        float numerator = 0.0f, da = 0.0f, db = 0.0f;
        for (int i = 0; i < 12; ++i)
        {
            const float x = a[(size_t)i] - ma;
            const float y = b[(size_t)i] - mb;
            numerator += x * y; da += x * x; db += y * y;
        }
        return numerator / std::sqrt(std::max(1.0e-12f, da * db));
    }
}

KeyTempoAnalyzerAudioProcessor::KeyTempoAnalyzerAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void KeyTempoAnalyzerAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    resetAnalysis();
}

void KeyTempoAnalyzerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = getTotalNumInputChannels();
    const int samples = buffer.getNumSamples();

    for (int i = 0; i < samples; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            mono += buffer.getReadPointer(ch)[i];
        mono /= (float) juce::jmax(1, channels);

        fftData[(size_t)fftFill++] = mono;
        if (fftFill >= fftSize)
        {
            analyzeFrame();
            // 50% overlap: retain the second half for the next frame.
            std::move(fftData.begin() + hopSize, fftData.end(), fftData.begin());
            fftFill = hopSize;
        }
    }

    samplesSinceReport += samples;
    if (samplesSinceReport >= (int)(currentSampleRate * 2.0))
    {
        samplesSinceReport = 0;
        updateEstimates();
    }
}

void KeyTempoAnalyzerAudioProcessor::analyzeFrame()
{
    std::array<float, fftSize> frame {};
    std::copy(fftData.begin(), fftData.end(), frame.begin());
    window.multiplyWithWindowingTable(frame.data(), fftSize);
    fft.performFrequencyOnlyForwardTransform(frame.data());

    float flux = 0.0f;
    const float binHz = (float) currentSampleRate / (float) fftSize;
    for (int bin = 2; bin < fftSize / 2; ++bin)
    {
        const float hz = bin * binHz;
        if (hz < 45.0f || hz > 5000.0f) continue;
        const float magnitude = frame[(size_t)bin];
        const float positiveChange = juce::jmax(0.0f, magnitude - previousMagnitude[(size_t)bin]);
        flux += positiveChange;
        previousMagnitude[(size_t)bin] = magnitude;

        if (hz >= 55.0f && hz <= 2000.0f)
        {
            const float midi = 69.0f + 12.0f * std::log2(hz / 440.0f);
            const int pitchClass = ((int)std::lround(midi) % 12 + 12) % 12;
            // Down-weight very high bins and favor stable tonal energy.
            const float weight = 1.0f / (1.0f + hz / 1800.0f);
            chroma[(size_t)pitchClass] += magnitude * weight;
        }
    }

    const int write = onsetWrite.load(std::memory_order_relaxed);
    onsetStrength[(size_t)(write % maxOnsets)] = std::sqrt(flux);
    onsetWrite.store(write + 1, std::memory_order_relaxed);
    analyzedSeconds += (double)hopSize / currentSampleRate;
    if (analyzedSeconds >= 3.0)
        hasEnoughAudio.store(true, std::memory_order_relaxed);
}

void KeyTempoAnalyzerAudioProcessor::updateEstimates()
{
    isAnalyzing.store(true, std::memory_order_relaxed);
    estimateKey();
    estimateTempo();
    isAnalyzing.store(false, std::memory_order_relaxed);
}

void KeyTempoAnalyzerAudioProcessor::estimateKey()
{
    float total = 0.0f;
    for (float v : chroma) total += v;
    if (total < 1.0e-5f) return;

    float best = -2.0f, second = -2.0f;
    int bestKey = -1, bestMode = -1;
    for (int tonic = 0; tonic < 12; ++tonic)
    {
        std::array<float, 12> rotatedMajor {}, rotatedMinor {};
        for (int i = 0; i < 12; ++i)
        {
            rotatedMajor[(size_t)i] = majorProfile[(size_t)((i - tonic + 12) % 12)];
            rotatedMinor[(size_t)i] = minorProfile[(size_t)((i - tonic + 12) % 12)];
        }
        const float majorScore = correlation(chroma, rotatedMajor);
        const float minorScore = correlation(chroma, rotatedMinor);
        for (int mode = 0; mode < 2; ++mode)
        {
            const float score = mode == 0 ? majorScore : minorScore;
            if (score > best) { second = best; best = score; bestKey = tonic; bestMode = mode; }
            else if (score > second) second = score;
        }
    }
    keyIndex.store(bestKey);
    modeIndex.store(bestMode);
    keyConfidence.store(juce::jlimit(0.0f, 100.0f, (best - second) * 180.0f));
}

void KeyTempoAnalyzerAudioProcessor::estimateTempo()
{
    const int count = juce::jmin(onsetWrite.load(std::memory_order_relaxed), maxOnsets);
    if (count < 35 || analyzedSeconds < 6.0) return;

    // Copy the most recent onset envelope into chronological order.
    std::vector<float> env((size_t)count);
    const int start = onsetWrite.load(std::memory_order_relaxed) - count;
    for (int i = 0; i < count; ++i)
        env[(size_t)i] = onsetStrength[(size_t)((start + i) % maxOnsets)];

    const float mean = std::accumulate(env.begin(), env.end(), 0.0f) / (float)count;
    for (auto& v : env) v = std::max(0.0f, v - mean);

    const float frameRate = (float)currentSampleRate / (float)hopSize;
    const int minLag = juce::jmax(1, (int)std::floor(frameRate * 60.0f / 240.0f));
    const int maxLag = juce::jmin(count / 2, (int)std::ceil(frameRate * 60.0f / 55.0f));
    float bestScore = 0.0f;
    int bestLag = 0;
    std::vector<float> scores((size_t)(maxLag + 1), 0.0f);

    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double sum = 0.0;
        for (int i = lag; i < count; ++i)
            sum += (double)env[(size_t)i] * env[(size_t)(i - lag)];
        const float score = (float)(sum / (double)(count - lag));
        scores[(size_t)lag] = score;
        if (score > bestScore) { bestScore = score; bestLag = lag; }
    }
    if (bestLag == 0 || bestScore <= 1.0e-9f) return;

    // Prefer a musically plausible fundamental when half/double-time peaks are close.
    int chosenLag = bestLag;
    if (bestLag * 2 <= maxLag && scores[(size_t)(bestLag * 2)] > bestScore * 0.88f)
        chosenLag = bestLag * 2;
    if (bestLag / 2 >= minLag && scores[(size_t)(bestLag / 2)] > bestScore * 0.92f)
        chosenLag = bestLag / 2;

    float estimate = 60.0f * frameRate / (float)chosenLag;
    // Refine peak location with parabolic interpolation.
    if (chosenLag > minLag && chosenLag < maxLag)
    {
        const float left = scores[(size_t)(chosenLag - 1)];
        const float center = scores[(size_t)chosenLag];
        const float right = scores[(size_t)(chosenLag + 1)];
        const float denom = left - 2.0f * center + right;
        if (std::abs(denom) > 1.0e-9f)
        {
            const float offset = 0.5f * (left - right) / denom;
            estimate = 60.0f * frameRate / ((float)chosenLag + juce::jlimit(-0.5f, 0.5f, offset));
        }
    }
    bpm.store(juce::jlimit(55.0f, 240.0f, estimate));
    bpmConfidence.store(juce::jlimit(0.0f, 100.0f, 100.0f * bestScore /
        (bestScore + 0.015f * mean * mean + 1.0e-9f)));
}

juce::String KeyTempoAnalyzerAudioProcessor::getDetectedKey() const
{
    const int k = keyIndex.load();
    return k < 0 ? "--" : noteNames[(size_t)k];
}
juce::String KeyTempoAnalyzerAudioProcessor::getDetectedMode() const
{
    const int m = modeIndex.load();
    return m == 0 ? "MAJOR" : (m == 1 ? "MINOR" : "--");
}
juce::String KeyTempoAnalyzerAudioProcessor::getKeyConfidence() const
{
    return juce::String(keyConfidence.load(), 0) + "%";
}
juce::String KeyTempoAnalyzerAudioProcessor::getDetectedBpm() const
{
    const float value = bpm.load();
    return value <= 0.0f ? "--" : juce::String(value, 1);
}
juce::String KeyTempoAnalyzerAudioProcessor::getBpmConfidence() const
{
    return juce::String(bpmConfidence.load(), 0) + "%";
}
juce::String KeyTempoAnalyzerAudioProcessor::getAnalysisStatus() const
{
    if (!hasEnoughAudio.load()) return "PLAY AUDIO — BUILDING ANALYSIS";
    return isAnalyzing.load() ? "ANALYZING..." : "LIVE ANALYSIS";
}
void KeyTempoAnalyzerAudioProcessor::resetAnalysis()
{
    chroma.fill(0.0f);
    previousMagnitude.fill(0.0f);
    onsetStrength.fill(0.0f);
    onsetWrite.store(0);
    fftData.fill(0.0f);
    fftFill = 0;
    samplesSinceReport = 0;
    analyzedSeconds = 0.0;
    keyIndex.store(-1); modeIndex.store(-1);
    keyConfidence.store(0.0f); bpm.store(0.0f); bpmConfidence.store(0.0f);
    hasEnoughAudio.store(false);
}

juce::AudioProcessorEditor* KeyTempoAnalyzerAudioProcessor::createEditor()
{
    return new KeyTempoAnalyzerAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KeyTempoAnalyzerAudioProcessor();
}
