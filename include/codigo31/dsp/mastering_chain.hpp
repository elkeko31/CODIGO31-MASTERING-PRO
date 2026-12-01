#pragma once

#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/biquad_filter.hpp"
#include "codigo31/dsp/harmonic_color.hpp"
#include "codigo31/dsp/stereo_engine.hpp"
#include "codigo31/dsp/three_band_dynamics.hpp"
#include "codigo31/dsp/true_peak_limiter.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace codigo31::dsp {

struct MasteringChainParameters {
    std::array<FilterParameters, 4> eq{{
        {FilterType::LowShelf, 90.0F, 0.707F, 0.0F},
        {FilterType::Peak, 250.0F, 1.0F, 0.0F},
        {FilterType::Peak, 3500.0F, 1.0F, 0.0F},
        {FilterType::HighShelf, 10000.0F, 0.707F, 0.0F}
    }};
    bool enable_eq = true;
    bool enable_multiband = true;
    bool enable_color = false;
    bool enable_stereo = false;
    bool enable_limiter = true;
    ThreeBandDynamicsParameters dynamics{};
    HarmonicColorParameters color{};
    StereoEngineParameters stereo{};
    TruePeakLimiterParameters limiter{};
};

// Fixed-order, CPU-first processing chain. prepare() allocates all working
// buffers; process() performs no dynamic allocation and accepts blocks up to
// the prepared maximum. Current order: four-band parametric EQ, 3-band
// dynamics, optional harmonic color, optional stereo width/bass mono, then
// linked-channel lookahead limiter. Stereo processing requires two channels.
class MasteringChain {
public:
    MasteringChain() noexcept = default;

    [[nodiscard]] bool prepare(std::uint32_t sample_rate,
                               std::uint32_t channels,
                               std::size_t maximum_frames);
    void set_parameters(const MasteringChainParameters& parameters) noexcept;
    [[nodiscard]] const MasteringChainParameters& parameters() const noexcept;
    void reset() noexcept;
    [[nodiscard]] bool process(const AudioBuffer& input, AudioBuffer& output) noexcept;

    [[nodiscard]] const ThreeBandDynamics& dynamics() const noexcept;
    [[nodiscard]] TruePeakLimiterMeter limiter_meter() const noexcept;

private:
    std::uint32_t sample_rate_ = 0;
    std::uint32_t channels_ = 0;
    std::size_t maximum_frames_ = 0;
    MasteringChainParameters parameters_{};
    std::array<BiquadFilter, 4> eq_{BiquadFilter{}, BiquadFilter{}, BiquadFilter{}, BiquadFilter{}};
    ThreeBandDynamics dynamics_{};
    HarmonicColor color_{};
    StereoEngine stereo_{};
    TruePeakLimiter limiter_{};
    AudioBuffer eq_buffer_{};
    AudioBuffer dynamics_buffer_{};
    AudioBuffer color_buffer_{};
    AudioBuffer stereo_buffer_{};
};

} // namespace codigo31::dsp
