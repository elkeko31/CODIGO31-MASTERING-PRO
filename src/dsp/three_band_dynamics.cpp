#include "codigo31/dsp/three_band_dynamics.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace codigo31::dsp {
namespace {
float finite_mix(const float value) noexcept {
    return std::isfinite(value) ? std::clamp(value, 0.0F, 2.0F) : 1.0F;
}
}

bool ThreeBandDynamics::prepare(const std::uint32_t sample_rate,
                                const std::uint32_t channels,
                                const std::size_t maximum_frames) {
    if (sample_rate == 0 || channels == 0 || channels > 8 || maximum_frames == 0 ||
        maximum_frames > std::numeric_limits<std::size_t>::max() / channels) {
        return false;
    }

    try {
        const std::size_t sample_count = maximum_frames * channels;
        low_buffer_.samples.assign(sample_count, 0.0F);
        mid_buffer_.samples.assign(sample_count, 0.0F);
        high_buffer_.samples.assign(sample_count, 0.0F);
    } catch (...) {
        low_buffer_.samples.clear();
        mid_buffer_.samples.clear();
        high_buffer_.samples.clear();
        sample_rate_ = channels_ = 0;
        maximum_frames_ = 0;
        return false;
    }

    sample_rate_ = sample_rate;
    channels_ = channels;
    maximum_frames_ = maximum_frames;
    low_buffer_.sample_rate = mid_buffer_.sample_rate = high_buffer_.sample_rate = sample_rate;
    low_buffer_.channels = mid_buffer_.channels = high_buffer_.channels = channels;

    crossover_ = ThreeBandCrossover(sample_rate, channels);
    crossover_.configure(parameters_.crossover);
    low_compressor_ = Compressor(sample_rate);
    mid_compressor_ = Compressor(sample_rate);
    high_compressor_ = Compressor(sample_rate);
    low_compressor_.set_parameters(parameters_.low);
    mid_compressor_.set_parameters(parameters_.mid);
    high_compressor_.set_parameters(parameters_.high);
    reset();
    return true;
}

void ThreeBandDynamics::set_parameters(const ThreeBandDynamicsParameters& parameters) noexcept {
    parameters_.crossover = parameters.crossover;
    parameters_.low = parameters.low;
    parameters_.mid = parameters.mid;
    parameters_.high = parameters.high;
    parameters_.low_mix = finite_mix(parameters.low_mix);
    parameters_.mid_mix = finite_mix(parameters.mid_mix);
    parameters_.high_mix = finite_mix(parameters.high_mix);

    crossover_.configure(parameters_.crossover);
    low_compressor_.set_parameters(parameters_.low);
    mid_compressor_.set_parameters(parameters_.mid);
    high_compressor_.set_parameters(parameters_.high);
}

const ThreeBandDynamicsParameters& ThreeBandDynamics::parameters() const noexcept {
    return parameters_;
}

CompressorMeter ThreeBandDynamics::low_meter() const noexcept { return low_compressor_.meter(); }
CompressorMeter ThreeBandDynamics::mid_meter() const noexcept { return mid_compressor_.meter(); }
CompressorMeter ThreeBandDynamics::high_meter() const noexcept { return high_compressor_.meter(); }

void ThreeBandDynamics::reset() noexcept {
    crossover_.reset();
    low_compressor_.reset();
    mid_compressor_.reset();
    high_compressor_.reset();
}

bool ThreeBandDynamics::process(const AudioBuffer& input, AudioBuffer& output) noexcept {
    if (sample_rate_ == 0 || !input.is_valid() || input.sample_rate != sample_rate_ ||
        input.channels != channels_ || input.frame_count() > maximum_frames_ ||
        !output.is_valid() || output.sample_rate != sample_rate_ ||
        output.channels != channels_ || output.frame_count() != input.frame_count()) {
        return false;
    }

    const std::size_t samples = input.samples.size();
    low_buffer_.samples.resize(samples);
    mid_buffer_.samples.resize(samples);
    high_buffer_.samples.resize(samples);

    if (!crossover_.process(input, low_buffer_, mid_buffer_, high_buffer_)) {
        return false;
    }

    low_compressor_.process(low_buffer_);
    mid_compressor_.process(mid_buffer_);
    high_compressor_.process(high_buffer_);

    for (std::size_t i = 0; i < samples; ++i) {
        const double low = static_cast<double>(low_buffer_.samples[i]) * parameters_.low_mix;
        const double mid = static_cast<double>(mid_buffer_.samples[i]) * parameters_.mid_mix;
        const double high = static_cast<double>(high_buffer_.samples[i]) * parameters_.high_mix;
        const double sum = low + mid + high;
        output.samples[i] = std::isfinite(sum) ? static_cast<float>(sum) : 0.0F;
    }
    return true;
}

} // namespace codigo31::dsp
