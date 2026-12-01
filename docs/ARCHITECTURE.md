# Architecture

## Design rules

- DSP code must not depend on the desktop UI.
- Audio is represented internally as interleaved 32-bit floating-point samples at the current foundation stage.
- Processing functions must avoid file I/O, UI calls and blocking work.
- Every module must define input assumptions, parameter ranges and tests.
- Real-time plugin processing must avoid allocations; the initial offline core will be adapted to this rule before VST3 integration.

## Planned processing graph

```text
Audio Input
  -> Input Trim
  -> Analysis
  -> Parametric EQ
  -> Dynamics / Multiband
  -> Harmonic Color
  -> Stereo Management
  -> True-Peak Limiter
  -> Dither / Export
```

The final graph will be configurable. Analysis taps will be available before and after processing.

## Modules

| Module | Responsibility |
|---|---|
| Audio I/O | WAV/FLAC decode, session format and export |
| Analyzer | Sample peak, true peak, RMS and loudness |
| EQ | Parametric filters and dynamic bands |
| Dynamics | Compressor, glue and multiband control |
| Color | Controlled saturation and harmonic enhancement |
| Stereo | Width, mono compatibility and low-frequency focus |
| Limiter | Look-ahead, oversampling and true-peak ceiling |
| Presets | Genre-oriented starting points, never one-click promises |

## Initial genre preset families

- Regional Mexicano
- Banda Sinaloense
- Banda Romántica
- Norteño
- Norteño Sax
- Sierreño
- Campirano
- Cumbia Tumbada
- Cumbia Romántica
- Balada Regional

Presets will be conservative starting points. The engine must not assume every mix in a genre needs identical EQ or loudness.

## Milestones

1. Foundation and repeatable builds.
2. Audio file I/O and session validation.
3. Analysis and loudness measurement.
4. EQ and dynamics.
5. Limiter and export validation.
6. Reference workflow and presets.
7. Windows desktop UI.
8. VST3 wrapper and host testing.
