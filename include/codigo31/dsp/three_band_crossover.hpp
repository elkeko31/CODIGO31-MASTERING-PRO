#pragma once

#include "codigo31/audio_buffer.hpp"

#include <cstdint>

namespace codigo31::dsp {

struct ThreeBandCrossoverParameters {
    float low_crossover_hz = 250.0F;
    float high_crossover_hz = 2500.0F;
};

// Three-band Linkwitz-Riley 4th-order crossover.
// Output buffers must be preallocated to match the input; process() performs no allocation.
class ThreeBandCrossover {
public:
    explicit ThreeBandCrossover(std::uint32_t sample_rate = 48000,
                                std::uint32_t channels = 2) noexcept;

    void configure(const ThreeBandCrossoverParameters& parameters) noexcept;
    void reset() noexcept;

    [[nodiscard]] const ThreeBandCrossoverParameters& parameters() const noexcept;
    [[nodiscard]] bool process(const AudioBuffer& input,
                               AudioBuffer& low,
                               AudioBuffer& mid,
                               AudioBuffer& high) noexcept;

private:
    struct Biquad {
        double b0 = 1.0;
        double b1 = 0.0;
        double b2 = 0.0;
        double a1 = 0.0;
        double a2 = 0.0;
        double z1[8]{};
        double z2[8]{};

        void configure_lowpass(double sample_rate, double frequency) noexcept;
        void configure_highpass(double sample_rate, double frequency) noexcept;
        [[nodiscard]] double process(double input, std::uint32_t channel) noexcept;
        void reset() noexcept;
    };

    std::uint32_t sample_rate_ = 48000;
    std::uint32_t channels_ = 2;
    ThreeBandCrossoverParameters parameters_{};

    Biquad low_lp_a_{}, low_lp_b_{};
    Biquad low_hp_a_{}, low_hp_b_{};
    Biquad mid_lp_a_{}, mid_lp_b_{};
    Biquad high_hp_a_{}, high_hp_b_{};
};

} // namespace codigo31::dsp
