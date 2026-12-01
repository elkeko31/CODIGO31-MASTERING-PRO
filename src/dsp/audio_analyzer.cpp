#include "codigo31/dsp/audio_analyzer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace codigo31::dsp {
namespace {

constexpr double kSilenceDb = -120.0;
constexpr double kLoudnessOffset = -0.691;
constexpr double kPi = 3.14159265358979323846;

float to_db(const double value) noexcept {
    if (!(value > 0.0) || !std::isfinite(value)) {
        return static_cast<float>(kSilenceDb);
    }
    return static_cast<float>(20.0 * std::log10(value));
}

struct Biquad {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;

    double process(const double x) noexcept {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

Biquad high_shelf(const double sample_rate) {
    constexpr double f0 = 1681.974450955533;
    constexpr double gain_db = 3.999843853973347;
    constexpr double q = 0.7071752369554196;
    const double a = std::pow(10.0, gain_db / 40.0);
    const double w0 = 2.0 * kPi * f0 / sample_rate;
    const double c = std::cos(w0);
    const double s = std::sin(w0);
    const double alpha = s / (2.0 * q);
    const double root_a = std::sqrt(a);
    const double beta = 2.0 * root_a * alpha;
    const double a0 = (a + 1.0) - (a - 1.0) * c + beta;

    Biquad f;
    f.b0 = a * ((a + 1.0) + (a - 1.0) * c + beta) / a0;
    f.b1 = -2.0 * a * ((a - 1.0) + (a + 1.0) * c) / a0;
    f.b2 = a * ((a + 1.0) + (a - 1.0) * c - beta) / a0;
    f.a1 = 2.0 * ((a - 1.0) - (a + 1.0) * c) / a0;
    f.a2 = ((a + 1.0) - (a - 1.0) * c - beta) / a0;
    return f;
}

Biquad high_pass(const double sample_rate) {
    constexpr double f0 = 38.13547087602444;
    constexpr double q = 0.500327037323877;
    const double w0 = 2.0 * kPi * f0 / sample_rate;
    const double c = std::cos(w0);
    const double s = std::sin(w0);
    const double alpha = s / (2.0 * q);
    const double a0 = 1.0 + alpha;

    Biquad f;
    f.b0 = ((1.0 + c) * 0.5) / a0;
    f.b1 = -(1.0 + c) / a0;
    f.b2 = ((1.0 + c) * 0.5) / a0;
    f.a1 = (-2.0 * c) / a0;
    f.a2 = (1.0 - alpha) / a0;
    return f;
}

double integrated_loudness(const AudioBuffer& buffer) {
    if (buffer.channels > 2 || buffer.frame_count() < buffer.sample_rate / 2) {
        return kSilenceDb;
    }

    const std::size_t channels = buffer.channels;
    const std::size_t block_frames =
        std::max<std::size_t>(1, static_cast<std::size_t>(buffer.sample_rate) * 2 / 5);
    const std::size_t step_frames =
        std::max<std::size_t>(1, static_cast<std::size_t>(buffer.sample_rate) / 10);

    std::vector<Biquad> shelves(channels);
    std::vector<Biquad> highpasses(channels);
    for (std::size_t ch = 0; ch < channels; ++ch) {
        shelves[ch] = high_shelf(buffer.sample_rate);
        highpasses[ch] = high_pass(buffer.sample_rate);
    }

    std::vector<double> weighted(buffer.samples.size(), 0.0);
    for (std::size_t frame = 0; frame < buffer.frame_count(); ++frame) {
        for (std::size_t ch = 0; ch < channels; ++ch) {
            const std::size_t index = frame * channels + ch;
            const double x = std::isfinite(buffer.samples[index]) ? buffer.samples[index] : 0.0;
            weighted[index] = highpasses[ch].process(shelves[ch].process(x));
        }
    }

    std::vector<double> block_loudness;
    for (std::size_t start = 0; start + block_frames <= buffer.frame_count();
         start += step_frames) {
        double energy = 0.0;
        for (std::size_t frame = start; frame < start + block_frames; ++frame) {
            for (std::size_t ch = 0; ch < channels; ++ch) {
                const double y = weighted[frame * channels + ch];
                energy += y * y;
            }
        }
        energy /= static_cast<double>(block_frames);
        const double lufs = energy > 0.0
            ? kLoudnessOffset + 10.0 * std::log10(energy)
            : kSilenceDb;
        if (lufs >= -70.0) {
            block_loudness.push_back(energy);
        }
    }

    if (block_loudness.empty()) {
        return kSilenceDb;
    }

    double preliminary_energy = 0.0;
    for (const double e : block_loudness) preliminary_energy += e;
    preliminary_energy /= static_cast<double>(block_loudness.size());
    const double preliminary_lufs = kLoudnessOffset + 10.0 * std::log10(preliminary_energy);
    const double relative_gate = preliminary_lufs - 10.0;

    double gated_energy = 0.0;
    std::size_t gated_count = 0;
    for (const double e : block_loudness) {
        const double lufs = kLoudnessOffset + 10.0 * std::log10(e);
        if (lufs >= relative_gate) {
            gated_energy += e;
            ++gated_count;
        }
    }

    if (gated_count == 0 || gated_energy <= 0.0) return kSilenceDb;
    return kLoudnessOffset +
           10.0 * std::log10(gated_energy / static_cast<double>(gated_count));
}

double cubic_sample(const double ym1, const double y0,
                    const double y1, const double y2,
                    const double t) noexcept {
    const double a = -0.5 * ym1 + 1.5 * y0 - 1.5 * y1 + 0.5 * y2;
    const double b = ym1 - 2.5 * y0 + 2.0 * y1 - 0.5 * y2;
    const double c = -0.5 * ym1 + 0.5 * y1;
    return ((a * t + b) * t + c) * t + y0;
}

} // namespace

AudioAnalysis AudioAnalyzer::analyze(const AudioBuffer& buffer) const {
    AudioAnalysis result;
    if (!buffer.is_valid()) return result;

    result.valid = true;
    double sum_squares = 0.0;
    double estimated_true_peak = 0.0;
    const std::size_t frames = buffer.frame_count();
    const std::size_t channels = buffer.channels;

    for (std::size_t i = 0; i < buffer.samples.size(); ++i) {
        const double sample = std::isfinite(buffer.samples[i]) ? buffer.samples[i] : 0.0;
        const double magnitude = std::abs(sample);
        result.sample_peak_linear = std::max(result.sample_peak_linear,
                                               static_cast<float>(magnitude));
        sum_squares += sample * sample;
        if (magnitude >= 0.999F) ++result.clipped_samples;
    }

    result.rms_linear = static_cast<float>(
        std::sqrt(sum_squares / static_cast<double>(buffer.samples.size())));
    result.sample_peak_dbfs = to_db(result.sample_peak_linear);
    result.rms_dbfs = to_db(result.rms_linear);

    for (std::size_t ch = 0; ch < channels; ++ch) {
        for (std::size_t frame = 0; frame < frames; ++frame) {
            const auto at = [&](const long long f) {
                const auto clamped = static_cast<std::size_t>(
                    std::clamp<long long>(f, 0, static_cast<long long>(frames - 1)));
                const float v = buffer.samples[clamped * channels + ch];
                return std::isfinite(v) ? static_cast<double>(v) : 0.0;
            };
            const double y0 = at(static_cast<long long>(frame));
            const double ym1 = at(static_cast<long long>(frame) - 1);
            const double y1 = at(static_cast<long long>(frame) + 1);
            const double y2 = at(static_cast<long long>(frame) + 2);
            estimated_true_peak = std::max(estimated_true_peak, std::abs(y0));
            for (int phase = 1; phase < 4; ++phase) {
                const double interpolated = cubic_sample(ym1, y0, y1, y2,
                                                          static_cast<double>(phase) / 4.0);
                estimated_true_peak = std::max(estimated_true_peak, std::abs(interpolated));
            }
        }
    }

    result.estimated_true_peak_dbfs = to_db(estimated_true_peak);
    result.integrated_lufs = static_cast<float>(integrated_loudness(buffer));
    result.loudness_valid = buffer.channels <= 2 &&
                            frames >= static_cast<std::size_t>(buffer.sample_rate) / 2;
    return result;
}

} // namespace codigo31::dsp
