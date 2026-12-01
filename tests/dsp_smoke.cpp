#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/gain_stage.hpp"
#include "codigo31/dsp/peak_meter.hpp"

#include <cmath>
#include <limits>

int main() {
    codigo31::AudioBuffer buffer;
    buffer.sample_rate = 48000;
    buffer.channels = 2;
    buffer.samples = {1.0F, -0.5F, 0.25F, -0.25F};

    const codigo31::dsp::PeakMeter meter;
    const auto initial = meter.analyze(buffer);
    if (std::abs(initial.peak_linear - 1.0F) > 1.0e-6F) {
        return 1;
    }

    const codigo31::dsp::GainStage gain(-6.0F);
    gain.process(buffer);

    const auto processed = meter.analyze(buffer);
    if (std::abs(processed.peak_dbfs - (-6.0F)) > 0.02F) {
        return 2;
    }

    codigo31::AudioBuffer invalid;
    invalid.sample_rate = 48000;
    invalid.channels = 1;
    invalid.samples = {std::numeric_limits<float>::quiet_NaN(), 0.5F};
    const codigo31::dsp::GainStage safe_gain(std::numeric_limits<float>::quiet_NaN());
    safe_gain.process(invalid);
    if (!std::isfinite(invalid.samples[0]) || invalid.samples[0] != 0.0F) return 3;
    if (!std::isfinite(safe_gain.gain_db()) || safe_gain.gain_db() != 0.0F) return 4;

    return 0;
}
