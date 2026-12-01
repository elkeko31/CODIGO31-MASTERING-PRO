#pragma once

#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/compressor.hpp"
#include "codigo31/dsp/three_band_crossover.hpp"

#include <cstddef>
#include <cstdint>

namespace codigo31::dsp {

struct ThreeBandDynamicsParameters {
    ThreeBandCrossoverParameters crossover{};
    CompressorParameters low{};
    CompressorParameters mid{};
    CompressorParameters high{};
    float low_mix = 1.0F;
    float mid_mix = 1.0F;
    float high_mix = 1.0F;
};

// Three independent stereo-linked compressors after a 3-way LR4 split.
// Call prepare() before audio processing; process() does not resize or allocate.
class ThreeBandDynamics {
public:
    ThreeBandDynamics() noexcept = default;

    [[nodiscard]] bool prepare(std::uint32_t sample_rate,
                               std::uint32_t channels,
                               std::size_t maximum_frames);
    void set_parameters(const ThreeBandDynamicsParameters& parameters) noexcept;
    [[nodiscard]] const ThreeBandDynamicsParameters& parameters() const noexcept;
    [[nodiscard]] CompressorMeter low_meter() const noexcept;
    [[nodiscard]] CompressorMeter mid_meter() const noexcept;
    [[nodiscard]] CompressorMeter high_meter() const noexcept;
    void reset() noexcept;

    [[nodiscard]] bool process(const AudioBuffer& input, AudioBuffer& output) noexcept;

private:
    std::uint32_t sample_rate_ = 0;
    std::uint32_t channels_ = 0;
    std::size_t maximum_frames_ = 0;
    ThreeBandDynamicsParameters parameters_{};
    ThreeBandCrossover crossover_{};
    Compressor low_compressor_{};
    Compressor mid_compressor_{};
    Compressor high_compressor_{};
    AudioBuffer low_buffer_{};
    AudioBuffer mid_buffer_{};
    AudioBuffer high_buffer_{};
};

} // namespace codigo31::dsp
