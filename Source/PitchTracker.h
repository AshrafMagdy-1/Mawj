#pragma once
#include <atomic>
#include <vector>

class MawjPitchTracker
{
public:
    void prepare (double sampleRate);
    void process (const float* monoSamples, int numSamples) noexcept;
    double getFrequencyHz() const noexcept { return frequencyHz.load (std::memory_order_relaxed); }
    double getConfidence() const noexcept { return confidence.load (std::memory_order_relaxed); }

private:
    void analyse() noexcept;
    static constexpr int windowSize = 2048;
    static constexpr int ringSize = 4096;
    static constexpr int analysisHop = 256;
    std::vector<float> ring;
    std::vector<float> window;
    std::vector<double> difference;
    double sampleRateHz = 48000.0;
    int decimationFactor = 2;
    int writePosition = 0;
    int samplesSinceAnalysis = 0;
    int samplesWritten = 0;
    std::atomic<double> frequencyHz { 0.0 };
    std::atomic<double> confidence { 0.0 };
};

