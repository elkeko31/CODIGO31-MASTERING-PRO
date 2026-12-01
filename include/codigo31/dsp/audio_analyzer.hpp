#pragma once

#include "codigo31/audio_buffer.hpp"

#include <cstddef>

namespace codigo31::dsp {

struct AudioAnalysis {
    float sample_peak_linear = 0.0F;
    float sample_peak_dbfs = -120.0F;
    float estimated_true_peak_dbfs = -120.0F;
    float rms_linear = 0.0F;
    float rms_dbfs = -120.0F;
    float integrated_lufs = -120.0F;
    std::size_t clipped_samples = 0;
    bool loudness_valid = false;
    bool valid = false;
};

class AudioAnalyzer {
public:
    // BS.1770-style K-weighted gated loudness for mono/stereo buffers.
    // Estimated true peak uses 4x cubic interpolation and is a diagnostic,
    // not a standards-certified oversampled true-peak measurement.
    [[nodiscard]] AudioAnalysis analyze(const AudioBuffer& buffer) const;
};

} // namespace codigo31::dsp
