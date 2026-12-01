# CÓDIGO31 MASTERING PRO

A CPU-first native DSP engine for Regional Mexicano mastering on Windows 11.

## Current engineering status

This repository now includes an early Windows desktop application and a CPU-first DSP engine. It remains an engineering prototype: the processing workflow works, but reference-grade loudness/true-peak validation and professional mastering QA remain in progress.

Implemented source modules:
- Interleaved floating-point audio buffer model.
- Gain stage and sample-peak meter.
- Offline audio analysis: RMS, sample peak, near-full-scale sample count, BS.1770-style gated loudness estimate for mono/stereo, and **estimated** 4x cubic-interpolated true peak.
- Parametric biquad EQ: low-pass, high-pass, peak, low shelf and high shelf.
- Broadband feed-forward compressor with stereo-linked peak detection, attack/release smoothing, soft knee and makeup gain.
- Three-band Linkwitz-Riley 4th-order crossover with independent low/mid/high compression and blend controls.
- CPU-first mastering chain: four-band EQ → three-band dynamics → optional harmonic color → optional stereo width/bass mono → linked-channel lookahead limiter.
- Harmonic Color: adjustable soft saturation and mix. This is an original memoryless saturation effect, not a circuit-modelled tape/tube emulation.
- Stereo Engine: mid/side width and low-frequency side reduction; stereo-only stage, bypassed by default.
- Seven DSP preset profiles: Neutral, Regional Banda, Norteño, Sierreño, Cumbia, Balada and Regional Mexicano moderno. Profiles are conservative starting points, not automatic genre recognition.
- WAV import/export: RIFF PCM 16/24/32-bit and IEEE float32, mono/stereo and up to 8 channels, with offline block processing through the mastering chain. PCM CLI export applies seeded, repeatable TPDF dither; float export remains undithered.
- Command-line render workflow: input WAV → selected mastering preset → PCM/float WAV output.
- Windows desktop GUI: WAV selection, regional preset selection, PCM/float export, background rendering, and a before/after analysis report.
- Windows x64 installer: Inno Setup packaging workflow publishes a downloadable installer artifact from GitHub Actions.

Automated CI currently builds the C++20 core on Windows and Linux and runs smoke tests. A green CI run verifies compilation and those tests only; it does not certify mastering quality or standards compliance. The desktop interface is a functional first version and is still being refined.

## Interface design reference

The visual direction for the Windows desktop application is documented in [docs/ui-reference.svg](docs/ui-reference.svg).

![CÓDIGO31 MASTERING PRO interface concept](docs/ui-reference.svg)

Design direction: charcoal/black surfaces, restrained gold accents, a large stereo waveform, Smart Analyzer spectrum and meters, a modular mastering chain, A/B reference comparison, and WAV/FLAC export controls.

**This image is a design reference only.** It is not a screenshot of a working application; the design reference is not a screenshot of the current functional Windows GUI. The current GUI is an early workflow window; the full analyzer, waveform, modular chain, A/B and FLAC controls are not implemented yet. Meter values shown in the concept are placeholders, not measured audio results.

## Important measurement limitations

- The true-peak value is an estimate from cubic interpolation, not a standards-certified oversampled true-peak meter.
- Loudness is currently a BS.1770-style implementation and has not yet been validated against a conformance test suite or reference meter. Do not treat it as certified EBU R128/ITU-R BS.1770 output.
- The analyzer allocates working memory and is intended for offline analysis, not a real-time audio callback.
- The field `clipped_samples` currently counts samples at or above approximately -0.01 dBFS (0.999 linear), so it is a near-full-scale warning count rather than a strict count of samples above 0 dBFS.

## WAV mastering workflow\n\nAfter building, render a WAV from Developer PowerShell or Command Prompt:\n\n```powershell\n.\\build\\Release\\codigo31_mastering.exe input.wav output.wav moderno pcm24\n```\n\nPresets: `neutral`, `banda`, `norteno`, `sierreno`, `cumbia`, `balada`, `moderno`. Output formats: `pcm16`, `pcm24` (default), `pcm32`, `float32`. The default preset is `moderno`.\n\nThe current loader accepts RIFF/WAVE PCM 16/24/32-bit and IEEE float32, with sample rates from 8 kHz to 384 kHz and up to 8 channels. It currently limits input files to 256 MiB and loads the file into memory for offline processing. PCM export uses deterministic TPDF dither for PCM16/24/32 by default in the CLI. The library API keeps dither opt-in for backwards compatibility; IEEE float32 export does not use dither. WAV extensible, RF64, float64, compressed WAV, and streaming very-large-file processing are not implemented.\n\n## Build (Windows 11)

Requirements:
- CMake 3.20+
- A C++20 compiler (Visual Studio 2022 recommended)

From Developer PowerShell:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\codigo31_mastering.exe
```

For a single-configuration generator, use the corresponding build output directory.

## Planned modules

1. Audio file import/export and session model
2. Reference-grade loudness and true-peak validation
3. Multiband dynamics (three-band crossover implemented; per-band compression and integration pending)
4. Stereo field and low-frequency management
5. Harmonic color (tape/tube/soft clipping)
6. True-peak limiter, oversampling and dither
7. Reference comparison, A/B and export
8. Windows desktop interface
9. VST3 integration

## Licensing

No project-level `LICENSE` file has been added yet. Until one is selected, the repository's reuse and redistribution terms are not clearly declared; do not assume the project is MIT or otherwise open-source licensed.

No third-party source code is currently vendored. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the review policy and research references. In particular, AGPL-licensed code and projects with unverified licenses must not be copied without an explicit compatibility review.

## Product direction

Initial target: **Windows 11 x64 standalone**, with a DSP core designed so a desktop UI and VST3 wrapper can be added later.
