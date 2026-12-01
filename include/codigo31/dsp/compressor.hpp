#pragma once
#include "codigo31/audio_buffer.hpp"
#include <cstdint>
namespace codigo31::dsp {
struct CompressorParameters {
 float threshold_db=-18.0F;
 float ratio=3.0F;
 float attack_ms=10.0F;
 float release_ms=120.0F;
 float knee_db=6.0F;
 float makeup_gain_db=0.0F;
};
struct CompressorMeter {
 float envelope_db=-120.0F;
 float gain_reduction_db=0.0F;
};
class Compressor {
public:
 explicit Compressor(std::uint32_t sample_rate=48000) noexcept;
 void set_parameters(const CompressorParameters& parameters) noexcept;
 [[nodiscard]] const CompressorParameters& parameters() const noexcept;
 [[nodiscard]] CompressorMeter meter() const noexcept;
 void reset() noexcept;
 void process(AudioBuffer& buffer) noexcept;
private:
 std::uint32_t sample_rate_=48000;
 CompressorParameters parameters_{};
 double envelope_=0.0;
 double gain_reduction_db_=0.0;
};
} // namespace codigo31::dsp
