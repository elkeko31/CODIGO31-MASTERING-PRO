#include "codigo31/dsp/mastering_chain.hpp"

#include <algorithm>
#include <limits>

namespace codigo31::dsp {

bool MasteringChain::prepare(const std::uint32_t sample_rate,
                             const std::uint32_t channels,
                             const std::size_t maximum_frames) {
    if (sample_rate == 0 || channels == 0 || channels > 8 || maximum_frames == 0 ||
        maximum_frames > std::numeric_limits<std::size_t>::max() / channels) return false;

    const std::size_t sample_count = maximum_frames * channels;
    try {
        eq_buffer_.samples.assign(sample_count, 0.0F);
        dynamics_buffer_.samples.assign(sample_count, 0.0F);
        color_buffer_.samples.assign(sample_count, 0.0F);
        stereo_buffer_.samples.assign(sample_count, 0.0F);
    } catch (...) {
        eq_buffer_.samples.clear();
        dynamics_buffer_.samples.clear();
        color_buffer_.samples.clear();
        stereo_buffer_.samples.clear();
        sample_rate_ = channels_ = 0;
        maximum_frames_ = 0;
        return false;
    }

    sample_rate_ = sample_rate;
    channels_ = channels;
    maximum_frames_ = maximum_frames;
    eq_buffer_.sample_rate = dynamics_buffer_.sample_rate = color_buffer_.sample_rate = stereo_buffer_.sample_rate = sample_rate;
    eq_buffer_.channels = dynamics_buffer_.channels = color_buffer_.channels = stereo_buffer_.channels = channels;

    for (auto& filter : eq_) filter = BiquadFilter(sample_rate, channels);
    if (!dynamics_.prepare(sample_rate, channels, maximum_frames) ||
        !color_.prepare(sample_rate, channels, maximum_frames) ||
        (channels == 2 && !stereo_.prepare(sample_rate, channels, maximum_frames)) ||
        !limiter_.prepare(sample_rate, channels, maximum_frames)) {
        sample_rate_ = channels_ = 0;
        maximum_frames_ = 0;
        return false;
    }
    set_parameters(parameters_);
    reset();
    return true;
}

void MasteringChain::set_parameters(const MasteringChainParameters& parameters) noexcept {
    parameters_ = parameters;
    for (std::size_t i = 0; i < eq_.size(); ++i) eq_[i].configure(parameters_.eq[i]);
    dynamics_.set_parameters(parameters_.dynamics);
    color_.set_parameters(parameters_.color);
    stereo_.set_parameters(parameters_.stereo);
    limiter_.set_parameters(parameters_.limiter);
}

const MasteringChainParameters& MasteringChain::parameters() const noexcept {
    return parameters_;
}

void MasteringChain::reset() noexcept {
    for (auto& filter : eq_) filter.reset();
    dynamics_.reset();
    color_.reset();
    stereo_.reset();
    limiter_.reset();
}

bool MasteringChain::process(const AudioBuffer& input, AudioBuffer& output) noexcept {
    if (sample_rate_ == 0 || !input.is_valid() || input.sample_rate != sample_rate_ ||
        input.channels != channels_ || input.frame_count() > maximum_frames_ ||
        !output.is_valid() || output.sample_rate != sample_rate_ ||
        output.channels != channels_ || output.frame_count() != input.frame_count()) return false;

    const std::size_t sample_count = input.samples.size();
    std::copy(input.samples.begin(), input.samples.end(), eq_buffer_.samples.begin());
    eq_buffer_.samples.resize(sample_count);
    dynamics_buffer_.samples.resize(sample_count);
    color_buffer_.samples.resize(sample_count);
    stereo_buffer_.samples.resize(sample_count);

    if (parameters_.enable_eq) {
        for (auto& filter : eq_) filter.process(eq_buffer_);
    }

    const AudioBuffer* current = &eq_buffer_;
    if (parameters_.enable_multiband) {
        if (!dynamics_.process(*current, dynamics_buffer_)) return false;
        current = &dynamics_buffer_;
    }

    if (parameters_.enable_color) {
        if (!color_.process(*current, color_buffer_)) return false;
        current = &color_buffer_;
    }

    if (parameters_.enable_stereo) {
        if (!stereo_.process(*current, stereo_buffer_)) return false;
        current = &stereo_buffer_;
    }

    if (parameters_.enable_limiter) {
        return limiter_.process(*current, output);
    }

    std::copy(current->samples.begin(), current->samples.end(), output.samples.begin());
    return true;
}

const ThreeBandDynamics& MasteringChain::dynamics() const noexcept { return dynamics_; }
TruePeakLimiterMeter MasteringChain::limiter_meter() const noexcept { return limiter_.meter(); }

} // namespace codigo31::dsp
