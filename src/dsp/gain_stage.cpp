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
    gain_db_ = std::clamp(gain_db, min_db, max_db);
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
        sample *= linear_gain_;
    }
}

} // namespace codigo31::dsp
