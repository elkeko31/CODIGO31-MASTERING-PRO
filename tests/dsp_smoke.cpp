#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/gain_stage.hpp"
#include "codigo31/dsp/peak_meter.hpp"

#include <cmath>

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

    return 0;
}
