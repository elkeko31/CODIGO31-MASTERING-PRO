#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/audio_analyzer.hpp"

#include <cmath>

int main() {
    codigo31::AudioBuffer buffer;
    buffer.sample_rate = 48000;
    buffer.channels = 2;
    buffer.samples.resize(48000 * 2, 0.0F);

    // One second of a -6 dBFS, 1 kHz sine wave on both channels.
    constexpr double pi = 3.14159265358979323846;
    for (std::size_t frame = 0; frame < 48000; ++frame) {
        const float sample = static_cast<float>(
            0.5011872336 * std::sin(2.0 * pi * 1000.0 * frame / 48000.0));
        buffer.samples[frame * 2] = sample;
        buffer.samples[frame * 2 + 1] = sample;
    }

    const codigo31::dsp::AudioAnalyzer analyzer;
    const auto result = analyzer.analyze(buffer);

    if (!result.valid || !result.loudness_valid) return 1;
    if (std::abs(result.sample_peak_dbfs - (-6.0F)) > 0.15F) return 2;
    if (std::abs(result.rms_dbfs - (-9.01F)) > 0.2F) return 3;
    if (result.clipped_samples != 0) return 4;
    if (!std::isfinite(result.integrated_lufs)) return 5;
    if (result.integrated_lufs <= -120.0F || result.integrated_lufs > -3.0F) return 7;

    // K-weighted loudness should track a clean 6 dB gain change.
    codigo31::AudioBuffer quieter = buffer;
    for (float& sample : quieter.samples) sample *= 0.501187234F;
    const auto quiet_result = analyzer.analyze(quieter);
    if (!quiet_result.loudness_valid) return 8;
    if (std::abs((result.integrated_lufs - quiet_result.integrated_lufs) - 6.0F) > 0.15F) return 9;

    // Two identical active stereo channels carry 3.0103 dB more energy than one.
    codigo31::AudioBuffer mono;
    mono.sample_rate = 48000;
    mono.channels = 1;
    mono.samples.resize(48000);
    for (std::size_t frame = 0; frame < 48000; ++frame)
        mono.samples[frame] = buffer.samples[frame * 2];
    const auto mono_result = analyzer.analyze(mono);
    if (!mono_result.loudness_valid) return 10;
    if (std::abs((result.integrated_lufs - mono_result.integrated_lufs) - 3.0103F) > 0.15F) return 11;

    buffer.samples[100] = 1.0F;
    const auto clipped = analyzer.analyze(buffer);
    if (clipped.clipped_samples == 0) return 6;

    return 0;
}
