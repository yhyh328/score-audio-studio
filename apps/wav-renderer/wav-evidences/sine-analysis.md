# Sine wave PCM analysis

## Earlier voice and release tests

The last point is the four-voice render with the full 1.25 s release.

![Sine wave PCM analysis by voice count](./sine-analysis.png)

PCM analysis (channel 0, event interval 0.5s)

| Voices | File | Duration | Peak | RMS | Boundary max delta | Global max delta | Rail samples | Tail RMS (100ms) |
|---:|---|---:|---:|---:|---:|---:|---:|---:|
| 4 | `20261220_213208.wav` | 8.000s | 0.9402 | 0.2171 | 0.4404 | 0.4404 | 0 (0.000%) | 0.2790 |
| 8 | `20261220_215336.wav` | 8.000s | 1.0000 | 0.3060 | 0.1226 | 0.1226 | 129 (0.034%) | 0.3304 |
| 12 | `20261220_221345.wav` | 8.000s | 1.0000 | 0.3121 | 0.0248 | 0.0383 | 167 (0.043%) | 0.3215 |
| 16 | `20261220_222316.wav` | 8.000s | 1.0000 | 0.3121 | 0.0248 | 0.0383 | 167 (0.043%) | 0.3215 |
| 4 | `20261227_151001.wav` | 9.250s | 0.9402 | 0.2116 | 0.0233 | 0.0305 | 0 (0.000%) | 0.0126 |

Identical WAV files (byte-for-byte SHA-256):
- `20261220_221345.wav`, `20261220_222316.wav`

Notes: Boundary max delta is |sample[n] - sample[n-1]| at interval boundaries; a large value does not alone prove an audible click.
Rail samples count values >=32766 or <=-32766 (selected channel only); these are saturation candidates, not definitive proof of clipping.
Tail RMS indicates whether there is substantial signal near the end but does not alone prove the WAV was truncated.

## Normalization with four voices

The [December 30 renders](../wav-renderer-status.md) use master gain 0.2
and run for 9.25 s at 48 kHz. Compare these three files at the same volume.
The earlier voice tests used a different master gain.

![Sine wave PCM analysis by normalization mode](./normalization-sine.png)

| Mode | WAV | Peak | RMS | Boundary max delta | Global max delta | Rail samples | Tail RMS (100 ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SUM | [20261230_SUM_Sine.wav](./20261230_SUM_Sine.wav) | 0.18802 | 0.04231 | 0.00467 | 0.00610 | 0 (0.000%) | 0.00251 |
| CoeffRMS | [20261230_CoeffRMS_Sine.wav](./20261230_CoeffRMS_Sine.wav) | 0.18802 | 0.04231 | 0.00467 | 0.00610 | 0 (0.000%) | 0.00251 |
| SignalRMS | [20261230_SignalRMS_Sine.wav](./20261230_SignalRMS_Sine.wav) | 0.26594 | 0.05984 | 0.00659 | 0.00861 | 0 (0.000%) | 0.00355 |

The SUM and CoeffRMS sine files are byte-for-byte identical.
SignalRMS raises the measured mix RMS by 3.01 dB relative to SUM.
All three rail counts are zero, so the lower-right panel has no visible bars.
