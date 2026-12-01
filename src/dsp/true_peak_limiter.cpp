#include "codigo31/dsp/true_peak_limiter.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace codigo31::dsp {
namespace {
constexpr float kFloorDb = -120.0F;
float db_to_linear(const float db) noexcept { return std::pow(10.0F, db / 20.0F); }
float linear_to_db(const float value) noexcept {
    return value > 1.0e-12F ? 20.0F * std::log10(value) : kFloorDb;
}
float finite_or(const float value, const float fallback) noexcept {
    return std::isfinite(value) ? value : fallback;
}
}

bool TruePeakLimiter::prepare(const std::uint32_t sample_rate,
                              const std::uint32_t channels,
                              const std::size_t maximum_frames) {
    if (sample_rate == 0 || channels == 0 || channels > 8 || maximum_frames == 0) return false;

    const float lookahead = std::clamp(finite_or(parameters_.lookahead_ms, 5.0F), 1.0F, 20.0F);
    const double requested = std::ceil(static_cast<double>(lookahead) * 0.001 * sample_rate);
    if (!std::isfinite(requested) || requested < 1.0 ||
        requested > static_cast<double>(std::numeric_limits<std::size_t>::max() - 1)) return false;

    const auto delay = static_cast<std::size_t>(requested);
    if (delay + 1 > std::numeric_limits<std::size_t>::max() / channels) return false;
    try {
        delay_ring_.assign((delay + 1) * channels, 0.0F);
    } catch (...) {
        delay_ring_.clear();
        sample_rate_ = channels_ = 0;
        maximum_frames_ = ring_frames_ = lookahead_frames_ = 0;
        return false;
    }

    sample_rate_ = sample_rate;
    channels_ = channels;
    maximum_frames_ = maximum_frames;
    lookahead_frames_ = delay;
    ring_frames_ = delay + 1;
    set_parameters(parameters_);
    reset();
    return true;
}

void TruePeakLimiter::set_parameters(const TruePeakLimiterParameters& p) noexcept {
    parameters_.ceiling_db = std::clamp(finite_or(p.ceiling_db, -1.0F), -12.0F, -0.1F);
    parameters_.lookahead_ms = std::clamp(finite_or(p.lookahead_ms, 5.0F), 1.0F, 20.0F);
    parameters_.release_ms = std::clamp(finite_or(p.release_ms, 80.0F), 10.0F, 1000.0F);
    if (sample_rate_ != 0) {
        const double samples = std::max(1.0, 0.001 * parameters_.release_ms * sample_rate_);
        release_coefficient_ = static_cast<float>(std::exp(-1.0 / samples));
    }
}

const TruePeakLimiterParameters& TruePeakLimiter::parameters() const noexcept { return parameters_; }
TruePeakLimiterMeter TruePeakLimiter::meter() const noexcept { return meter_; }

void TruePeakLimiter::reset() noexcept {
    std::fill(delay_ring_.begin(), delay_ring_.end(), 0.0F);
    write_frame_ = 0;
    gain_ = 1.0F;
    meter_ = {};
}

float TruePeakLimiter::ring_sample(const std::size_t frame, const std::size_t channel) const noexcept {
    return delay_ring_[frame * channels_ + channel];
}

float TruePeakLimiter::estimate_window_peak() const noexcept {
    if (ring_frames_ == 0 || channels_ == 0) return 0.0F;
    float peak = 0.0F;
    // write_frame_ points at the oldest frame. Traverse the complete
    // lookahead window in chronological order and estimate 4x peaks.
    for (std::size_t ch = 0; ch < channels_; ++ch) {
        for (std::size_t n = 0; n < ring_frames_; ++n) {
            const auto at = [&](const long offset) noexcept {
                long index = static_cast<long>(n) + offset;
                index = std::clamp(index, 0L, static_cast<long>(ring_frames_ - 1));
                const std::size_t oldest = (write_frame_ + 1) % ring_frames_;
                const std::size_t frame = (oldest + static_cast<std::size_t>(index)) % ring_frames_;
                const float value = ring_sample(frame, ch);
                return std::isfinite(value) ? value : 0.0F;
            };
            const float p0 = at(-1);
            const float p1 = at(0);
            const float p2 = at(1);
            const float p3 = at(2);
            peak = std::max(peak, std::abs(p1));
            // Catmull-Rom cubic evaluated at 1/4, 1/2 and 3/4.
            for (int phase = 1; phase < 4; ++phase) {
                const float t = static_cast<float>(phase) * 0.25F;
                const float t2 = t * t;
                const float t3 = t2 * t;
                const float y = 0.5F * ((2.0F * p1) + (-p0 + p2) * t +
                    (2.0F*p0 - 5.0F*p1 + 4.0F*p2 - p3) * t2 +
                    (-p0 + 3.0F*p1 - 3.0F*p2 + p3) * t3);
                if (std::isfinite(y)) peak = std::max(peak, std::abs(y));
            }
        }
    }
    return peak;
}

bool TruePeakLimiter::process(const AudioBuffer& input, AudioBuffer& output) noexcept {
    if (sample_rate_ == 0 || !input.is_valid() || input.sample_rate != sample_rate_ ||
        input.channels != channels_ || input.frame_count() > maximum_frames_ ||
        !output.is_valid() || output.sample_rate != sample_rate_ ||
        output.channels != channels_ || output.frame_count() != input.frame_count()) return false;

    const float ceiling = db_to_linear(parameters_.ceiling_db);
    float block_input_peak = 0.0F;
    float block_output_peak = 0.0F;

    for (std::size_t frame = 0; frame < input.frame_count(); ++frame) {
        for (std::size_t ch = 0; ch < channels_; ++ch) {
            const float x = input.samples[frame * channels_ + ch];
            const float safe = std::isfinite(x) ? x : 0.0F;
            delay_ring_[write_frame_ * channels_ + ch] = safe;
            block_input_peak = std::max(block_input_peak, std::abs(safe));
        }

        const float detected_peak = estimate_window_peak();
        const float target_gain = detected_peak > ceiling && detected_peak > 0.0F
            ? ceiling / detected_peak : 1.0F;
        if (target_gain < gain_) gain_ = target_gain;
        else gain_ = release_coefficient_ * gain_ + (1.0F - release_coefficient_) * target_gain;

        const std::size_t oldest = (write_frame_ + 1) % ring_frames_;
        for (std::size_t ch = 0; ch < channels_; ++ch) {
            const float delayed = ring_sample(oldest, ch);
            const float y = delayed * gain_;
            output.samples[frame * channels_ + ch] = std::isfinite(y) ? y : 0.0F;
            block_output_peak = std::max(block_output_peak, std::abs(output.samples[frame * channels_ + ch]));
        }
        write_frame_ = (write_frame_ + 1) % ring_frames_;
    }

    meter_.input_peak_dbfs = linear_to_db(block_input_peak);
    meter_.output_peak_dbfs = linear_to_db(block_output_peak);
    meter_.gain_reduction_db = linear_to_db(std::max(gain_, 1.0e-12F)) * -1.0F;
    return true;
}

} // namespace codigo31::dsp
