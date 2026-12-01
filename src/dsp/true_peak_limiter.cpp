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

    // Reserve the full supported lookahead range once. Parameter changes can
    // then adjust the active delay without allocating on the audio thread.
    const double maximum_delay = std::ceil(0.020 * sample_rate);
    if (!std::isfinite(maximum_delay) || maximum_delay < 1.0 ||
        maximum_delay > static_cast<double>(std::numeric_limits<std::size_t>::max() - 4)) return false;

    const auto capacity = static_cast<std::size_t>(maximum_delay);
    if (capacity + 1 > std::numeric_limits<std::size_t>::max() / channels) return false;
    try {
        delay_ring_.assign((capacity + 1) * channels, 0.0F);
        peak_indices_.assign(capacity + 4, 0);
        peak_values_.assign(capacity + 4, 0.0F);
    } catch (...) {
        delay_ring_.clear();
        peak_indices_.clear();
        peak_values_.clear();
        sample_rate_ = channels_ = 0;
        maximum_frames_ = ring_frames_ = lookahead_frames_ = 0;
        return false;
    }

    sample_rate_ = sample_rate;
    channels_ = channels;
    maximum_frames_ = maximum_frames;
    lookahead_frames_ = 0;
    ring_frames_ = 0;
    set_parameters(parameters_);
    reset();
    return true;
}

void TruePeakLimiter::set_parameters(const TruePeakLimiterParameters& p) noexcept {
    parameters_.ceiling_db = std::clamp(finite_or(p.ceiling_db, -1.0F), -12.0F, -0.1F);
    parameters_.lookahead_ms = std::clamp(finite_or(p.lookahead_ms, 5.0F), 1.0F, 20.0F);
    parameters_.release_ms = std::clamp(finite_or(p.release_ms, 80.0F), 10.0F, 1000.0F);
    if (sample_rate_ != 0) {
        const double requested = std::ceil(0.001 * parameters_.lookahead_ms * sample_rate_);
        const auto new_delay = static_cast<std::size_t>(std::max(1.0, requested));
        if (new_delay != lookahead_frames_ && new_delay + 1 <= delay_ring_.size() / channels_) {
            lookahead_frames_ = new_delay;
            ring_frames_ = new_delay + 1;
            reset();
        }
        const double samples = std::max(1.0, 0.001 * parameters_.release_ms * sample_rate_);
        release_coefficient_ = static_cast<float>(std::exp(-1.0 / samples));
    }
}

const TruePeakLimiterParameters& TruePeakLimiter::parameters() const noexcept { return parameters_; }
TruePeakLimiterMeter TruePeakLimiter::meter() const noexcept { return meter_; }

void TruePeakLimiter::reset() noexcept {
    std::fill(delay_ring_.begin(), delay_ring_.end(), 0.0F);
    std::fill(peak_indices_.begin(), peak_indices_.end(), 0);
    std::fill(peak_values_.begin(), peak_values_.end(), 0.0F);
    write_frame_ = 0;
    frame_counter_ = 0;
    peak_head_ = peak_count_ = 0;
    gain_ = 1.0F;
    meter_ = {};
}

float TruePeakLimiter::ring_sample(const std::size_t frame, const std::size_t channel) const noexcept {
    return delay_ring_[frame * channels_ + channel];
}

