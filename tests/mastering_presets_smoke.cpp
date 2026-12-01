#include "codigo31/dsp/mastering_presets.hpp"
#include "codigo31/audio_buffer.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

int main() {
    using namespace codigo31::dsp;

    std::uint32_t count = 0;
    const auto* descriptors = mastering_preset_descriptors(count);
    if (descriptors == nullptr || count != 7U) return 1;

    for (std::uint32_t i = 0; i < count; ++i) {
        const auto p = make_mastering_preset(descriptors[i].id);
        if (descriptors[i].name == nullptr || descriptors[i].description == nullptr) return 2;
        if (p.limiter.ceiling_db > -0.1F || p.limiter.ceiling_db < -12.0F) return 3;
        if (p.limiter.lookahead_ms < 1.0F || p.limiter.lookahead_ms > 20.0F) return 4;
        if (p.stereo.width < 0.0F || p.stereo.width > 2.0F) return 5;
        if (p.color.drive_db < 0.0F || p.color.drive_db > 18.0F) return 6;
        if (p.color.mix < 0.0F || p.color.mix > 1.0F) return 7;
        if (std::abs(p.dynamics.low_mix - 1.0F) > 1.0e-6F ||
            std::abs(p.dynamics.mid_mix - 1.0F) > 1.0e-6F ||
            std::abs(p.dynamics.high_mix - 1.0F) > 1.0e-6F) return 14;
        if (p.enable_stereo) return 8; // Safe by default for mono or stereo sessions.
    }

    const auto neutral = make_mastering_preset(MasteringPreset::Neutral);
    if (neutral.enable_eq || neutral.enable_multiband || neutral.enable_color) return 9;
    const auto banda = make_mastering_preset(MasteringPreset::RegionalBanda);
    if (!banda.enable_eq || !banda.enable_multiband || !banda.enable_color) return 10;
    if (std::abs(banda.eq[2].gain_db - 0.7F) > 1.0e-6F) return 11;
    if (std::string(mastering_preset_name(MasteringPreset::Cumbia)) != "Cumbia") return 12;
    if (std::string(mastering_preset_name(static_cast<MasteringPreset>(255))) != "Neutral") return 13;

    std::cout << "Mastering presets smoke test passed\n";
    return 0;
}
