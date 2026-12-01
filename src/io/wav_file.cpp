#include "codigo31/io/wav_file.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <limits>
#include <new>
#include <vector>

namespace codigo31::io {
namespace {

constexpr std::uint64_t kMaximumFileBytes = 256ULL * 1024ULL * 1024ULL;

std::uint64_t next_random(std::uint64_t& state) noexcept {
    // xorshift64*: small, deterministic PRNG suitable for offline dither generation.
    state ^= state >> 12U;
    state ^= state << 25U;
    state ^= state >> 27U;
    return state * 2685821657736338717ULL;
}

double uniform_unit(std::uint64_t& state) noexcept {
    return static_cast<double>(next_random(state) >> 11U) * (1.0 / 9007199254740992.0);
}

std::uint16_t u16(const std::vector<std::uint8_t>& b, std::size_t p) noexcept {
    return static_cast<std::uint16_t>(b[p]) |
           static_cast<std::uint16_t>(static_cast<std::uint16_t>(b[p + 1]) << 8U);
}
std::uint32_t u32(const std::vector<std::uint8_t>& b, std::size_t p) noexcept {
    return static_cast<std::uint32_t>(b[p]) |
           (static_cast<std::uint32_t>(b[p + 1]) << 8U) |
           (static_cast<std::uint32_t>(b[p + 2]) << 16U) |
           (static_cast<std::uint32_t>(b[p + 3]) << 24U);
}
void put16(std::ostream& s, std::uint16_t v) {
    const char b[2]{static_cast<char>(v & 0xffU), static_cast<char>((v >> 8U) & 0xffU)};
    s.write(b, 2);
}
void put32(std::ostream& s, std::uint32_t v) {
    const char b[4]{static_cast<char>(v & 0xffU), static_cast<char>((v >> 8U) & 0xffU),
                    static_cast<char>((v >> 16U) & 0xffU), static_cast<char>((v >> 24U) & 0xffU)};
    s.write(b, 4);
}
bool tag(const std::vector<std::uint8_t>& b, std::size_t p, const char* value) noexcept {
    return p + 4 <= b.size() && b[p] == static_cast<std::uint8_t>(value[0]) &&
           b[p + 1] == static_cast<std::uint8_t>(value[1]) &&
           b[p + 2] == static_cast<std::uint8_t>(value[2]) &&
           b[p + 3] == static_cast<std::uint8_t>(value[3]);
}

} // namespace

bool load_wav(const std::filesystem::path& path, AudioBuffer& output, WavError& error) noexcept {
    error = WavError::None;
    try {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) { error = WavError::OpenFailed; return false; }
        const auto end = file.tellg();
        if (end < 12) { error = WavError::InvalidContainer; return false; }
        const auto length = static_cast<std::uint64_t>(end);
        if (length > kMaximumFileBytes) { error = WavError::FileTooLarge; return false; }
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
        file.seekg(0, std::ios::beg);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) {
            error = WavError::InvalidContainer; return false;
        }
        if (!tag(bytes, 0, "RIFF") || !tag(bytes, 8, "WAVE")) {
            error = WavError::InvalidContainer; return false;
        }

        bool have_fmt = false, have_data = false;
        std::uint16_t format = 0, channels = 0, bits = 0, block_align = 0;
        std::uint32_t sample_rate = 0;
        std::size_t data_offset = 0, data_size = 0;
        const std::uint64_t riff_end = std::min<std::uint64_t>(
            bytes.size(), static_cast<std::uint64_t>(u32(bytes, 4)) + 8ULL);
        for (std::size_t pos = 12; pos + 8 <= riff_end;) {
            const std::uint32_t chunk_size = u32(bytes, pos + 4);
            const std::size_t chunk_start = pos + 8;
            if (static_cast<std::uint64_t>(chunk_start) + chunk_size > riff_end) {
                error = WavError::InvalidContainer; return false;
            }
            if (tag(bytes, pos, "fmt ")) {
                if (chunk_size < 16) { error = WavError::UnsupportedFormat; return false; }
                format = u16(bytes, chunk_start);
                channels = u16(bytes, chunk_start + 2);
                sample_rate = u32(bytes, chunk_start + 4);
                block_align = u16(bytes, chunk_start + 12);
                bits = u16(bytes, chunk_start + 14);
                have_fmt = true;
            } else if (tag(bytes, pos, "data") && !have_data) {
                data_offset = chunk_start;
                data_size = chunk_size;
                have_data = true;
            }
            const std::uint64_t next = static_cast<std::uint64_t>(chunk_start) + chunk_size + (chunk_size & 1U);
            if (next > riff_end) break;
            pos = static_cast<std::size_t>(next);
        }

