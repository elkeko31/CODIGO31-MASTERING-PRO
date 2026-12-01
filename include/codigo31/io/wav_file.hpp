#pragma once

#include "codigo31/audio_buffer.hpp"

#include <cstdint>
#include <string>

namespace codigo31::io {

enum class WavEncoding : std::uint8_t {
    Pcm16,
    Pcm24,
    Pcm32,
    Float32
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
[[nodiscard]] bool load_wav(const std::string& path, AudioBuffer& output,
                            WavError& error) noexcept;

// Writes interleaved audio as PCM 16/24/32-bit or IEEE float32.
[[nodiscard]] bool write_wav(const std::string& path, const AudioBuffer& input,
                             WavEncoding encoding, WavError& error) noexcept;

[[nodiscard]] const char* wav_error_message(WavError error) noexcept;

} // namespace codigo31::io
