#include "codigo31/dsp/gain_stage.hpp"

#include <algorithm>
#include <cmath>

namespace codigo31::dsp {

GainStage::GainStage(const float gain_db) noexcept {
    set_gain_db(gain_db);
}

void GainStage::set_gain_db(const float gain_db) noexcept {
    constexpr float min_db = -120.0F;
    constexpr float max_db = 24.0F;
    const float safe_gain_db = std::isfinite(gain_db) ? gain_db : 0.0F;
    gain_db_ = std::clamp(safe_gain_db, min_db, max_db);
    linear_gain_ = std::pow(10.0F, gain_db_ / 20.0F);
}

float GainStage::gain_db() const noexcept {
    return gain_db_;
}

float GainStage::linear_gain() const noexcept {
    return linear_gain_;
}

void GainStage::process(AudioBuffer& buffer) const noexcept {
    if (!buffer.is_valid()) {
        return;
    }

    for (float& sample : buffer.samples) {
        if (!std::isfinite(sample)) {
            sample = 0.0F;
            continue;
        }
        const float processed = sample * linear_gain_;
        sample = std::isfinite(processed) ? processed : 0.0F;
    }
}

} // namespace codigo31::dsp
