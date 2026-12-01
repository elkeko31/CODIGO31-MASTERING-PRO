#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/biquad_filter.hpp"

#include <cmath>
#include <cstddef>

namespace {
constexpr double kPi = 3.14159265358979323846;

double measure_rms(const codigo31::dsp::FilterParameters& parameters,
                   const double frequency_hz) {
    constexpr std::uint32_t sample_rate = 48000;
    constexpr std::size_t frames = sample_rate / 2;

    codigo31::AudioBuffer buffer;
    buffer.sample_rate = sample_rate;
    buffer.channels = 1;
    buffer.samples.resize(frames);

    for (std::size_t frame = 0; frame < frames; ++frame) {
        buffer.samples[frame] = static_cast<float>(
            0.2 * std::sin(2.0 * kPi * frequency_hz *
                          static_cast<double>(frame) / sample_rate));
    }

    codigo31::dsp::BiquadFilter filter(sample_rate, 1);
    filter.configure(parameters);
    filter.process(buffer);

    double sum_squares = 0.0;
    constexpr std::size_t start = frames / 2;
    for (std::size_t i = start; i < frames; ++i) {
        const double sample = buffer.samples[i];
        if (!std::isfinite(sample)) return 0.0;
        sum_squares += sample * sample;
    }
    return std::sqrt(sum_squares / static_cast<double>(frames - start));
}
}

int main() {
    using codigo31::dsp::FilterParameters;
    using codigo31::dsp::FilterType;

    const FilterParameters flat{FilterType::Peak, 1000.0F, 0.707F, 0.0F};
    const double reference_1k = measure_rms(flat, 1000.0);
    if (!(reference_1k > 0.13 && reference_1k < 0.15)) return 1;

    const double lowpass_1k =
        measure_rms({FilterType::LowPass, 2000.0F, 0.707F, 0.0F}, 1000.0);
    const double lowpass_12k =
        measure_rms({FilterType::LowPass, 2000.0F, 0.707F, 0.0F}, 12000.0);
    if (!(lowpass_12k < lowpass_1k * 0.20)) return 2;

    const double highpass_80 =
        measure_rms({FilterType::HighPass, 500.0F, 0.707F, 0.0F}, 80.0);
    const double highpass_1k =
        measure_rms({FilterType::HighPass, 500.0F, 0.707F, 0.0F}, 1000.0);
    if (!(highpass_80 < highpass_1k * 0.20)) return 3;

    const double peak_flat = measure_rms(flat, 1000.0);
    const double peak_boost =
        measure_rms({FilterType::Peak, 1000.0F, 1.0F, 6.0F}, 1000.0);
    if (!(peak_boost > peak_flat * 1.7)) return 4;

    const double low_shelf_low =
        measure_rms({FilterType::LowShelf, 500.0F, 0.707F, 6.0F}, 100.0);
    const double low_shelf_high =
        measure_rms({FilterType::LowShelf, 500.0F, 0.707F, 6.0F}, 8000.0);
    if (!(low_shelf_low > low_shelf_high * 1.7)) return 5;

    const double high_shelf_high =
        measure_rms({FilterType::HighShelf, 2000.0F, 0.707F, 6.0F}, 8000.0);
    const double high_shelf_low =
        measure_rms({FilterType::HighShelf, 2000.0F, 0.707F, 6.0F}, 100.0);
    if (!(high_shelf_high > high_shelf_low * 1.7)) return 6;

    return 0;
}
