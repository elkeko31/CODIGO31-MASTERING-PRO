#include "codigo31/dsp/harmonic_color.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace codigo31;
    using namespace codigo31::dsp;
    constexpr std::uint32_t rate = 48000;
    constexpr std::size_t frames = 512;

    HarmonicColor color;
    if (!color.prepare(rate, 2, frames)) return 1;

    AudioBuffer input{rate, 2, std::vector<float>(frames * 2)};
    AudioBuffer output{rate, 2, std::vector<float>(frames * 2, 0.0F)};
    for (std::size_t i = 0; i < frames; ++i) {
        const float x = 0.65F * std::sin(2.0F * 3.14159265358979323846F * 997.0F *
                                         static_cast<float>(i) / rate);
        input.samples[i * 2] = input.samples[i * 2 + 1] = x;
    }

    // Zero drive and unity output must be transparent.
    if (!color.process(input, output)) return 2;
    for (std::size_t i = 0; i < input.samples.size(); ++i)
        if (std::abs(input.samples[i] - output.samples[i]) > 1.0e-7F) return 3;

    HarmonicColorParameters p;
    p.drive_db = 18.0F;
    p.mix = 1.0F;
    color.set_parameters(p);
    if (!color.process(input, output)) return 4;
    bool changed = false;
    for (std::size_t i = 0; i < output.samples.size(); ++i) {
        if (!std::isfinite(output.samples[i])) return 5;
        if (std::abs(output.samples[i] - input.samples[i]) > 1.0e-4F) changed = true;
    }
    if (!changed) return 6;

    p.drive_db = 18.0F;
    p.mix = 0.0F;
    color.set_parameters(p);
    if (!color.process(input, output)) return 7;
    for (std::size_t i = 0; i < input.samples.size(); ++i)
        if (std::abs(input.samples[i] - output.samples[i]) > 1.0e-7F) return 8;

    AudioBuffer invalid{44100, 2, std::vector<float>(frames * 2, 0.0F)};
    if (color.process(invalid, output)) return 9;

    std::cout << "Harmonic color smoke test passed\n";
    return 0;
}
