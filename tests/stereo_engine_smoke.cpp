#include "codigo31/dsp/stereo_engine.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace codigo31;
    using namespace codigo31::dsp;
    constexpr std::uint32_t rate = 48000;
    constexpr std::size_t frames = 1024;

    StereoEngine engine;
    if (!engine.prepare(rate, 2, frames)) return 1;
    AudioBuffer input{rate, 2, std::vector<float>(frames * 2)};
    AudioBuffer output{rate, 2, std::vector<float>(frames * 2, 0.0F)};

    // Width=1 with bass mono disabled is a transparent pass-through.
    StereoEngineParameters p;
    p.width = 1.0F;
    p.bass_mono_enabled = false;
    engine.set_parameters(p);
    for (std::size_t i = 0; i < frames; ++i) {
        input.samples[i * 2] = 0.4F * std::sin(0.03F * static_cast<float>(i));
        input.samples[i * 2 + 1] = 0.3F * std::cos(0.02F * static_cast<float>(i));
    }
    if (!engine.process(input, output)) return 2;
    for (std::size_t i = 0; i < input.samples.size(); ++i)
        if (std::abs(input.samples[i] - output.samples[i]) > 1.0e-6F) return 3;

    // Width=0 produces dual mono; the mono fold-down is the original mid.
    p.width = 0.0F;
    engine.set_parameters(p);
    if (!engine.process(input, output)) return 4;
    for (std::size_t i = 0; i < frames; ++i)
        if (std::abs(output.samples[i * 2] - output.samples[i * 2 + 1]) > 1.0e-6F)
            return 5;

    // Bass mono removes steady-state side energy at DC.
    p.width = 1.0F;
    p.bass_mono_enabled = true;
    p.bass_mono_hz = 120.0F;
    engine.set_parameters(p);
    engine.reset();
    std::fill(input.samples.begin(), input.samples.end(), 0.0F);
    for (std::size_t i = 0; i < frames; ++i) {
        input.samples[i * 2] = 0.8F;
        input.samples[i * 2 + 1] = -0.8F;
    }
    if (!engine.process(input, output)) return 6;
    if (std::abs(output.samples.back()) > 1.0e-3F) return 7;

    AudioBuffer wrong_channels{rate, 1, std::vector<float>(frames, 0.0F)};
    AudioBuffer wrong_output{rate, 1, std::vector<float>(frames, 0.0F)};
    if (engine.process(wrong_channels, wrong_output)) return 8;

    std::cout << "Stereo engine smoke test passed\n";
    return 0;
}