bool TruePeakLimiter::process(const AudioBuffer& input, AudioBuffer& output) noexcept {
    if (sample_rate_ == 0 || !input.is_valid() || input.sample_rate != sample_rate_ ||
        input.channels != channels_ || input.frame_count() > maximum_frames_ ||
        !output.is_valid() || output.sample_rate != sample_rate_ ||
        output.channels != channels_ || output.frame_count() != input.frame_count() ||
        peak_indices_.empty() || peak_values_.size() != peak_indices_.size()) return false;

    const float ceiling = db_to_linear(parameters_.ceiling_db);
    float block_input_peak = 0.0F;
    float block_output_peak = 0.0F;
    float minimum_gain = gain_;
    const std::size_t queue_capacity = peak_indices_.size();

    for (std::size_t frame = 0; frame < input.frame_count(); ++frame, ++frame_counter_) {
        float current_peak = 0.0F;
        for (std::size_t ch = 0; ch < channels_; ++ch) {
            const float x = input.samples[frame * channels_ + ch];
            const float safe = std::isfinite(x) ? x : 0.0F;
            delay_ring_[write_frame_ * channels_ + ch] = safe;
            current_peak = std::max(current_peak, std::abs(safe));
            block_input_peak = std::max(block_input_peak, std::abs(safe));
        }

        // Once two future samples exist, estimate the 4x cubic peak for the
        // interval ending one frame after the metric's indexed sample.
        if (frame_counter_ >= 2) {
            const std::uint64_t metric_index = frame_counter_ - 2;
            float metric_peak = 0.0F;
            for (std::size_t ch = 0; ch < channels_; ++ch) {
                const auto sample_at = [&](const std::int64_t absolute) noexcept {
                    if (absolute < 0) return 0.0F;
                    const auto index = static_cast<std::uint64_t>(absolute);
                    const float value = ring_sample(static_cast<std::size_t>(index % ring_frames_), ch);
                    return std::isfinite(value) ? value : 0.0F;
                };
                const auto j = static_cast<std::int64_t>(metric_index);
                const float p0 = sample_at(j - 1);
                const float p1 = sample_at(j);
                const float p2 = sample_at(j + 1);
                const float p3 = sample_at(j + 2);
                metric_peak = std::max(metric_peak, std::max(std::abs(p1), std::abs(p2)));
                for (int phase = 1; phase < 4; ++phase) {
                    const float t = static_cast<float>(phase) * 0.25F;
                    const float t2 = t * t;
                    const float t3 = t2 * t;
                    const float y = 0.5F * ((2.0F * p1) + (-p0 + p2) * t +
                        (2.0F * p0 - 5.0F * p1 + 4.0F * p2 - p3) * t2 +
                        (-p0 + 3.0F * p1 - 3.0F * p2 + p3) * t3);
                    if (std::isfinite(y)) metric_peak = std::max(metric_peak, std::abs(y));
                }
            }

            while (peak_count_ > 0) {
                const std::size_t back = (peak_head_ + peak_count_ - 1) % queue_capacity;
                if (peak_values_[back] > metric_peak) break;
                --peak_count_;
            }
            const std::size_t tail = (peak_head_ + peak_count_) % queue_capacity;
            peak_indices_[tail] = metric_index;
            peak_values_[tail] = metric_peak;
            ++peak_count_;
        }

        const std::uint64_t delayed_index = frame_counter_ > lookahead_frames_
            ? frame_counter_ - lookahead_frames_ : 0;
        while (peak_count_ > 0 && peak_indices_[peak_head_] < delayed_index) {
            peak_head_ = (peak_head_ + 1) % queue_capacity;
            --peak_count_;
        }

        float detected_peak = current_peak;
        if (frame_counter_ > 0) {
            const std::size_t previous = (write_frame_ + ring_frames_ - 1) % ring_frames_;
            for (std::size_t ch = 0; ch < channels_; ++ch) {
                const float previous_sample = ring_sample(previous, ch);
                if (std::isfinite(previous_sample))
                    detected_peak = std::max(detected_peak, std::abs(previous_sample));
            }
        }
        if (peak_count_ > 0) detected_peak = std::max(detected_peak, peak_values_[peak_head_]);

        const float target_gain = detected_peak > ceiling && detected_peak > 0.0F
            ? ceiling / detected_peak : 1.0F;
        if (target_gain < gain_) gain_ = target_gain;
        else gain_ = release_coefficient_ * gain_ + (1.0F - release_coefficient_) * target_gain;
        minimum_gain = std::min(minimum_gain, gain_);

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
    meter_.gain_reduction_db = -linear_to_db(std::max(minimum_gain, 1.0e-12F));
    return true;
}

} // namespace codigo31::dsp
