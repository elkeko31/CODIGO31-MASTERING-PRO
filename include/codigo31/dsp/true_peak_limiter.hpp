#pragma once

#include "codigo31/audio_buffer.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace codigo31::dsp {

struct TruePeakLimiterParameters {
    float ceiling_db = -1.0F;
    float lookahead_ms = 5.0F;
    float release_ms = 80.0F;
};

struct TruePeakLimiterMeter {
    float input_peak_dbfs = -120.0F;
    float output_peak_dbfs = -120.0F;
    float gain_reduction_db = 0.0F;
};

// CPU-first linked-channel lookahead limiter. Peak detection uses 4x
// Catmull-Rom interpolation as an estimate; it is not a certified
// ITU-R BS.1770 true-peak meter. Call prepare() before process().
class TruePeakLimiter {
public:
    TruePeakLimiter() = default;

    [[nodiscard]] bool prepare(std::uint32_t sample_rate,
                               std::uint32_t channels,
                               std::size_t maximum_frames);
    void set_parameters(const TruePeakLimiterParameters& parameters) noexcept;
    [[nodiscard]] const TruePeakLimiterParameters& parameters() const noexcept;
    [[nodiscard]] TruePeakLimiterMeter meter() const noexcept;
    void reset() noexcept;

    [[nodiscard]] bool process(const AudioBuffer& input, AudioBuffer& output) noexcept;

private:
    [[nodiscard]] float ring_sample(std::size_t frame, std::size_t channel) const noexcept;

    std::uint32_t sample_rate_ = 0;
    std::uint32_t channels_ = 0;
    std::size_t maximum_frames_ = 0;
    std::size_t lookahead_frames_ = 0;
    std::size_t ring_frames_ = 0;
    std::size_t write_frame_ = 0;
    std::uint64_t frame_counter_ = 0;
    std::size_t peak_head_ = 0;
    std::size_t peak_count_ = 0;
    float release_coefficient_ = 0.0F;
    float gain_ = 1.0F;
    TruePeakLimiterParameters parameters_{};
    TruePeakLimiterMeter meter_{};
    std::vector<float> delay_ring_{};
    std::vector<std::uint64_t> peak_indices_{};
    std::vector<float> peak_values_{};
};

} // namespace codigo31::dsp
