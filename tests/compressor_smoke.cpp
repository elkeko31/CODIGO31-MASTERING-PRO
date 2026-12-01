#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/compressor.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

int main() {
    codigo31::AudioBuffer buffer;
    buffer.sample_rate = 48000;
    buffer.channels = 2;
    buffer.samples.resize(48000 * 2, 0.8F);

    codigo31::dsp::Compressor compressor(48000);
    compressor.set_parameters({-18.0F, 4.0F, 1.0F, 100.0F, 0.0F, 0.0F});
    compressor.process(buffer);

    double peak = 0.0;
    for (std::size_t i = 4800; i < buffer.samples.size(); ++i) {
        peak = std::max(peak, std::abs(static_cast<double>(buffer.samples[i])));
    }
    if (!std::isfinite(peak) || peak >= 0.8) return 1;
    if (compressor.meter().gain_reduction_db <= 0.0F) {
        std::cerr << "gain reduction=" << compressor.meter().gain_reduction_db << '\n';
        return 2;
    }

    codigo31::AudioBuffer wrong_rate;
    wrong_rate.sample_rate = 44100;
    wrong_rate.channels = 2;
    wrong_rate.samples = {0.25F, 0.25F};
    compressor.process(wrong_rate);
    if (std::abs(wrong_rate.samples[0] - 0.25F) > 1e-6F) {
        std::cerr << "wrong-rate sample changed\n";
        return 3;
    }

    const float nan = std::numeric_limits<float>::quiet_NaN();
    compressor.set_parameters({nan, nan, nan, nan, nan, nan});
    const auto& parameters = compressor.parameters();
    if (!std::isfinite(parameters.threshold_db) ||
        !std::isfinite(parameters.ratio) ||
        !std::isfinite(parameters.attack_ms) ||
        !std::isfinite(parameters.release_ms) ||
        !std::isfinite(parameters.knee_db) ||
        !std::isfinite(parameters.makeup_gain_db)) {
        std::cerr << "non-finite sanitized parameter\n";
        return 4;
    }

    // A 1:1 ratio must leave the signal unchanged when makeup gain is zero.
    codigo31::AudioBuffer unity;
    unity.sample_rate = 48000;
    unity.channels = 1;
    unity.samples.resize(2048, 0.6F);
    codigo31::dsp::Compressor unity_compressor(48000);
    unity_compressor.set_parameters({-18.0F, 1.0F, 0.1F, 100.0F, 0.0F, 0.0F});
    unity_compressor.process(unity);
    for (const float sample : unity.samples) {
        if (std::abs(sample - 0.6F) > 1e-5F) return 5;
    }

    // Stereo-linked detection must apply the same gain to both channels.
    codigo31::AudioBuffer stereo;
    stereo.sample_rate = 48000;
    stereo.channels = 2;
    stereo.samples.resize(4800 * 2);
    for (std::size_t frame = 0; frame < 4800; ++frame) {
        stereo.samples[frame * 2] = 0.8F;
        stereo.samples[frame * 2 + 1] = 0.05F;
    }
    codigo31::dsp::Compressor linked(48000);
    linked.set_parameters({-18.0F, 4.0F, 0.1F, 100.0F, 0.0F, 0.0F});
    linked.process(stereo);
    const double left_gain = stereo.samples[stereo.samples.size() - 2] / 0.8;
    const double right_gain = stereo.samples.back() / 0.05;
    if (std::abs(left_gain - right_gain) > 1e-5) return 6;

    // Attack should build gain reduction; release should then reduce it.
    codigo31::dsp::Compressor dynamics(48000);
    dynamics.set_parameters({-18.0F, 4.0F, 10.0F, 100.0F, 0.0F, 0.0F});
    codigo31::AudioBuffer first_frame;
    first_frame.sample_rate = 48000;
    first_frame.channels = 1;
    first_frame.samples = {0.8F};
    dynamics.process(first_frame);
    const float early_reduction = dynamics.meter().gain_reduction_db;

    codigo31::AudioBuffer sustained;
    sustained.sample_rate = 48000;
    sustained.channels = 1;
    sustained.samples.resize(4800, 0.8F);
    dynamics.process(sustained);
    const float sustained_reduction = dynamics.meter().gain_reduction_db;
    if (!(sustained_reduction > early_reduction + 1.0F)) return 7;

    codigo31::AudioBuffer release;
    release.sample_rate = 48000;
    release.channels = 1;
    release.samples.resize(4800, 0.0F);
    dynamics.process(release);
    const float released_reduction = dynamics.meter().gain_reduction_db;
    if (!(released_reduction < sustained_reduction)) return 8;

    return 0;
}
