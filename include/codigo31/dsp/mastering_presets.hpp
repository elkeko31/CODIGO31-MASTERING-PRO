#pragma once

#include "codigo31/dsp/mastering_chain.hpp"

#include <cstdint>

namespace codigo31::dsp {

enum class MasteringPreset : std::uint8_t {
    Neutral = 0,
    RegionalBanda,
    Norteno,
    Sierreno,
    Cumbia,
    Balada,
    RegionalModerno
};

struct MasteringPresetDescriptor {
    MasteringPreset id;
    const char* name;
    const char* description;
};

// Returns a complete, conservative starting profile for the DSP chain.
// Presets do not analyze audio or guarantee loudness/translation targets.
// Stereo parameters are prepared but the stereo stage remains bypassed so
// the same preset is safe to load on mono and stereo material.
[[nodiscard]] MasteringChainParameters make_mastering_preset(MasteringPreset preset) noexcept;
[[nodiscard]] const MasteringPresetDescriptor* mastering_preset_descriptors(
    std::uint32_t& count) noexcept;
[[nodiscard]] const char* mastering_preset_name(MasteringPreset preset) noexcept;

} // namespace codigo31::dsp
