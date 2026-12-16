# Alias-rejection measurement

Date: 2026-11-22

Tool: `namforge/vst/Source/AliasTest.cpp`  
Target: `NamForgeAliasTest`

## What it measures

A bin-centred sine is rendered through the full demo chain at 48 kHz:

```text
Kraken -> five-band EQ -> stage -> Peavey -> safety filters
```

The FFT is 32768 points, Hann-windowed. The tool sums the non-harmonic bins for
2x Off and On and reports:

- **mean alias**: average non-harmonic bin power relative to the fundamental;
- **peak alias**: strongest non-harmonic bin relative to the fundamental;
- alias-bin count.

Harmonic bins are excluded with a guard of 32 bins; DC/rumble is excluded.

## Result (re-measured 2026-12-17)

> Figures re-measured 2026-12-17 after fixing AliasTest (dB were computed as 10*log10 of magnitudes, so earlier figures were half-scale) and on the NamEngine build.


Input:

- 48 kHz, 512-sample blocks
- amplitude 0.05
- mono off
- input/output/stage 0 dB
- Kraken Gain 5
- both models Standard
- 2x Off vs On
- tones passed as the executable's first argument; `--sweep` runs the full table

Sweep (8 tones, 7–11 kHz; 8 kHz excluded — its harmonics land on Nyquist/DC and
the metric is not meaningful there):

| Tone | 2x Off mean | 2x On mean | Mean reduction | Peak reduction |
|---:|---:|---:|---:|---:|
| 7000 Hz | −90.16 dB | −102.46 dB | **12.29 dB** | **14.38 dB** |
| 7500 Hz | −90.71 dB | −100.10 dB | **9.39 dB** | **10.06 dB** |
| 8500 Hz | −86.15 dB | −94.04 dB | **7.89 dB** | **5.67 dB** |
| 9000 Hz | −86.04 dB | −98.01 dB | **11.97 dB** | **14.56 dB** |
| 9500 Hz | −86.53 dB | −97.42 dB | **10.88 dB** | **13.19 dB** |
| 10000 Hz | −85.75 dB | −101.24 dB | **15.48 dB** | **13.83 dB** |
| 10500 Hz | −86.21 dB | −95.47 dB | **9.26 dB** | **7.53 dB** |
| 11000 Hz | −79.45 dB | −92.95 dB | **13.50 dB** | **11.26 dB** |
| **Average** | | | **11.33 dB** | **11.31 dB** |

The 7324.219 Hz run in detail:

| Mode | Fundamental | Mean alias | Peak alias |
|---|---:|---:|---:|
| 2x Off | −23.72 dB | **−88.43 dB** | **−24.64 dB** (18.70 kHz) |
| 2x On | −23.76 dB | **−101.22 dB** | **−41.03 dB** (15.43 kHz) |

Single-tone reduction: 12.79 dB mean, 16.39 dB peak. The 4x offline build over the same sweep: 22.73 dB mean, 22.85 dB peak.

Low-tone caveat: a 4000 Hz run gives a *negative* reduction with this metric.
At that frequency, model sidebands land close to the fundamental and the
non-harmonic floor is extremely low, so the measurement is contaminated by
window/guard limitations. Do not use 4 kHz as an alias-reduction claim. 8 kHz is
excluded for the same reason: its 6th harmonic folds to DC and 3rd sits on
Nyquist.

## Caveat

This is **not** a standardised alias metric. The non-harmonic floor includes:

- legitimate intermodulation/noise from the amp models;
- other model-generated broadband content;
- the test tone's own window skirts and low-frequency sidebands.

It is useful as a same-chain, same-input before/after check, not as an absolute
THD/alias figure. A proper log sweep and a DAW/host measurement are still
needed.

## Reproduce

```powershell
cd D:\Coding\NAMHISEModule

$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'

& $cmake --build build-vst --config Release --target NamForgeAliasTest
& build-vst\NamForgeAliasTest_artefacts\Release\NamForgeAliasTest.exe --sweep
```

Use a single frequency instead of `--sweep` for one detailed run, e.g.
`... NamForgeAliasTest.exe 7324.219`.

The tool exits non-zero only if no audio is captured.
