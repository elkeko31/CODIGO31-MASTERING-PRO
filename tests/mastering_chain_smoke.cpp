#include "codigo31/dsp/mastering_chain.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace codigo31;
    using namespace codigo31::dsp;

    constexpr std::uint32_t sample_rate = 48000;
    constexpr std::size_t block_frames = 256;
    constexpr std::size_t total_frames = 4096;

    MasteringChain chain;
    if (!chain.prepare(sample_rate, 2, block_frames)) return 1;

    MasteringChainParameters p;
    p.enable_eq = false;
    p.enable_multiband = false;
    p.enable_limiter = true;
    p.limiter.ceiling_db = -1.0F;
    p.limiter.lookahead_ms = 5.0F;
    p.limiter.release_ms = 80.0F;
    chain.set_parameters(p);

    std::vector<float> rendered(total_frames * 2, 0.0F);
    for (std::size_t offset = 0; offset < total_frames; offset += block_frames) {
        AudioBuffer input{sample_rate, 2, std::vector<float>(block_frames * 2)};
        AudioBuffer output{sample_rate, 2, std::vector<float>(block_frames * 2, 0.0F)};
        for (std::size_t frame = 0; frame < block_frames; ++frame) {
            const std::size_t absolute_frame = offset + frame;
            const float x = 1.2F * std::sin(2.0 * 3.141592653589793 * 997.0 *
                                            absolute_frame / sample_rate);
            input.samples[frame * 2] = input.samples[frame * 2 + 1] = x;
        }
        if (!chain.process(input, output)) return 2;
        std::copy(output.samples.begin(), output.samples.end(), rendered.begin() + offset * 2);
    }

    const float ceiling = std::pow(10.0F, -1.0F / 20.0F);
    float steady_state_peak = 0.0F;
    for (std::size_t frame = 300; frame < total_frames; ++frame) {
        const float left = rendered[frame * 2];
        const float right = rendered[frame * 2 + 1];
        if (!std::isfinite(left) || !std::isfinite(right)) return 3;
        steady_state_peak = std::max(steady_state_peak, std::max(std::abs(left), std::abs(right)));
    }
    if (steady_state_peak > ceiling + 0.02F) {
        std::cerr << "Mastering chain limiter exceeded ceiling: " << steady_state_peak << "\n";
        return 4;
    }
    if (chain.limiter_meter().gain_reduction_db < 0.1F) return 5;

    // All-bypass mode must be sample-identical and must not alter the input.
    p.enable_eq = false;
    p.enable_multiband = false;
    p.enable_limiter = false;
    chain.set_parameters(p);
    AudioBuffer bypass_input{sample_rate, 2, std::vector<float>(block_frames * 2, 0.125F)};
    AudioBuffer bypass_output{sample_rate, 2, std::vector<float>(block_frames * 2, 0.0F)};
    if (!chain.process(bypass_input, bypass_output)) return 6;
    if (!std::equal(bypass_input.samples.begin(), bypass_input.samples.end(),
                    bypass_output.samples.begin())) return 7;

    AudioBuffer wrong_rate{44100, 2, std::vector<float>(block_frames * 2, 0.0F)};
    if (chain.process(wrong_rate, bypass_output)) return 8;

    AudioBuffer oversized{sample_rate, 2, std::vector<float>((block_frames + 1) * 2, 0.0F)};
    AudioBuffer oversized_output{sample_rate, 2, std::vector<float>((block_frames + 1) * 2, 0.0F)};
    if (chain.process(oversized, oversized_output)) return 9;

    std::cout << "Mastering chain smoke test passed\n";
    return 0;
}
