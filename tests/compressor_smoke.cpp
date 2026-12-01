#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/compressor.hpp"
#include <cmath>
int main(){
 codigo31::AudioBuffer b;b.sample_rate=48000;b.channels=2;b.samples.resize(48000*2,0.8F);
 codigo31::dsp::Compressor c(48000);
 c.set_parameters({-18.0F,4.0F,1.0F,100.0F,0.0F,0.0F});
 c.process(b);
 double peak=0;for(float x:b.samples)peak=std::max(peak,std::abs(static_cast<double>(x)));
 if(!std::isfinite(peak)||peak>=0.8)return 1;
 if(c.meter().gain_reduction_db>=0.0F)return 2;
 const auto before=b.samples[100];
 codigo31::AudioBuffer wrong;wrong.sample_rate=44100;wrong.channels=2;wrong.samples={0.25F,0.25F};
 c.process(wrong);if(std::abs(wrong.samples[0]-0.25F)>1e-6F)return 3;
 (void)before;return 0;
}
