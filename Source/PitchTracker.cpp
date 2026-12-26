#include "PitchTracker.h"
#include <algorithm>
#include <cmath>

void MawjPitchTracker::prepare (double sampleRate)
{
    decimationFactor = std::max (2, (int) std::ceil (sampleRate / 48000.0));
    sampleRateHz = std::max (4000.0, sampleRate / (double) decimationFactor);
    ring.assign (ringSize, 0.0f);
    window.assign (windowSize, 0.0f);
    difference.assign (windowSize / 2 + 1, 0.0);
    writePosition = 0;
    samplesSinceAnalysis = 0;
    samplesWritten = 0;
    frequencyHz.store (0.0, std::memory_order_relaxed);
    confidence.store (0.0, std::memory_order_relaxed);
}

void MawjPitchTracker::process (const float* samples, int numSamples) noexcept
{
    if (samples == nullptr || ring.size() != ringSize) return;
    for (int i = 0; i < numSamples; i += decimationFactor)
    {
        float filtered = 0.0f;
        int count = 0;
        for (int j = 0; j < decimationFactor && i + j < numSamples; ++j)
        {
            filtered += samples[i + j];
            ++count;
        }
        filtered /= (float) std::max (1, count);
        ring[(size_t) writePosition] = filtered;
        samplesWritten = std::min (samplesWritten + 1, ringSize);
        writePosition = (writePosition + 1) % ringSize;
        if (++samplesSinceAnalysis >= analysisHop)
        {
            samplesSinceAnalysis = 0;
            if (samplesWritten >= windowSize) analyse();
        }
    }
}

void MawjPitchTracker::analyse() noexcept
{
    const int start = (writePosition - windowSize + ringSize) % ringSize;
    double energy = 0.0;
    for (int i = 0; i < windowSize; ++i)
    {
        const float value = ring[(size_t) ((start + i) % ringSize)];
        window[(size_t) i] = value;
        energy += (double) value * (double) value;
    }
    const double rms = std::sqrt (energy / (double) windowSize);
    if (rms < 0.004)
    {
        frequencyHz.store (0.0, std::memory_order_relaxed);
        confidence.store (0.0, std::memory_order_relaxed);
        return;
    }

    const int minTau = std::max (2, (int) (sampleRateHz / 1000.0));
    const int maxTau = std::min (windowSize / 2, (int) (sampleRateHz / 65.0));
    if (maxTau <= minTau) return;

    double runningDifference = 0.0;
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        double sum = 0.0;
        const int count = windowSize - tau;
        for (int i = 0; i < count; ++i)
        {
            const double delta = (double) window[(size_t) i] - (double) window[(size_t) (i + tau)];
            sum += delta * delta;
        }
        difference[(size_t) tau] = sum;
        runningDifference += sum;
        difference[(size_t) tau] = runningDifference > 1.0e-12
            ? sum * (double) tau / runningDifference : 1.0;
    }

    int bestTau = 0;
    for (int tau = minTau; tau <= maxTau; ++tau)
    {
        if (difference[(size_t) tau] < 0.16)
        {
            while (tau + 1 <= maxTau && difference[(size_t) (tau + 1)] < difference[(size_t) tau]) ++tau;
            bestTau = tau;
            break;
        }
    }
    if (bestTau == 0)
    {
        double bestValue = 0.22;
        for (int tau = minTau; tau <= maxTau; ++tau)
            if (difference[(size_t) tau] < bestValue) { bestValue = difference[(size_t) tau]; bestTau = tau; }
    }
    if (bestTau == 0)
    {
        frequencyHz.store (0.0, std::memory_order_relaxed);
        confidence.store (0.0, std::memory_order_relaxed);
        return;
    }

    double refinedTau = (double) bestTau;
    if (bestTau > minTau && bestTau < maxTau)
    {
        const double left = difference[(size_t) (bestTau - 1)];
        const double center = difference[(size_t) bestTau];
        const double right = difference[(size_t) (bestTau + 1)];
        const double denominator = left - 2.0 * center + right;
        if (std::abs (denominator) > 1.0e-9)
            refinedTau += 0.5 * (left - right) / denominator;
    }
    const double estimate = sampleRateHz / std::max ((double) minTau, refinedTau);
    frequencyHz.store (estimate, std::memory_order_relaxed);
    confidence.store (std::clamp (1.0 - difference[(size_t) bestTau], 0.0, 1.0), std::memory_order_relaxed);
}


