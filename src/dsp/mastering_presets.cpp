#include "codigo31/dsp/mastering_presets.hpp"

#include <array>

namespace codigo31::dsp {
namespace {

using P = MasteringChainParameters;

constexpr std::array<MasteringPresetDescriptor, 7> kPresets{{
    {MasteringPreset::Neutral, "Neutral", "Balance transparente para comenzar desde una mezcla ya trabajada."},
    {MasteringPreset::RegionalBanda, "Regional Banda", "Controla graves densos y aporta presencia sin endurecer metales y voz."},
    {MasteringPreset::Norteno, "Norteño", "Da cuerpo al bajo y claridad a acordeón, voz y ataques instrumentales."},
    {MasteringPreset::Sierreno, "Sierreño", "Conserva calidez y resalta guitarras y requintos con agudos moderados."},
    {MasteringPreset::Cumbia, "Cumbia", "Refuerza el pulso grave y mantiene definición en percusión y melodía."},
    {MasteringPreset::Balada, "Balada", "Compresión suave, medios vocales presentes y brillo controlado."},
    {MasteringPreset::RegionalModerno, "Regional Mexicano moderno", "Perfil equilibrado con pegada, definición y color discreto."}
}};

void set_eq(P& p, float low_hz, float low_db, float body_hz, float body_db,
            float presence_hz, float presence_db, float air_db) noexcept {
    p.eq = {{
        {FilterType::LowShelf, low_hz, 0.707F, low_db},
        {FilterType::Peak, body_hz, 1.0F, body_db},
        {FilterType::Peak, presence_hz, 0.9F, presence_db},
        {FilterType::HighShelf, 10500.0F, 0.707F, air_db}
    }};
}

void set_dynamics(P& p, float low_threshold, float mid_threshold,
                  float high_threshold, float ratio, float attack,
                  float release) noexcept {
    p.dynamics.crossover = {180.0F, 2800.0F};
    p.dynamics.low = {low_threshold, ratio, attack, release, 6.0F, 0.0F};
    p.dynamics.mid = {mid_threshold, ratio, attack * 0.8F, release, 6.0F, 0.0F};
    p.dynamics.high = {high_threshold, ratio * 0.85F, attack * 0.55F, release * 0.8F, 6.0F, 0.0F};
    // These are per-band output trims, not wet/dry controls. Keep unity gain
    // here so the crossover does not silently attenuate the entire master.
    p.dynamics.low_mix = 1.0F;
    p.dynamics.mid_mix = 1.0F;
    p.dynamics.high_mix = 1.0F;
}

} // namespace

MasteringChainParameters make_mastering_preset(const MasteringPreset preset) noexcept {
    P p{};
    p.enable_eq = true;
    p.enable_multiband = true;
    p.enable_color = false;
    p.enable_stereo = false; // Stereo width must be deliberately enabled by the host.
    p.enable_limiter = true;
    p.limiter = {-1.0F, 5.0F, 90.0F};
    p.stereo = {1.08F, true, 120.0F};

    switch (preset) {
    case MasteringPreset::RegionalBanda:
        set_eq(p, 95.0F, -0.8F, 260.0F, -0.5F, 3600.0F, 0.7F, 0.35F);
        set_dynamics(p, -16.0F, -19.0F, -22.0F, 2.0F, 18.0F, 115.0F);
        p.color = {2.0F, 0.12F, 0.0F};
        p.enable_color = true;
        p.stereo.width = 1.05F;
        break;
    case MasteringPreset::Norteno:
        set_eq(p, 85.0F, 0.45F, 320.0F, -0.35F, 2800.0F, 0.55F, 0.25F);
        set_dynamics(p, -18.0F, -20.0F, -23.0F, 1.9F, 20.0F, 125.0F);
        p.color = {2.5F, 0.14F, 0.0F};
        p.enable_color = true;
        p.stereo.width = 1.04F;
        break;
    case MasteringPreset::Sierreno:
        set_eq(p, 105.0F, 0.2F, 420.0F, 0.25F, 3200.0F, 0.45F, 0.15F);
        set_dynamics(p, -19.0F, -21.0F, -24.0F, 1.7F, 24.0F, 145.0F);
        p.color = {1.5F, 0.10F, 0.0F};
        p.enable_color = true;
        p.stereo.width = 1.10F;
        break;
    case MasteringPreset::Cumbia:
        set_eq(p, 75.0F, 0.65F, 240.0F, -0.2F, 4200.0F, 0.45F, 0.3F);
        set_dynamics(p, -17.0F, -20.0F, -23.0F, 2.1F, 14.0F, 105.0F);
        p.color = {2.8F, 0.15F, 0.0F};
        p.enable_color = true;
        p.stereo.width = 1.08F;
        break;
    case MasteringPreset::Balada:
        set_eq(p, 90.0F, -0.25F, 300.0F, 0.15F, 3000.0F, 0.4F, 0.45F);
        set_dynamics(p, -20.0F, -22.0F, -25.0F, 1.65F, 28.0F, 180.0F);
        p.color = {1.2F, 0.08F, 0.0F};
        p.enable_color = true;
        p.stereo.width = 1.10F;
        break;
    case MasteringPreset::RegionalModerno:
        set_eq(p, 90.0F, 0.15F, 280.0F, -0.25F, 3400.0F, 0.55F, 0.35F);
        set_dynamics(p, -18.0F, -20.0F, -23.0F, 2.0F, 16.0F, 120.0F);
        p.color = {2.2F, 0.12F, 0.0F};
        p.enable_color = true;
        p.stereo.width = 1.07F;
        break;
    case MasteringPreset::Neutral:
    default:
        p.enable_eq = false;
        p.enable_multiband = false;
        p.enable_color = false;
        p.enable_stereo = false;
        p.limiter = {-1.0F, 5.0F, 80.0F};
        break;
    }
    return p;
}

const MasteringPresetDescriptor* mastering_preset_descriptors(std::uint32_t& count) noexcept {
    count = static_cast<std::uint32_t>(kPresets.size());
    return kPresets.data();
}

const char* mastering_preset_name(const MasteringPreset preset) noexcept {
    for (const auto& item : kPresets)
        if (item.id == preset) return item.name;
    return "Neutral";
}

} // namespace codigo31::dsp
