#include "codigo31/dsp/three_band_crossover.hpp"

#include <algorithm>
#include <cmath>

namespace codigo31::dsp {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kButterworthQ = 0.7071067811865476;
}

void ThreeBandCrossover::Biquad::configure_lowpass(const double sample_rate,
                                                    const double frequency) noexcept {
    const double w = 2.0 * kPi * frequency / sample_rate;
    const double c = std::cos(w);
    const double alpha = std::sin(w) / (2.0 * kButterworthQ);
    const double a0 = 1.0 + alpha;
    b0 = ((1.0 - c) * 0.5) / a0;
    b1 = (1.0 - c) / a0;
    b2 = b0;
    a1 = (-2.0 * c) / a0;
    a2 = (1.0 - alpha) / a0;
}

void ThreeBandCrossover::Biquad::configure_highpass(const double sample_rate,
                                                     const double frequency) noexcept {
    const double w = 2.0 * kPi * frequency / sample_rate;
    const double c = std::cos(w);
    const double alpha = std::sin(w) / (2.0 * kButterworthQ);
    const double a0 = 1.0 + alpha;
    b0 = ((1.0 + c) * 0.5) / a0;
    b1 = (-(1.0 + c)) / a0;
    b2 = b0;
    a1 = (-2.0 * c) / a0;
    a2 = (1.0 - alpha) / a0;
}

double ThreeBandCrossover::Biquad::process(const double input,
                                           const std::uint32_t channel) noexcept {
    const double output = b0 * input + z1[channel];
    z1[channel] = b1 * input - a1 * output + z2[channel];
    z2[channel] = b2 * input - a2 * output;
    return output;
}

void ThreeBandCrossover::Biquad::reset() noexcept {
    for (std::uint32_t channel = 0; channel < 8; ++channel) {
        z1[channel] = 0.0;
        z2[channel] = 0.0;
    }
}

ThreeBandCrossover::ThreeBandCrossover(const std::uint32_t sample_rate,
                                       const std::uint32_t channels) noexcept
    : sample_rate_(std::max<std::uint32_t>(sample_rate, 1)),
      channels_(std::clamp<std::uint32_t>(channels, 1, 8)) {
    configure(parameters_);
}

void ThreeBandCrossover::configure(const ThreeBandCrossoverParameters& requested) noexcept {
    const double nyquist = static_cast<double>(sample_rate_) * 0.5;
    const double max_frequency = std::max(0.01, nyquist * 0.90);
    const double min_frequency = std::min(20.0, max_frequency * 0.10);
    const double max_low_frequency = std::max(
        min_frequency, std::min(1000.0, max_frequency / 2.0));
    const double low_requested = std::isfinite(requested.low_crossover_hz)
        ? requested.low_crossover_hz : 250.0;
    const double high_requested = std::isfinite(requested.high_crossover_hz)
        ? requested.high_crossover_hz : 2500.0;

    const double low = std::clamp(low_requested, min_frequency, max_low_frequency);
    const double high_min = std::min(max_frequency, low * 1.5);
    const double high = std::clamp(high_requested, high_min, max_frequency);

    parameters_.low_crossover_hz = static_cast<float>(low);
    parameters_.high_crossover_hz = static_cast<float>(high);

    low_lp_a_.configure_lowpass(sample_rate_, low);
    low_lp_b_.configure_lowpass(sample_rate_, low);
    low_hp_a_.configure_highpass(sample_rate_, low);
    low_hp_b_.configure_highpass(sample_rate_, low);
    mid_lp_a_.configure_lowpass(sample_rate_, high);
    mid_lp_b_.configure_lowpass(sample_rate_, high);
    high_hp_a_.configure_highpass(sample_rate_, high);
    high_hp_b_.configure_highpass(sample_rate_, high);
    reset();
}

void ThreeBandCrossover::reset() noexcept {
    low_lp_a_.reset(); low_lp_b_.reset();
    low_hp_a_.reset(); low_hp_b_.reset();
    mid_lp_a_.reset(); mid_lp_b_.reset();
    high_hp_a_.reset(); high_hp_b_.reset();
}

const ThreeBandCrossoverParameters& ThreeBandCrossover::parameters() const noexcept {
    return parameters_;
}

bool ThreeBandCrossover::process(const AudioBuffer& input,
                                 AudioBuffer& low,
                                 AudioBuffer& mid,
                                 AudioBuffer& high) noexcept {
    const auto matches_input = [this, &input](const AudioBuffer& output) noexcept {
        return output.is_valid() &&
               output.sample_rate == sample_rate_ &&
               output.channels == channels_ &&
               output.frame_count() == input.frame_count();
    };

    if (!input.is_valid() || input.sample_rate != sample_rate_ ||
        input.channels != channels_ || !matches_input(low) ||
        !matches_input(mid) || !matches_input(high)) {
        return false;
    }

    for (std::size_t frame = 0; frame < input.frame_count(); ++frame) {
        for (std::uint32_t channel = 0; channel < channels_; ++channel) {
            const std::size_t index = frame * channels_ + channel;
            const double sample = std::isfinite(input.samples[index])
                ? static_cast<double>(input.samples[index]) : 0.0;

            const double low_sample = low_lp_b_.process(
                low_lp_a_.process(sample, channel), channel);
            const double low_high_sample = low_hp_b_.process(
                low_hp_a_.process(sample, channel), channel);
            const double mid_sample = mid_lp_b_.process(
                mid_lp_a_.process(low_high_sample, channel), channel);
            const double high_sample = high_hp_b_.process(
                high_hp_a_.process(low_high_sample, channel), channel);

            low.samples[index] = static_cast<float>(low_sample);
            mid.samples[index] = static_cast<float>(mid_sample);
            high.samples[index] = static_cast<float>(high_sample);
        }
    }
    return true;
}

} // namespace codigo31::dsp
