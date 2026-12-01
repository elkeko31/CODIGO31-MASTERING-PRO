#include "codigo31/dsp/stereo_engine.hpp"

#include <algorithm>
#include <cmath>

namespace codigo31::dsp {
namespace {
float finite_or(const float value, const float fallback) noexcept {
    return std::isfinite(value) ? value : fallback;
}
}

bool StereoEngine::prepare(const std::uint32_t sample_rate,
                           const std::uint32_t channels,
                           const std::size_t maximum_frames) noexcept {
    if (sample_rate < 8000 || channels != 2 || maximum_frames == 0) {
        sample_rate_ = 0;
        maximum_frames_ = 0;
        return false;
    }
    sample_rate_ = sample_rate;
    maximum_frames_ = maximum_frames;
    set_parameters(parameters_);
    reset();
    return true;
}

void StereoEngine::set_parameters(const StereoEngineParameters& requested) noexcept {
    parameters_.width = std::clamp(finite_or(requested.width, 1.0F), 0.0F, 2.0F);
    parameters_.bass_mono_enabled = requested.bass_mono_enabled;
    parameters_.bass_mono_hz = std::clamp(
        finite_or(requested.bass_mono_hz, 120.0F), 20.0F,
        static_cast<float>(sample_rate_ > 0 ? sample_rate_ / 2U : 24000U) * 0.45F);
    if (sample_rate_ > 0) {
        const float cutoff = std::min(parameters_.bass_mono_hz,
                                      static_cast<float>(sample_rate_) * 0.45F);
        bass_filter_coefficient_ =
            1.0F - std::exp(-2.0F * 3.14159265358979323846F * cutoff /
                            static_cast<float>(sample_rate_));
    } else {
        bass_filter_coefficient_ = 0.0F;
    }
}

const StereoEngineParameters& StereoEngine::parameters() const noexcept {
    return parameters_;
}

void StereoEngine::reset() noexcept {
    low_side_state_ = 0.0F;
}

bool StereoEngine::process(const AudioBuffer& input, AudioBuffer& output) noexcept {
    if (sample_rate_ == 0 || !input.is_valid() || input.sample_rate != sample_rate_ ||
        input.channels != 2 || input.frame_count() > maximum_frames_ ||
        !output.is_valid() || output.sample_rate != sample_rate_ ||
        output.channels != 2 || output.frame_count() != input.frame_count()) {
        return false;
    }

    for (std::size_t frame = 0; frame < input.frame_count(); ++frame) {
        const float left = std::isfinite(input.samples[frame * 2])
                               ? input.samples[frame * 2] : 0.0F;
        const float right = std::isfinite(input.samples[frame * 2 + 1])
                                ? input.samples[frame * 2 + 1] : 0.0F;
        const float mid = 0.5F * (left + right);
        const float side = 0.5F * (left - right);

        float usable_side = side;
        if (parameters_.bass_mono_enabled) {
            low_side_state_ += bass_filter_coefficient_ * (side - low_side_state_);
            usable_side -= low_side_state_;
        }

        const float scaled_side = usable_side * parameters_.width;
        const float out_left = mid + scaled_side;
        const float out_right = mid - scaled_side;
        output.samples[frame * 2] = std::isfinite(out_left) ? out_left : 0.0F;
        output.samples[frame * 2 + 1] = std::isfinite(out_right) ? out_right : 0.0F;
    }
    return true;
}

} // namespace codigo31::dsp
