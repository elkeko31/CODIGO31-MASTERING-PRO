#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/three_band_crossover.hpp"

#include <cmath>
#include <cstddef>
#include <limits>

namespace {
constexpr double kPi = 3.14159265358979323846;

double measure_recombined_gain(const double frequency) {
    constexpr std::uint32_t sample_rate = 48000;
    constexpr std::size_t frames = 48000;
    codigo31::AudioBuffer input{sample_rate, 1, {}};
    codigo31::AudioBuffer low{sample_rate, 1, {}};
    codigo31::AudioBuffer mid{sample_rate, 1, {}};
    codigo31::AudioBuffer high{sample_rate, 1, {}};
    input.samples.resize(frames);
    low.samples.resize(frames);
    mid.samples.resize(frames);
    high.samples.resize(frames);

    for (std::size_t i = 0; i < frames; ++i) {
        input.samples[i] = static_cast<float>(0.5 * std::sin(
            2.0 * kPi * frequency * static_cast<double>(i) / sample_rate));
    }

    codigo31::dsp::ThreeBandCrossover crossover(sample_rate, 1);
    if (!crossover.process(input, low, mid, high)) return -1.0;

    double input_energy = 0.0;
    double output_energy = 0.0;
    for (std::size_t i = frames / 2; i < frames; ++i) {
        const double original = input.samples[i];
        const double recombined = static_cast<double>(low.samples[i]) +
                                  mid.samples[i] + high.samples[i];
        input_energy += original * original;
        output_energy += recombined * recombined;
    }
    return std::sqrt(output_energy / input_energy);
}
}

int main() {
    // A unity recombination should preserve the level across low, mid and high bands.
    for (const double frequency : {80.0, 250.0, 1000.0, 2500.0, 8000.0, 16000.0}) {
        const double gain = measure_recombined_gain(frequency);
        if (!std::isfinite(gain) || std::abs(gain - 1.0) > 0.025) return 1;
    }

    // Stereo channels are processed independently with identical crossover timing.
    codigo31::AudioBuffer input{48000, 2, {}};
    codigo31::AudioBuffer low{48000, 2, {}};
    codigo31::AudioBuffer mid{48000, 2, {}};
    codigo31::AudioBuffer high{48000, 2, {}};
    input.samples.resize(4096, 0.0F);
    low.samples.resize(4096);
    mid.samples.resize(4096);
    high.samples.resize(4096);
    for (std::size_t frame = 0; frame < 2048; ++frame) {
        const float sample = static_cast<float>(0.4 * std::sin(2.0 * kPi * 1000.0 * frame / 48000.0));
        input.samples[frame * 2] = sample;
        input.samples[frame * 2 + 1] = sample;
    }
    codigo31::dsp::ThreeBandCrossover stereo_crossover(48000, 2);
    if (!stereo_crossover.process(input, low, mid, high)) return 2;
    for (std::size_t i = 0; i < low.samples.size(); ++i) {
        if (std::abs(low.samples[i] - low.samples[(i / 2) * 2]) > 1e-6F ||
            std::abs(mid.samples[i] - mid.samples[(i / 2) * 2]) > 1e-6F ||
            std::abs(high.samples[i] - high.samples[(i / 2) * 2]) > 1e-6F) return 3;
    }

    // Wrong-sized output must be rejected without resizing or writing.
    codigo31::AudioBuffer bad{48000, 2, {0.0F}};
    if (stereo_crossover.process(input, bad, mid, high)) return 4;
    if (bad.samples.size() != 1) return 5;

    // Non-finite input samples are safely silenced.
    input.samples[0] = std::numeric_limits<float>::quiet_NaN();
    if (!stereo_crossover.process(input, low, mid, high)) return 6;
    if (!std::isfinite(low.samples[0]) || !std::isfinite(mid.samples[0]) ||
        !std::isfinite(high.samples[0])) return 7;

    return 0;
}