        if (!have_fmt || !have_data || channels == 0 || channels > 8 ||
            sample_rate < 8000 || sample_rate > 384000 ||
            !((format == 1 && (bits == 16 || bits == 24 || bits == 32)) ||
              (format == 3 && bits == 32))) {
            error = WavError::UnsupportedFormat; return false;
        }
        const std::uint16_t bytes_per_sample = static_cast<std::uint16_t>(bits / 8U);
        const std::uint32_t expected_align = static_cast<std::uint32_t>(channels) * bytes_per_sample;
        if (block_align != expected_align || data_size == 0 || data_size % block_align != 0) {
            error = WavError::InvalidAudioData; return false;
        }
        const std::size_t sample_count = data_size / bytes_per_sample;
        AudioBuffer decoded;
        decoded.sample_rate = sample_rate;
        decoded.channels = channels;
        decoded.samples.resize(sample_count);
        for (std::size_t i = 0; i < sample_count; ++i) {
            const std::size_t p = data_offset + i * bytes_per_sample;
            float value = 0.0F;
            if (format == 3) {
                const std::uint32_t raw = u32(bytes, p);
                std::memcpy(&value, &raw, sizeof(value));
                if (!std::isfinite(value)) { error = WavError::InvalidAudioData; return false; }
            } else if (bits == 16) {
                const auto raw = static_cast<std::int16_t>(u16(bytes, p));
                value = static_cast<float>(raw) / 32768.0F;
            } else if (bits == 24) {
                std::int32_t raw = static_cast<std::int32_t>(bytes[p]) |
                    (static_cast<std::int32_t>(bytes[p + 1]) << 8U) |
                    (static_cast<std::int32_t>(bytes[p + 2]) << 16U);
                if ((raw & 0x00800000) != 0) raw |= static_cast<std::int32_t>(0xff000000U);
                value = static_cast<float>(raw) / 8388608.0F;
            } else {
                const auto raw = static_cast<std::int32_t>(u32(bytes, p));
                value = static_cast<float>(static_cast<double>(raw) / 2147483648.0);
            }
            decoded.samples[i] = value;
        }
        if (!decoded.is_valid()) { error = WavError::InvalidAudioData; return false; }
        output = std::move(decoded);
        return true;
    } catch (const std::bad_alloc&) {
        error = WavError::FileTooLarge;
        return false;
    } catch (...) {
        error = WavError::InvalidContainer;
        return false;
    }
}

