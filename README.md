# CÓDIGO31 MASTERING PRO

A native audio mastering engine designed for Regional Mexicano production on Windows 11.

## Project goals

- Build a reliable, CPU-first mastering engine for modest Windows PCs.
- Prioritize transparent gain staging, metering, EQ, dynamics and true-peak limiting.
- Provide genre-aware starting points for Banda, Norteño, Sierreño, Cumbia and Regional Mexicano ballads.
- Keep the DSP core independent from the future desktop interface and plugin wrappers.
- Preserve clear licensing records for every third-party component.

## Current status

**Phase 0 — Foundation**

This repository starts with a dependency-free C++ DSP core scaffold:
- Interleaved floating-point audio buffer model.
- Gain stage with dB/linear conversion.
- Peak and sample-peak metering.
- CMake build and a small smoke-test executable.

This is an engineering foundation, not yet a complete mastering application. No audio file import/export, graphical interface, loudness normalization or true-peak limiter is claimed at this stage.

## Build (Windows 11)

Requirements:
- CMake 3.20+
- A C++20 compiler (Visual Studio 2022 recommended)

From a Developer PowerShell:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.uild\Release\codigo31_mastering.exe
```

If using a single-configuration generator, run the executable from the corresponding build output directory.

## Planned modules

1. Audio I/O and session model
2. Analysis: sample peak, true peak, RMS and integrated loudness
3. Parametric and dynamic EQ
4. Broadband and multiband dynamics
5. Stereo field and low-frequency management
6. Harmonic color (tape/tube/soft clipping)
7. True-peak limiter, oversampling and dither
8. Reference comparison, A/B and export
9. Windows desktop application
10. VST3 integration

## Licensing policy

The project will keep original Código31 code separate from third-party code. Before importing any external implementation, its license and dependency licenses must be reviewed and recorded in `THIRD_PARTY_NOTICES.md`.

Granite Limiter was identified as a possible MIT-licensed reference/component; no source has been copied into this repository yet. Projects with unverified licensing, or licenses with source-distribution obligations, will not be copied without an explicit compatibility review.

## Product direction

Initial target: **Windows 11 x64 standalone**. The DSP core is being designed so a desktop UI and a VST3 wrapper can be added without rewriting the audio processing layer.
