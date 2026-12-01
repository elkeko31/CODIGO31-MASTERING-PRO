#include "codigo31/dsp/compressor.hpp"
#include <algorithm>
#include <cmath>
namespace codigo31::dsp {
namespace {
constexpr double kFloorDb=-120.0;
double db_to_linear(const double db) noexcept { return std::pow(10.0,db/20.0); }
double linear_to_db(const double value) noexcept {
 return value>1.0e-12?20.0*std::log10(value):kFloorDb;
}
double soft_knee_gain(const double input_db,const CompressorParameters& p) noexcept {
 const double threshold=p.threshold_db, ratio=p.ratio, knee=p.knee_db;
 const double slope=1.0/ratio-1.0;
 if(knee>0.0 && input_db>threshold-knee*0.5 && input_db<threshold+knee*0.5) {
  const double x=input_db-threshold+knee*0.5;
  return slope*x*x/(2.0*knee);
 }
 return input_db>threshold?slope*(input_db-threshold):0.0;
}
}
Compressor::Compressor(const std::uint32_t sr) noexcept
 : sample_rate_(std::max<std::uint32_t>(sr,1)) {}
void Compressor::set_parameters(const CompressorParameters& p) noexcept {
 const auto finite_or=[](const float value,const float fallback) noexcept { return std::isfinite(value)?value:fallback; };
 parameters_.threshold_db=std::clamp(finite_or(p.threshold_db,-18.0F),-60.0F,0.0F);
 parameters_.ratio=std::clamp(finite_or(p.ratio,3.0F),1.0F,20.0F);
 parameters_.attack_ms=std::clamp(finite_or(p.attack_ms,10.0F),0.1F,200.0F);
 parameters_.release_ms=std::clamp(finite_or(p.release_ms,120.0F),5.0F,2000.0F);
 parameters_.knee_db=std::clamp(finite_or(p.knee_db,6.0F),0.0F,24.0F);
 parameters_.makeup_gain_db=std::clamp(finite_or(p.makeup_gain_db,0.0F),-24.0F,24.0F);
}
const CompressorParameters& Compressor::parameters() const noexcept { return parameters_; }
CompressorMeter Compressor::meter() const noexcept {
 return {static_cast<float>(linear_to_db(envelope_)),static_cast<float>(gain_reduction_db_)};
}
void Compressor::reset() noexcept { envelope_=0.0;gain_reduction_db_=0.0; }
void Compressor::process(AudioBuffer& buffer) noexcept {
 if(!buffer.is_valid()||buffer.sample_rate!=sample_rate_)return;
 const double attack=std::exp(-1.0/(0.001*parameters_.attack_ms*sample_rate_));
 const double release=std::exp(-1.0/(0.001*parameters_.release_ms*sample_rate_));
 for(std::size_t frame=0;frame<buffer.frame_count();++frame) {
  double detector=0.0;
  for(std::size_t ch=0;ch<buffer.channels;++ch) {
   const float x=buffer.samples[frame*buffer.channels+ch];
   if(std::isfinite(x)) detector=std::max(detector,std::abs(static_cast<double>(x)));
  }
  const double coefficient=detector>envelope_?attack:release;
  envelope_=coefficient*envelope_+(1.0-coefficient)*detector;
  const double input_db=linear_to_db(envelope_);
  const double reduction=soft_knee_gain(input_db,parameters_);
  gain_reduction_db_=-reduction;
  const double gain=db_to_linear(reduction+parameters_.makeup_gain_db);
  for(std::size_t ch=0;ch<buffer.channels;++ch) {
   const std::size_t i=frame*buffer.channels+ch;
   const double x=std::isfinite(buffer.samples[i])?buffer.samples[i]:0.0;
   buffer.samples[i]=static_cast<float>(x*gain);
  }
 }
}
} // namespace codigo31::dsp
