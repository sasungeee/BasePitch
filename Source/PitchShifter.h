#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

class PitchShifter
{
public:
    void prepare(double sampleRate, float semitones)
    {
        // A 16 ms sweep places the nominal delay at its 8 ms midpoint.
        sweepSamples = std::max(4, 2 * static_cast<int>(std::lround(sampleRate * 0.008)));
        latency = minimumDelay + sweepSamples / 2;
        for (auto& channel : history)
            channel.resize(static_cast<std::size_t>(minimumDelay + sweepSamples + 2));

        smoothing = 1.0 - std::exp(-1.0 / (0.004 * sampleRate));
        reset(semitones);
    }

    void reset(float semitones) noexcept
    {
        for (auto& channel : history)
            std::fill(channel.begin(), channel.end(), 0.0f);

        writeIndex = 0;
        phase = 0.5;
        ratio = std::exp2(static_cast<double>(semitones) / 12.0);
        wet = std::abs(semitones) > 0.0f ? 1.0 : 0.0;
    }

    int getLatencySamples() const noexcept { return latency; }

    void process(float* const* channels, int channelCount, int sampleCount, float semitones) noexcept
    {
        const auto length = static_cast<int>(history.front().size());
        if (length == 0)
            return;

        const auto targetRatio = std::exp2(static_cast<double>(semitones) / 12.0);
        const bool shifting = std::abs(semitones) > 0.0f;
        const auto targetWet = shifting ? 1.0 : 0.0;

        for (int sample = 0; sample < sampleCount; ++sample)
        {
            ratio += smoothing * (targetRatio - ratio);
            wet += smoothing * (targetWet - wet);
            if (!shifting && wet < 0.0001)
            {
                wet = 0.0;
                ratio = 1.0;
                phase = 0.5;
            }

            auto dryIndex = writeIndex - latency;
            if (dryIndex < 0)
                dryIndex += length;

            // The read heads are half a cycle apart. Each fades to zero
            // as it wraps, so the discontinuity in its delay is inaudible.
            const auto otherPhase = phase < 0.5 ? phase + 0.5 : phase - 0.5;
            const auto weight = wet > 0.0
                ? static_cast<float>(0.5 - 0.5 * std::cos(6.283185307179586 * phase))
                : 1.0f;
            const auto firstDelay = minimumDelay + phase * sweepSamples;
            const auto secondDelay = minimumDelay + otherPhase * sweepSamples;

            for (int channel = 0; channel < channelCount; ++channel)
            {
                auto& line = history[static_cast<std::size_t>(channel)];
                line[static_cast<std::size_t>(writeIndex)] = channels[channel][sample];
                const auto dry = line[static_cast<std::size_t>(dryIndex)];
                auto output = dry;
                if (wet > 0.0)
                {
                    const auto first = read(line, firstDelay, length);
                    const auto second = read(line, secondDelay, length);
                    const auto shifted = second + weight * (first - second);
                    output += static_cast<float>(wet) * (shifted - dry);
                }
                channels[channel][sample] = output;
            }

            if (++writeIndex == length)
                writeIndex = 0;
            phase += (1.0 - ratio) / sweepSamples;
            phase -= std::floor(phase);
        }
    }

private:
    float read(const std::vector<float>& line, double delay, int length) const noexcept
    {
        auto position = writeIndex - delay;
        if (position < 0.0)
            position += length;

        const auto first = static_cast<int>(position);
        const auto next = first + 1 == length ? 0 : first + 1;
        const auto a = line[static_cast<std::size_t>(first)];
        const auto b = line[static_cast<std::size_t>(next)];
        return a + static_cast<float>(position - first) * (b - a);
    }

    static constexpr int minimumDelay = 2;
    std::array<std::vector<float>, 2> history;
    int sweepSamples = 0;
    int latency = 0;
    int writeIndex = 0;
    double smoothing = 0.0;
    double phase = 0.5;
    double ratio = 1.0;
    double wet = 0.0;
};
