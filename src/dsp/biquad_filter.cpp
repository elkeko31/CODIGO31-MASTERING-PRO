#include "codigo31/dsp/biquad_filter.hpp"
#include <algorithm>
#include <cmath>
namespace codigo31::dsp {
namespace { constexpr double kPi=3.14159265358979323846; }
BiquadFilter::BiquadFilter(const std::uint32_t sr,const std::uint32_t ch) noexcept
 : sample_rate_(std::max<std::uint32_t>(sr,1)),channels_(std::clamp<std::uint32_t>(ch,1,8)) {}
void BiquadFilter::configure(const FilterParameters& p) noexcept {
 const double nyquist=static_cast<double>(sample_rate_)*0.5;
 const double max_frequency=std::max(0.01,nyquist*0.95);
 const double min_frequency=std::min(10.0,max_frequency);
 const double requested_frequency=std::isfinite(p.frequency_hz)?static_cast<double>(p.frequency_hz):1000.0;
 const double requested_q=std::isfinite(p.q)?static_cast<double>(p.q):0.707;
 const double requested_gain=std::isfinite(p.gain_db)?static_cast<double>(p.gain_db):0.0;
 const double f=std::clamp(requested_frequency,min_frequency,max_frequency);
 const double q=std::clamp(requested_q,0.1,18.0);
 const double gain=std::clamp(requested_gain,-24.0,24.0);
 const double w=2.0*kPi*f/static_cast<double>(sample_rate_),c=std::cos(w),s=std::sin(w);
 const double alpha=s/(2.0*q),A=std::pow(10.0,gain/40.0);
 double b0=1,b1=0,b2=0,a0=1,a1=0,a2=0;
 switch(p.type) {
 case FilterType::LowPass:
  b0=(1-c)*0.5;b1=1-c;b2=(1-c)*0.5;a0=1+alpha;a1=-2*c;a2=1-alpha;break;
 case FilterType::HighPass:
  b0=(1+c)*0.5;b1=-(1+c);b2=(1+c)*0.5;a0=1+alpha;a1=-2*c;a2=1-alpha;break;
 case FilterType::Peak:
  b0=1+alpha*A;b1=-2*c;b2=1-alpha*A;a0=1+alpha/A;a1=-2*c;a2=1-alpha/A;break;
 case FilterType::LowShelf: {
  const double beta=2*std::sqrt(A)*alpha;
  b0=A*((A+1)-(A-1)*c+beta);b1=2*A*((A-1)-(A+1)*c);b2=A*((A+1)-(A-1)*c-beta);
  a0=(A+1)+(A-1)*c+beta;a1=-2*((A-1)+(A+1)*c);a2=(A+1)+(A-1)*c-beta;break;
 }
 case FilterType::HighShelf: {
  const double beta=2*std::sqrt(A)*alpha;
  b0=A*((A+1)+(A-1)*c+beta);b1=-2*A*((A-1)+(A+1)*c);b2=A*((A+1)+(A-1)*c-beta);
  a0=(A+1)-(A-1)*c+beta;a1=2*((A-1)-(A+1)*c);a2=(A+1)-(A-1)*c-beta;break;
 }
 }
 if(std::abs(a0)<1.0e-12)return;
 b0_=b0/a0;b1_=b1/a0;b2_=b2/a0;a1_=a1/a0;a2_=a2/a0;
}
void BiquadFilter::reset() noexcept { for(auto& s:states_){s.z1=0;s.z2=0;} }
void BiquadFilter::process(AudioBuffer& buffer) noexcept {
 if(!buffer.is_valid()||buffer.channels!=channels_||buffer.sample_rate!=sample_rate_)return;
 for(std::size_t frame=0;frame<buffer.frame_count();++frame) for(std::size_t ch=0;ch<channels_;++ch) {
  const auto i=frame*channels_+ch;
  const double x=std::isfinite(buffer.samples[i])?buffer.samples[i]:0.0;
  auto& st=states_[ch];const double y=b0_*x+st.z1;
  st.z1=b1_*x-a1_*y+st.z2;st.z2=b2_*x-a2_*y;buffer.samples[i]=static_cast<float>(y);
 }
}
} // namespace codigo31::dsp
