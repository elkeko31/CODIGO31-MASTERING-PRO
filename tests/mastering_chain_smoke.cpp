#include "codigo31/dsp/mastering_chain.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace codigo31;
    using namespace codigo31::dsp;

    MasteringChain chain;
    if (!chain.prepare(48000, 2, 256)) return 1;

    MasteringChainParameters p;
    p.eq[0].gain_db = 1.5F;
    p.dynamics.low.threshold_db = -18.0F;
    p.dynamics.mid.threshold_db = -18.0F;
    p.dynamics.high.threshold_db = -18.0F;
    p.limiter.ceiling_db = -1.0F;
    chain.set_parameters(p);

    AudioBuffer input{48000, 2, std::vector<float>(512, 0.0F)};
    AudioBuffer output{48000, 2, std::vector<float>(512, 0.0F)};
    for (std::size_t i = 0; i < 256; ++i) {
        const float x = 1.2F * std::sin(2.0 * 3.141592653589793 * 440.0 * i / 48000.0);
        input.samples[i * 2] = input.samples[i * 2 + 1] = x;
    }
    if (!chain.process(input, output)) return 2;
    for (float x : output.samples) if (!std::isfinite(x)) return 3;

    p.enable_eq = false;
    p.enable_multiband = false;
    p.enable_limiter = false;
    chain.set_parameters(p);
    if (!chain.process(input, output)) return 4;
    if (!std::equal(input.samples.begin(), input.samples.end(), output.samples.begin())) return 5;

    AudioBuffer wrong_rate{44100, 2, std::vector<float>(512, 0.0F)};
    if (chain.process(wrong_rate, output)) return 6;

    std::cout << "Mastering chain smoke test passed\n";
    return 0;
}
