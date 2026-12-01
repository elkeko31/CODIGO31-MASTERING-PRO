#include "codigo31/io/wav_file.hpp"

#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

int main() {
    using namespace codigo31;
    using namespace codigo31::io;

    AudioBuffer source{48000, 2, {}};
    for (int i = 0; i < 1000; ++i) {
        const float x = 0.8F * std::sin(2.0F * 3.141592653589793F * 440.0F *
                                       static_cast<float>(i) / 48000.0F);
        source.samples.push_back(x);
        source.samples.push_back(-x);
    }

    const WavEncoding formats[]{WavEncoding::Pcm16, WavEncoding::Pcm24,
                                WavEncoding::Pcm32, WavEncoding::Float32};
    const float tolerances[]{0.00004F, 0.000001F, 0.00000001F, 0.0F};
    for (std::size_t f = 0; f < 4; ++f) {
        const std::string path = "codigo31_wav_roundtrip_" + std::to_string(f) + ".wav";
        WavError error{};
        if (!write_wav(path, source, formats[f], error)) {
            std::cerr << wav_error_message(error) << "\n"; return 1;
        }
        AudioBuffer decoded;
        if (!load_wav(path, decoded, error)) {
            std::cerr << wav_error_message(error) << "\n"; std::remove(path.c_str()); return 2;
        }
        if (decoded.sample_rate != source.sample_rate || decoded.channels != source.channels ||
            decoded.samples.size() != source.samples.size()) return 3;
        for (std::size_t i = 0; i < source.samples.size(); ++i)
            if (std::abs(decoded.samples[i] - source.samples[i]) > tolerances[f]) return 4;
        std::remove(path.c_str());
    }

    WavError error{};
    AudioBuffer invalid;
    if (load_wav("codigo31_this_file_does_not_exist.wav", invalid, error) ||
        error != WavError::OpenFailed) return 5;
    std::cout << "WAV I/O smoke test passed\n";
    return 0;
}
