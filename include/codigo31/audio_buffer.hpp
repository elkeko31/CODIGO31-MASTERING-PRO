#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace codigo31 {

struct AudioBuffer {
    std::uint32_t sample_rate = 0;
    std::uint32_t channels = 0;
    std::vector<float> samples;

    [[nodiscard]] std::size_t frame_count() const noexcept {
        return channels == 0 ? 0 : samples.size() / channels;
    }

    [[nodiscard]] bool is_valid() const noexcept {
        return sample_rate > 0 &&
               channels > 0 &&
               !samples.empty() &&
               samples.size() % channels == 0;
    }
};

} // namespace codigo31
