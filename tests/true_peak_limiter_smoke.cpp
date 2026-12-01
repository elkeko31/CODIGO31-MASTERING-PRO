#include "codigo31/dsp/true_peak_limiter.hpp"

#include <algorithm>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace codigo31;
    using namespace codigo31::dsp;

    TruePeakLimiter limiter;
    TruePeakLimiterParameters p;
    p.ceiling_db = -1.0F;
    p.lookahead_ms = 5.0F;
    p.release_ms = 80.0F;
    limiter.set_parameters(p);
    if (!limiter.prepare(48000, 2, 256)) return 1;

    constexpr std::size_t frames = 5120;
    AudioBuffer input{48000, 2, std::vector<float>(frames * 2)};
    AudioBuffer output{48000, 2, std::vector<float>(frames * 2, 0.0F)};
    for (std::size_t i = 0; i < frames; ++i) {
        const float x = 1.4F * std::sin(2.0 * 3.141592653589793 * 997.0 * i / 48000.0);
        input.samples[i * 2] = x;
        input.samples[i * 2 + 1] = x;
    }

    // Process in fixed blocks to exercise persistent lookahead state.
    for (std::size_t offset = 0; offset < frames; offset += 256) {
        AudioBuffer in_block{48000, 2, std::vector<float>(input.samples.begin() + offset * 2,
            input.samples.begin() + (offset + 256) * 2)};
        AudioBuffer out_block{48000, 2, std::vector<float>(512, 0.0F)};
        if (!limiter.process(in_block, out_block)) return 2;
        std::copy(out_block.samples.begin(), out_block.samples.end(), output.samples.begin() + offset * 2);
    }

    const std::size_t delay = 240;
    float peak = 0.0F;
    for (std::size_t i = delay; i < frames - delay; ++i) {
        peak = std::max(peak, std::abs(output.samples[i * 2]));
    }
    const float ceiling = std::pow(10.0F, -1.0F / 20.0F);
    if (peak > ceiling + 0.015F) {
        std::cerr << "Limiter exceeded ceiling: " << peak << "\n";
        return 3;
    }
    if (limiter.meter().gain_reduction_db < 0.1F) return 4;

    // Lookahead can be changed after prepare() without reallocating.
    p.lookahead_ms = 10.0F;
    limiter.set_parameters(p);
    if (std::abs(limiter.parameters().lookahead_ms - 10.0F) > 0.001F) return 6;
    AudioBuffer update_in{48000, 2, std::vector<float>(512, 0.25F)};
    AudioBuffer update_out{48000, 2, std::vector<float>(512, 0.0F)};
    if (!limiter.process(update_in, update_out)) return 7;

    AudioBuffer bad_rate{44100, 2, std::vector<float>(512, 0.0F)};
    AudioBuffer bad_out{44100, 2, std::vector<float>(512, 0.0F)};
    if (limiter.process(bad_rate, bad_out)) return 5;

    std::cout << "True peak limiter smoke test passed\n";
    return 0;
}