bool write_wav(const std::filesystem::path& path, const AudioBuffer& input,
               const WavEncoding encoding, WavError& error,
               const DitherMode dither, std::uint64_t dither_seed) noexcept {
    error = WavError::None;
    if (!input.is_valid() || input.channels > 8 || input.sample_rate < 8000 ||
        input.sample_rate > 384000) { error = WavError::InvalidAudioData; return false; }
    const std::uint16_t bits = encoding == WavEncoding::Pcm16 ? 16 :
                               encoding == WavEncoding::Pcm24 ? 24 :
                               encoding == WavEncoding::Pcm32 || encoding == WavEncoding::Float32 ? 32 : 0;
    if (bits == 0 || (dither != DitherMode::None && dither != DitherMode::Tpdf)) {
        error = WavError::UnsupportedFormat; return false;
    }
    if (encoding == WavEncoding::Float32 && dither != DitherMode::None) {
        error = WavError::UnsupportedFormat; return false;
    }
    std::uint64_t random_state = dither_seed == 0 ? 0xC0315EEDULL : dither_seed;
    const std::uint64_t data_bytes = static_cast<std::uint64_t>(input.samples.size()) * (bits / 8U);
    const std::uint32_t padding_bytes = static_cast<std::uint32_t>(data_bytes & 1ULL);
    if (data_bytes + 36ULL + padding_bytes > std::numeric_limits<std::uint32_t>::max()) {
        error = WavError::FileTooLarge; return false;
    }
    const auto block_align = static_cast<std::uint16_t>(input.channels * (bits / 8U));
    const std::uint64_t byte_rate = static_cast<std::uint64_t>(input.sample_rate) * block_align;
    if (byte_rate > std::numeric_limits<std::uint32_t>::max()) {
        error = WavError::InvalidAudioData; return false;
    }
    try {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file) { error = WavError::OpenFailed; return false; }
        file.write("RIFF", 4); put32(file, static_cast<std::uint32_t>(36ULL + data_bytes + padding_bytes));
        file.write("WAVEfmt ", 8); put32(file, 16);
        put16(file, encoding == WavEncoding::Float32 ? 3 : 1);
        put16(file, static_cast<std::uint16_t>(input.channels));
        put32(file, input.sample_rate); put32(file, static_cast<std::uint32_t>(byte_rate));
        put16(file, block_align); put16(file, bits);
        file.write("data", 4); put32(file, static_cast<std::uint32_t>(data_bytes));
        for (const float sample : input.samples) {
            if (encoding == WavEncoding::Float32) {
                const float finite = std::isfinite(sample) ? sample : 0.0F;
                std::uint32_t raw = 0;
                std::memcpy(&raw, &finite, sizeof(raw));
                put32(file, raw);
                continue;
            }
            const double x = std::clamp(std::isfinite(sample) ? static_cast<double>(sample) : 0.0, -1.0, 1.0);
            const double scale = bits == 16 ? 32768.0 : bits == 24 ? 8388608.0 : 2147483648.0;
            const double noise = dither == DitherMode::Tpdf
                ? uniform_unit(random_state) - uniform_unit(random_state) : 0.0;
            const double quantized = x * scale + noise;
            const double minimum = -scale;
            const double maximum = scale - 1.0;
            const auto q = static_cast<std::int32_t>(
                std::llrint(std::clamp(quantized, minimum, maximum)));
            if (bits == 16) {
                put16(file, static_cast<std::uint16_t>(static_cast<std::int16_t>(q)));
            } else if (bits == 24) {
                const char b[3]{static_cast<char>(q & 0xff), static_cast<char>((q >> 8) & 0xff),
                                static_cast<char>((q >> 16) & 0xff)};
                file.write(b, 3);
            } else {
                put32(file, static_cast<std::uint32_t>(q));
            }
        }
        if (padding_bytes != 0) file.put('\0');
        if (!file) { error = WavError::WriteFailed; return false; }
        return true;
    } catch (...) {
        error = WavError::WriteFailed;
        return false;
    }
}

const char* wav_error_message(const WavError error) noexcept {
    switch (error) {
    case WavError::None: return "No error";
    case WavError::OpenFailed: return "Could not open the file";
    case WavError::FileTooLarge: return "File exceeds the current 256 MiB limit";
    case WavError::InvalidContainer: return "Invalid or truncated RIFF/WAVE file";
    case WavError::UnsupportedFormat: return "Unsupported WAV encoding or audio layout";
    case WavError::InvalidAudioData: return "Invalid WAV audio data";
    case WavError::WriteFailed: return "Could not write the output WAV file";
    }
    return "Unknown WAV error";
}

} // namespace codigo31::io
