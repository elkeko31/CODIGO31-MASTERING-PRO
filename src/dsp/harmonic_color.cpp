#include "codigo31/dsp/harmonic_color.hpp"

#include <algorithm>
#include <cmath>

namespace codigo31::dsp {
namespace {
float finite_or(const float value, const float fallback) noexcept {
    return std::isfinite(value) ? value : fallback;
}
float db_to_linear(const float db) noexcept {
    return std::pow(10.0F, db / 20.0F);
}
}

bool HarmonicColor::prepare(const std::uint32_t sample_rate,
                            const std::uint32_t channels,
                            const std::size_t maximum_frames) noexcept {
    if (sample_rate == 0 || channels == 0 || channels > 8 || maximum_frames == 0) {
        sample_rate_ = channels_ = 0;
        maximum_frames_ = 0;
        return false;
    }
    sample_rate_ = sample_rate;
    channels_ = channels;
    maximum_frames_ = maximum_frames;
    set_parameters(parameters_);
    reset();
    return true;
}

void HarmonicColor::set_parameters(const HarmonicColorParameters& requested) noexcept {
    parameters_.drive_db = std::clamp(finite_or(requested.drive_db, 0.0F), 0.0F, 18.0F);
    parameters_.mix = std::clamp(finite_or(requested.mix, 1.0F), 0.0F, 1.0F);
    parameters_.output_db = std::clamp(finite_or(requested.output_db, 0.0F), -12.0F, 12.0F);
    saturation_amount_ = parameters_.drive_db / 18.0F;
    output_gain_ = db_to_linear(parameters_.output_db);
}

const HarmonicColorParameters& HarmonicColor::parameters() const noexcept {
    return parameters_;
}

void HarmonicColor::reset() noexcept {}

bool HarmonicColor::process(const AudioBuffer& input, AudioBuffer& output) const noexcept {
    if (sample_rate_ == 0 || !input.is_valid() || input.sample_rate != sample_rate_ ||
        input.channels != channels_ || input.frame_count() > maximum_frames_ ||
        !output.is_valid() || output.sample_rate != sample_rate_ ||
        output.channels != channels_ || output.frame_count() != input.frame_count()) {
        return false;
    }

    constexpr float curve_drive = 2.5F;
    constexpr float curve_norm = 1.0F / 0.9866143F; // 1 / tanh(2.5)
    for (std::size_t i = 0; i < input.samples.size(); ++i) {
        const float x = std::isfinite(input.samples[i]) ? input.samples[i] : 0.0F;
        float colored = x;
        if (saturation_amount_ > 0.0F) {
            const float saturated = std::tanh(curve_drive * x) * curve_norm;
            colored = x + saturation_amount_ * (saturated - x);
        }
        const float wet = colored * output_gain_;
        const float y = x + parameters_.mix * (wet - x);
        output.samples[i] = std::isfinite(y) ? y : 0.0F;
    }
    return true;
}

} // namespace codigo31::dsp
