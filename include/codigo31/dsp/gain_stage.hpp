#pragma once

#include "codigo31/audio_buffer.hpp"

namespace codigo31::dsp {

class GainStage {
public:
    explicit GainStage(float gain_db = 0.0F) noexcept;

    void set_gain_db(float gain_db) noexcept;
    [[nodiscard]] float gain_db() const noexcept;
    [[nodiscard]] float linear_gain() const noexcept;

    // Processes every interleaved sample in place.
    void process(AudioBuffer& buffer) const noexcept;

private:
    float gain_db_ = 0.0F;
    float linear_gain_ = 1.0F;
};

} // namespace codigo31::dsp
