#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/compressor.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <iostream>
int main(){
 codigo31::AudioBuffer b;b.sample_rate=48000;b.channels=2;b.samples.resize(48000*2,0.8F);
 codigo31::dsp::Compressor c(48000);
 c.set_parameters({-18.0F,4.0F,1.0F,100.0F,0.0F,0.0F});
 c.process(b);
 double peak=0;for(float x:b.samples)peak=std::max(peak,std::abs(static_cast<double>(x)));
 if(!std::isfinite(peak)||peak>=0.8){std::cerr<<"peak="<<peak<<" envelope="<<c.meter().envelope_db<<" gr="<<c.meter().gain_reduction_db<<" threshold="<<c.parameters().threshold_db<<" ratio="<<c.parameters().ratio<<" sample="<<b.samples[100]<<" valid="<<b.is_valid()<<" sr="<<b.sample_rate<<"\\n";return 1;}
 if(c.meter().gain_reduction_db<=0.0F){std::cerr<<"gain reduction="<<c.meter().gain_reduction_db<<"\\n";return 2;}
 const auto before=b.samples[100];
 codigo31::AudioBuffer wrong;wrong.sample_rate=44100;wrong.channels=2;wrong.samples={0.25F,0.25F};
 c.process(wrong);if(std::abs(wrong.samples[0]-0.25F)>1e-6F){std::cerr<<"wrong-rate sample changed\\n";return 3;}
 (void)before;
 const float nan=std::numeric_limits<float>::quiet_NaN();
 c.set_parameters({nan,nan,nan,nan,nan,nan});
 const auto& p=c.parameters();
 if(!std::isfinite(p.threshold_db)||!std::isfinite(p.ratio)||!std::isfinite(p.attack_ms)||!std::isfinite(p.release_ms)||!std::isfinite(p.knee_db)||!std::isfinite(p.makeup_gain_db)){std::cerr<<"non-finite sanitized parameter\\n";return 4;}
 return 0;
}
