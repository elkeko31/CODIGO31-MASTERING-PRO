#include "codigo31/io/wav_file.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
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

    // Odd-sized mono PCM24 data chunks must include RIFF word-alignment padding.
    AudioBuffer odd_mono{48000, 1, {0.25F}};
    const std::string odd_path = "codigo31_wav_odd_mono_pcm24.wav";
    WavError error{};
    if (!write_wav(odd_path, odd_mono, WavEncoding::Pcm24, error)) return 5;
    {
        std::ifstream file(odd_path, std::ios::binary | std::ios::ate);
        if (!file || file.tellg() != 48) return 6;
        file.seekg(4, std::ios::beg);
        unsigned char riff_size[4]{};
        if (!file.read(reinterpret_cast<char*>(riff_size), 4)) return 7;
        const unsigned int declared_size = static_cast<unsigned int>(riff_size[0]) |
            (static_cast<unsigned int>(riff_size[1]) << 8U) |
            (static_cast<unsigned int>(riff_size[2]) << 16U) |
            (static_cast<unsigned int>(riff_size[3]) << 24U);
        if (declared_size != 40U) return 8;
    }
    AudioBuffer odd_decoded;
    if (!load_wav(odd_path, odd_decoded, error)) {
        std::remove(odd_path.c_str());
        return 9;
    }
    std::remove(odd_path.c_str());
    if (odd_decoded.channels != 1 || odd_decoded.samples.size() != 1 ||
        std::abs(odd_decoded.samples[0] - odd_mono.samples[0]) > 0.000001F) return 10;

    // TPDF dither must be deterministic for a fixed seed and add a bounded,
    // non-zero noise floor to digital silence when enabled.
    AudioBuffer silence{48000, 1, std::vector<float>(20000, 0.0F)};
    const std::string dither_a = "codigo31_dither_a.wav";
    const std::string dither_b = "codigo31_dither_b.wav";
    const std::string plain = "codigo31_dither_plain.wav";
    if (!write_wav(dither_a, silence, WavEncoding::Pcm16, error, DitherMode::Tpdf, 1234567ULL)) return 12;
    if (!write_wav(dither_b, silence, WavEncoding::Pcm16, error, DitherMode::Tpdf, 1234567ULL)) return 13;
    if (!write_wav(plain, silence, WavEncoding::Pcm16, error, DitherMode::None)) return 14;
    {
        std::ifstream a(dither_a, std::ios::binary), b(dither_b, std::ios::binary);
        std::vector<char> ab((std::istreambuf_iterator<char>(a)), {});
        std::vector<char> bb((std::istreambuf_iterator<char>(b)), {});
        if (ab.empty() || ab != bb) return 15;
    }
    AudioBuffer dithered, undithered;
    if (!load_wav(dither_a, dithered, error) || !load_wav(plain, undithered, error)) return 16;
    bool saw_dither = false;
    for (std::size_t i = 0; i < silence.samples.size(); ++i) {
        if (undithered.samples[i] != 0.0F) return 17;
        if (dithered.samples[i] != 0.0F) saw_dither = true;
        if (std::abs(dithered.samples[i]) > (1.0F / 32768.0F) + 1.0e-7F) return 18;
    }
    std::remove(dither_a.c_str());
    std::remove(dither_b.c_str());
    std::remove(plain.c_str());
    if (!saw_dither) return 19;

    AudioBuffer invalid;
    if (load_wav("codigo31_this_file_does_not_exist.wav", invalid, error) ||
        error != WavError::OpenFailed) return 11;
    std::cout << "WAV I/O smoke test passed\n";
    return 0;
}
