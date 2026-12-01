#include "codigo31/dsp/three_band_dynamics.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace codigo31;
    using namespace codigo31::dsp;

    ThreeBandDynamics dynamics;
    if (!dynamics.prepare(48000, 2, 512)) return 1;

    ThreeBandDynamicsParameters parameters;
    parameters.crossover.low_crossover_hz = 250.0F;
    parameters.crossover.high_crossover_hz = 2500.0F;
    parameters.low.threshold_db = -30.0F;
    parameters.low.ratio = 4.0F;
    parameters.mid.threshold_db = -24.0F;
    parameters.mid.ratio = 3.0F;
    parameters.high.threshold_db = -20.0F;
    parameters.high.ratio = 2.0F;
    dynamics.set_parameters(parameters);

    AudioBuffer input{48000, 2, std::vector<float>(512 * 2, 0.0F)};
    AudioBuffer output{48000, 2, std::vector<float>(512 * 2, 0.0F)};
    for (std::size_t frame = 0; frame < input.frame_count(); ++frame) {
        const float sample = 0.45F * std::sin(2.0 * 3.141592653589793 * 100.0 * frame / 48000.0)
                           + 0.35F * std::sin(2.0 * 3.141592653589793 * 1000.0 * frame / 48000.0)
                           + 0.25F * std::sin(2.0 * 3.141592653589793 * 8000.0 * frame / 48000.0);
        input.samples[frame * 2] = sample;
        input.samples[frame * 2 + 1] = sample;
    }

    if (!dynamics.process(input, output)) return 2;
    for (const float value : output.samples) {
        if (!std::isfinite(value)) return 3;
    }

    const auto low_meter = dynamics.low_meter();
    const auto mid_meter = dynamics.mid_meter();
    const auto high_meter = dynamics.high_meter();
    if (!std::isfinite(low_meter.gain_reduction_db) ||
        !std::isfinite(mid_meter.gain_reduction_db) ||
        !std::isfinite(high_meter.gain_reduction_db)) return 4;

    AudioBuffer wrong_output{44100, 2, std::vector<float>(512 * 2, 0.0F)};
    if (dynamics.process(input, wrong_output)) return 5;

    AudioBuffer too_large{48000, 2, std::vector<float>(513 * 2, 0.0F)};
    AudioBuffer too_large_out{48000, 2, std::vector<float>(513 * 2, 0.0F)};
    if (dynamics.process(too_large, too_large_out)) return 6;

    std::cout << "Three-band dynamics smoke test passed\n";
    return 0;
}
