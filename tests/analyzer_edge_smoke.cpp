#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/audio_analyzer.hpp"

#include <cmath>
#include <limits>

int main() {
    const codigo31::dsp::AudioAnalyzer analyzer;

    // Empty and malformed buffers must be rejected without producing metrics.
    codigo31::AudioBuffer empty;
    if (analyzer.analyze(empty).valid) return 1;

    codigo31::AudioBuffer malformed;
    malformed.sample_rate = 48000;
    malformed.channels = 2;
    malformed.samples = {0.1F, 0.2F, 0.3F};
    if (analyzer.analyze(malformed).valid) return 2;

    // Digital silence is valid audio, but its measurements must remain finite.
    codigo31::AudioBuffer silence;
    silence.sample_rate = 48000;
    silence.channels = 2;
    silence.samples.assign(48000 * 2, 0.0F);
    const auto silent = analyzer.analyze(silence);
    if (!silent.valid || !silent.loudness_valid) return 3;
    if (silent.sample_peak_dbfs != -120.0F ||
        silent.rms_dbfs != -120.0F ||
        silent.integrated_lufs != -120.0F) return 4;
    if (!std::isfinite(silent.estimated_true_peak_dbfs)) return 5;

    // Three-channel input is analyzable for peak/RMS, but not for mono/stereo LUFS.
    codigo31::AudioBuffer multichannel;
    multichannel.sample_rate = 48000;
    multichannel.channels = 3;
    multichannel.samples.assign(48000 * 3, 0.25F);
    const auto multi = analyzer.analyze(multichannel);
    if (!multi.valid || multi.loudness_valid) return 6;
    if (std::abs(multi.sample_peak_dbfs - (-12.0412F)) > 0.02F) return 7;
    if (!std::isfinite(multi.rms_dbfs)) return 8;

    // Non-finite samples are treated as silence rather than poisoning the result.
    codigo31::AudioBuffer damaged;
    damaged.sample_rate = 48000;
    damaged.channels = 1;
    damaged.samples.assign(48000, 0.0F);
    damaged.samples[100] = std::numeric_limits<float>::quiet_NaN();
    damaged.samples[200] = std::numeric_limits<float>::infinity();
    damaged.samples[300] = -std::numeric_limits<float>::infinity();
    const auto sanitized = analyzer.analyze(damaged);
    if (!sanitized.valid || !sanitized.loudness_valid) return 9;
    if (!std::isfinite(sanitized.sample_peak_dbfs) ||
        !std::isfinite(sanitized.rms_dbfs) ||
        !std::isfinite(sanitized.estimated_true_peak_dbfs) ||
        !std::isfinite(sanitized.integrated_lufs)) return 10;
    if (sanitized.sample_peak_linear != 0.0F || sanitized.clipped_samples != 0) return 11;

    // The documented near-full-scale threshold is inclusive at 0.999.
    codigo31::AudioBuffer near_full_scale;
    near_full_scale.sample_rate = 48000;
    near_full_scale.channels = 1;
    near_full_scale.samples.assign(48000, 0.0F);
    near_full_scale.samples[0] = 0.999F;
    near_full_scale.samples[1] = 1.0F;
    near_full_scale.samples[2] = -1.1F;
    const auto peaks = analyzer.analyze(near_full_scale);
    if (!peaks.valid || peaks.clipped_samples != 3) return 12;

    return 0;
}
