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

    return 0;
}
