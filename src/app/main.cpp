#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/audio_analyzer.hpp"
#include "codigo31/dsp/gain_stage.hpp"
#include "codigo31/dsp/peak_meter.hpp"

#include <iomanip>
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
    const codigo31::dsp::AudioAnalyzer analyzer;
    const auto analysis = analyzer.analyze(demo);

    std::cout << std::fixed << std::setprecision(2)
              << "CODIGO31 MASTERING PRO - DSP core 0.2.0\n"
              << "Sample rate: " << demo.sample_rate << " Hz\n"
              << "Channels: " << demo.channels << "\n"
              << "Sample peak before: " << before.peak_dbfs << " dBFS\n"
              << "Sample peak after -1 dB gain: " << after.peak_dbfs << " dBFS\n"
              << "RMS: " << analysis.rms_dbfs << " dBFS\n"
              << "Estimated true peak: " << analysis.estimated_true_peak_dbfs << " dBFS\n"
              << "Integrated loudness: ";
    if (analysis.loudness_valid) {
        std::cout << analysis.integrated_lufs << " LUFS\n";
    } else {
        std::cout << "not available (requires at least 0.5 s mono/stereo audio)\n";
    }
    std::cout << "Samples at or above -0.01 dBFS: " << analysis.clipped_samples << "\n"
              << "Foundation analysis complete.\n";
    return 0;
}
