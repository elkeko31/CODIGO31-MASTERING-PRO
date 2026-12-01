#pragma once
#include "codigo31/audio_buffer.hpp"
#include <cstdint>
namespace codigo31::dsp {
enum class FilterType : std::uint8_t { LowPass, HighPass, Peak, LowShelf, HighShelf };
struct FilterParameters { FilterType type=FilterType::Peak; float frequency_hz=1000.0F; float q=0.707F; float gain_db=0.0F; };
class BiquadFilter {
public:
 explicit BiquadFilter(std::uint32_t sample_rate=48000, std::uint32_t channels=2) noexcept;
 void configure(const FilterParameters& parameters) noexcept;
 void reset() noexcept;
 void process(AudioBuffer& buffer) noexcept;
private:
 struct State { double z1=0.0; double z2=0.0; };
 std::uint32_t sample_rate_=48000, channels_=2;
 double b0_=1.0,b1_=0.0,b2_=0.0,a1_=0.0,a2_=0.0;
 State states_[8]{};
};
} // namespace codigo31::dsp
