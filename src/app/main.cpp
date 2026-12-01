#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/mastering_chain.hpp"
#include "codigo31/dsp/mastering_presets.hpp"
#include "codigo31/io/wav_file.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr std::size_t kBlockFrames = 4096;

bool parse_preset(const std::string& name, codigo31::dsp::MasteringPreset& preset) {
    using codigo31::dsp::MasteringPreset;
    if (name == "neutral") preset = MasteringPreset::Neutral;
    else if (name == "banda") preset = MasteringPreset::RegionalBanda;
    else if (name == "norteno" || name == "norteño") preset = MasteringPreset::Norteno;
    else if (name == "sierreno" || name == "sierreño") preset = MasteringPreset::Sierreno;
    else if (name == "cumbia") preset = MasteringPreset::Cumbia;
    else if (name == "balada") preset = MasteringPreset::Balada;
    else if (name == "moderno") preset = MasteringPreset::RegionalModerno;
    else return false;
    return true;
}

bool parse_encoding(const std::string& name, codigo31::io::WavEncoding& encoding) {
    using codigo31::io::WavEncoding;
    if (name == "pcm16") encoding = WavEncoding::Pcm16;
    else if (name == "pcm24") encoding = WavEncoding::Pcm24;
    else if (name == "pcm32") encoding = WavEncoding::Pcm32;
    else if (name == "float32") encoding = WavEncoding::Float32;
    else return false;
    return true;
}

void print_usage() {
    std::cout
        << "CODIGO31 MASTERING PRO - WAV offline mastering\\n\\n"
        << "Usage:\\n"
        << "  codigo31_mastering input.wav output.wav [preset] [format]\\n\\n"
        << "Presets: neutral, banda, norteno, sierreno, cumbia, balada, moderno\\n"
        << "Formats: pcm16, pcm24 (default), pcm32, float32 (default preset: moderno)\\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3 || argc > 5) {
        print_usage();
        return argc < 3 ? 0 : 1;
    }

    using namespace codigo31;
    using namespace codigo31::dsp;
    using namespace codigo31::io;

    MasteringPreset preset = MasteringPreset::RegionalModerno;
    WavEncoding encoding = WavEncoding::Pcm24;
    if (argc >= 4 && !parse_preset(argv[3], preset)) {
        std::cerr << "Unknown preset: " << argv[3] << "\\n";
        print_usage();
        return 2;
    }
    if (argc >= 5 && !parse_encoding(argv[4], encoding)) {
        std::cerr << "Unknown output format: " << argv[4] << "\\n";
        print_usage();
        return 2;
    }

    AudioBuffer input;
    WavError error{};
    if (!load_wav(argv[1], input, error)) {
        std::cerr << "Could not load input: " << wav_error_message(error) << "\\n";
        return 3;
    }

    AudioBuffer mastered;
    mastered.sample_rate = input.sample_rate;
    mastered.channels = input.channels;
    try {
        mastered.samples.resize(input.samples.size());
    } catch (...) {
        std::cerr << "Not enough memory for offline mastering.\\n";
        return 4;
    }

    MasteringChain chain;
    if (!chain.prepare(input.sample_rate, input.channels, kBlockFrames)) {
        std::cerr << "Could not initialize the mastering DSP chain.\\n";
        return 5;
    }
    chain.set_parameters(make_mastering_preset(preset));

    AudioBuffer in_block{input.sample_rate, input.channels, {}};
    AudioBuffer out_block{input.sample_rate, input.channels, {}};
    const std::size_t total_frames = input.frame_count();
    for (std::size_t frame_offset = 0; frame_offset < total_frames; frame_offset += kBlockFrames) {
        const std::size_t frames = std::min(kBlockFrames, total_frames - frame_offset);
        const std::size_t samples = frames * input.channels;
        in_block.samples.resize(samples);
        out_block.samples.resize(samples);
        const auto first = input.samples.begin() + static_cast<std::ptrdiff_t>(frame_offset * input.channels);
        std::copy_n(first, samples, in_block.samples.begin());
        if (!chain.process(in_block, out_block)) {
            std::cerr << "DSP processing failed at frame " << frame_offset << ".\\n";
            return 6;
        }
        const auto destination = mastered.samples.begin() +
            static_cast<std::ptrdiff_t>(frame_offset * input.channels);
        std::copy(out_block.samples.begin(), out_block.samples.end(), destination);
    }

    if (!write_wav(argv[2], mastered, encoding, error,
                   encoding == WavEncoding::Float32 ? DitherMode::None : DitherMode::Tpdf)) {
        std::cerr << "Could not write output: " << wav_error_message(error) << "\\n";
        return 7;
    }

    std::cout << "Código31 Mastering Pro - render complete\\n"
              << "Input: " << argv[1] << "\\n"
              << "Output: " << argv[2] << "\\n"
              << "Preset: " << mastering_preset_name(preset) << "\\n"
              << "Sample rate: " << input.sample_rate << " Hz\\n"
              << "Channels: " << input.channels << "\\n"
              << "Duration: " << static_cast<double>(total_frames) / input.sample_rate << " s\\n"
              << "Output: " << (encoding == WavEncoding::Pcm16 ? "PCM 16-bit" :
                                  encoding == WavEncoding::Pcm24 ? "PCM 24-bit" :
                                  encoding == WavEncoding::Pcm32 ? "PCM 32-bit" : "Float 32-bit")
              << "\\n";
    if (input.channels != 2)
        std::cout << "Note: stereo width stage remains bypassed for this mono/multichannel file.\\n";
    std::cout << "Dither: " << (encoding == WavEncoding::Float32 ? "not applicable (float)" : "TPDF enabled for PCM") << "\\n";
    return 0;
}
