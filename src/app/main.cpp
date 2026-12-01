#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/gain_stage.hpp"
#include "codigo31/dsp/peak_meter.hpp"

#include <iostream>

int main() {
    codigo31::AudioBuffer demo;
    demo.sample_rate = 48000;
    demo.channels = 2;
    demo.samples = {0.25F, -0.25F, 0.5F, -0.5F, 0.75F, -0.75F};

    const codigo31::dsp::PeakMeter meter;
    const auto before = meter.analyze(demo);

    const codigo31::dsp::GainStage gain(-1.0F);
    gain.process(demo);

    const auto after = meter.analyze(demo);

    std::cout << "CODIGO31 MASTERING PRO - DSP core 0.1.0\n"
              << "Sample rate: " << demo.sample_rate << " Hz\n"
              << "Channels: " << demo.channels << "\n"
              << "Peak before: " << before.peak_dbfs << " dBFS\n"
              << "Peak after -1 dB gain: " << after.peak_dbfs << " dBFS\n"
              << "Foundation build check complete.\n";

    return 0;
}
