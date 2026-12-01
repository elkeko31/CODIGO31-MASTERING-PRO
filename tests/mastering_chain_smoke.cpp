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

    // Integrated harmonic color must affect the signal when enabled.
    p.enable_color = true;
    p.color.drive_db = 18.0F;
    p.color.mix = 1.0F;
    chain.set_parameters(p);
    AudioBuffer color_input{sample_rate, 2, std::vector<float>(block_frames * 2)};
    AudioBuffer color_output{sample_rate, 2, std::vector<float>(block_frames * 2, 0.0F)};
    for (std::size_t i = 0; i < block_frames; ++i) {
        const float x = 0.7F * std::sin(2.0F * 3.141592653589793F * 997.0F *
                                        static_cast<float>(i) / sample_rate);
        color_input.samples[i * 2] = color_input.samples[i * 2 + 1] = x;
    }
    if (!chain.process(color_input, color_output)) return 8;
    bool color_changed = false;
    for (std::size_t i = 0; i < color_output.samples.size(); ++i) {
        if (!std::isfinite(color_output.samples[i])) return 9;
        if (std::abs(color_output.samples[i] - color_input.samples[i]) > 1.0e-4F)
            color_changed = true;
    }
    if (!color_changed) return 10;

    // Color wet/dry at zero mix is exactly transparent.
    p.color.mix = 0.0F;
    chain.set_parameters(p);
    if (!chain.process(color_input, color_output)) return 11;
    for (std::size_t i = 0; i < color_output.samples.size(); ++i)
        if (std::abs(color_output.samples[i] - color_input.samples[i]) > 1.0e-7F) return 12;

    // Integrated stereo width=0 must produce a dual-mono signal.
    p.enable_stereo = true;
    p.stereo.width = 0.0F;
    p.stereo.bass_mono_enabled = false;
    chain.set_parameters(p);
    if (!chain.process(color_input, color_output)) return 13;
    for (std::size_t i = 0; i < block_frames; ++i)
        if (std::abs(color_output.samples[i * 2] - color_output.samples[i * 2 + 1]) > 1.0e-6F)
            return 14;

    AudioBuffer wrong_rate{44100, 2, std::vector<float>(block_frames * 2, 0.0F)};
    if (chain.process(wrong_rate, bypass_output)) return 15;

    AudioBuffer oversized{sample_rate, 2, std::vector<float>((block_frames + 1) * 2, 0.0F)};
    AudioBuffer oversized_output{sample_rate, 2, std::vector<float>((block_frames + 1) * 2, 0.0F)};
    if (chain.process(oversized, oversized_output)) return 16;

    std::cout << "Mastering chain smoke test passed\n";
    return 0;
}
