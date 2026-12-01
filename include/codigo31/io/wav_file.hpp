#pragma once

#include "codigo31/audio_buffer.hpp"

#include <cstdint>
#include <filesystem>

namespace codigo31::io {

enum class WavEncoding : std::uint8_t {
    Pcm16,
    Pcm24,
    Pcm32,
    Float32
};

enum class DitherMode : std::uint8_t {
    None,
    Tpdf
};

enum class WavError : std::uint8_t {
    None,
    OpenFailed,
    FileTooLarge,
    InvalidContainer,
    UnsupportedFormat,
    InvalidAudioData,
    WriteFailed
};

// Loads RIFF/WAVE PCM 16/24/32-bit or IEEE float32 into interleaved float audio.
// The current offline workflow intentionally caps input files at 256 MiB.
[[nodiscard]] bool load_wav(const std::filesystem::path& path, AudioBuffer& output,
                            WavError& error) noexcept;

// Writes interleaved audio as PCM 16/24/32-bit or IEEE float32.
[[nodiscard]] bool write_wav(const std::filesystem::path& path, const AudioBuffer& input,
                             WavEncoding encoding, WavError& error,
                             DitherMode dither = DitherMode::None,
                             std::uint64_t dither_seed = 0xC0315EEDULL) noexcept;

[[nodiscard]] const char* wav_error_message(WavError error) noexcept;

} // namespace codigo31::io
