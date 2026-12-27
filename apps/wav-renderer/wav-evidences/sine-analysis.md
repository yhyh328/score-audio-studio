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
