#pragma once

#include "codigo31/audio_buffer.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace codigo31::dsp {

struct HarmonicColorParameters {
    // 0 = transparent; 18 dB = maximum soft-saturation blend.
    float drive_db = 0.0F;
    float mix = 1.0F;
    float output_db = 0.0F;
};

// Lightweight memoryless soft-saturation stage. This is an original DSP
// color effect, not a circuit-modelled tape or tube emulation.
class HarmonicColor {
public:
    HarmonicColor() noexcept = default;

    [[nodiscard]] bool prepare(std::uint32_t sample_rate,
                               std::uint32_t channels,
                               std::size_t maximum_frames) noexcept;
    void set_parameters(const HarmonicColorParameters& parameters) noexcept;
    [[nodiscard]] const HarmonicColorParameters& parameters() const noexcept;
    void reset() noexcept;
    [[nodiscard]] bool process(const AudioBuffer& input, AudioBuffer& output) const noexcept;

private:
    std::uint32_t sample_rate_ = 0;
    std::uint32_t channels_ = 0;
    std::size_t maximum_frames_ = 0;
    HarmonicColorParameters parameters_{};
    float saturation_amount_ = 0.0F;
    float output_gain_ = 1.0F;
};

} // namespace codigo31::dsp
