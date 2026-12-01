#pragma once

#include "codigo31/audio_buffer.hpp"

#include <cstddef>
#include <cstdint>

namespace codigo31::dsp {

struct StereoEngineParameters {
    // 0 = mono, 1 = unchanged stereo, 2 = twice the side signal.
    float width = 1.0F;
    bool bass_mono_enabled = true;
    float bass_mono_hz = 120.0F;
};

// Mid/side width stage for interleaved stereo buffers. Mono input is rejected;
// mono compatibility is preserved by leaving the mid channel unchanged.
class StereoEngine {
public:
    StereoEngine() noexcept = default;

    [[nodiscard]] bool prepare(std::uint32_t sample_rate,
                               std::uint32_t channels,
                               std::size_t maximum_frames) noexcept;
    void set_parameters(const StereoEngineParameters& parameters) noexcept;
    [[nodiscard]] const StereoEngineParameters& parameters() const noexcept;
    void reset() noexcept;
    [[nodiscard]] bool process(const AudioBuffer& input, AudioBuffer& output) noexcept;

private:
    std::uint32_t sample_rate_ = 0;
    std::size_t maximum_frames_ = 0;
    StereoEngineParameters parameters_{};
    float bass_filter_coefficient_ = 0.0F;
    float low_side_state_ = 0.0F;
};

} // namespace codigo31::dsp
