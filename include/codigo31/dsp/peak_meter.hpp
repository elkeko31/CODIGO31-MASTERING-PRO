#pragma once

#include "codigo31/audio_buffer.hpp"

namespace codigo31::dsp {

struct PeakMeterReading {
    float peak_linear = 0.0F;
    float peak_dbfs = -120.0F;
};

class PeakMeter {
public:
    [[nodiscard]] PeakMeterReading analyze(const AudioBuffer& buffer) const noexcept;
};

} // namespace codigo31::dsp
