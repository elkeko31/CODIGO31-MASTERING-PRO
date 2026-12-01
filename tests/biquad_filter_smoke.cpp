#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/biquad_filter.hpp"
#include <cmath>
#include <limits>
int main(){
 codigo31::AudioBuffer b;b.sample_rate=48000;b.channels=2;b.samples.resize(48000*2);
 constexpr double pi=3.14159265358979323846;
 for(std::size_t i=0;i<48000;++i){float x=static_cast<float>(0.1*std::sin(2*pi*1000*i/48000));b.samples[i*2]=x;b.samples[i*2+1]=x;}
 codigo31::dsp::BiquadFilter f(48000,2);f.configure({codigo31::dsp::FilterType::Peak,1000,1,6});f.process(b);
 double energy=0;for(std::size_t i=9600;i<b.samples.size();++i)energy+=static_cast<double>(b.samples[i])*b.samples[i];
 const double rms=std::sqrt(energy/static_cast<double>(b.samples.size()-9600));
 if(!std::isfinite(rms)||rms<0.12)return 1;
 f.reset();codigo31::AudioBuffer mono;mono.sample_rate=48000;mono.channels=1;mono.samples={0.5F};f.process(mono);
 if(std::abs(mono.samples[0]-0.5F)>1e-6F)return 2;
 f.configure({codigo31::dsp::FilterType::Peak,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::quiet_NaN()});
 f.process(b);for(float x:b.samples)if(!std::isfinite(x))return 3;
 codigo31::AudioBuffer wrong_rate;wrong_rate.sample_rate=44100;wrong_rate.channels=2;wrong_rate.samples={0.25F,0.25F};
 f.process(wrong_rate);if(std::abs(wrong_rate.samples[0]-0.25F)>1e-6F)return 4;
 return 0;
}
