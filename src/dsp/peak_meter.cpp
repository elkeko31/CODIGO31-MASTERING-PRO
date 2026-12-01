#include "codigo31/dsp/peak_meter.hpp"

#include <algorithm>
#include <cmath>

namespace codigo31::dsp {

PeakMeterReading PeakMeter::analyze(const AudioBuffer& buffer) const noexcept {
    PeakMeterReading reading{};

    if (!buffer.is_valid()) {
        return reading;
    }

    for (const float sample : buffer.samples) {
        if (!std::isfinite(sample)) {
            continue;
        }
        reading.peak_linear = std::max(reading.peak_linear, std::abs(sample));
    }

    if (reading.peak_linear > 0.0F) {
        reading.peak_dbfs = 20.0F * std::log10(reading.peak_linear);
    }

    return reading;
}

} // namespace codigo31::dsp
