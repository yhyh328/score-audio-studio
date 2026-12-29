# Oscillator Waveform Graphs

These graphs are generated from CSV samples produced by
`packages/dsp-core/tests/OscillatorTest.cpp`.

The generated files are organized by test case:

```text
docs/Oscillator/
├── test-default-sine/
├── test-default-wave-forms/
├── test-harmonic-limit/
├── test-aliasing-allowed/
└── test-harmonics-above-nyquist-are-filtered/
```

Each graph file uses the corresponding CSV file name with a `.png` extension.

## Common notes

- The oscillator uses additive synthesis.
- The default normalization mode is `SignalRMS` with a target RMS of 1.0.
- RMS normalization allows peaks outside `[-1, 1]`.
- A finite number of harmonics is used. Discontinuous waveforms can show
  ringing near their transitions because of the Gibbs phenomenon.
- A CSV with one sample buffer has one column. A comparison CSV has two
  columns named `<Wave>_normal` and `<Wave>_aliasing`.
- `test-reset` does not generate a graph because it verifies phase restoration.

## Harmonic normalization

Set `Oscillator::normType` before calling `setWaveType()`. That call computes
the harmonic amplitudes. Changing `normType` alone leaves the current
amplitudes unchanged.

Let $a_n$ be the original amplitude of harmonic $n$, $b_n$ its amplitude
after normalization, and $N$ the number of coefficient slots. For Triangle
and Square, the even harmonics have zero amplitude but still count toward $N$.

### None

`None` preserves the original amplitudes, so $b_n = a_n$. This mode provides
the baseline for the waveform comparisons below.

### SUM

`SUM` scales the absolute amplitudes to sum to 1.

$$
b_n = \frac{a_n}{\sum_{k=1}^{N} |a_k|}
$$

Each sine term has magnitude at most 1, so the waveform stays within
`[-1, 1]`. The peak can be much smaller when the harmonics reach their
maxima at different phases.

### CoeffRMS

`CoeffRMS` sets the RMS of the coefficient array to 1.

$$
b_n = \frac{a_n}{\sqrt{\frac{1}{N}\sum_{k=1}^{N} a_k^2}}
$$

With all harmonics present, the resulting signal RMS is $\sqrt{N/2}$.
For 64 coefficient slots, this gives $\sqrt{32} \approx 5.65685$.

### SignalRMS

Over a complete fundamental period, distinct sine harmonics are orthogonal
and each unit sine has mean square $1/2$. The oscillator uses this property
to calculate the signal RMS from the coefficients and scale them to the
target $T$, currently 1.0.

$$
R = \sqrt{\frac{1}{2}\sum_{k=1}^{N} a_k^2},
\qquad b_n = a_n \frac{T}{R}
$$

For a single sine, a target RMS of 1.0 gives a peak of $\sqrt{2}$.
The oscillator normalizes before Nyquist filtering, so removing harmonics
during rendering can reduce the measured RMS below the target.

## Normalization experiments

### Recorded waveform datasets

Match each CSV and PNG to its normalization mode using the timestamp
after the waveform name in the filename.

| Timestamp prefix | Mode |
| --- | --- |
| `20260923_0154` | `None` (original baseline) |
| `20261228_2031` | `SUM` |
| `20261228_2033` | `CoeffRMS` |
| `20261229_0109` | `SignalRMS` (target 1.0) |

### Harmonic limit comparison

Each [CSV](../../packages/dsp-core/tests/data/Oscillator/test-harmonic-limit/)
contains 2,560 samples covering 10 periods at 220 Hz and a sample rate of
56,320 Hz. Sine uses one harmonic. The other waveforms use 64 coefficient
slots, with the highest harmonic below Nyquist. The corresponding
[waveform graphs](test-harmonic-limit/) show how the peaks vary by mode.

#### Measured signal RMS

| Waveform | `None` | `SUM` | `CoeffRMS` | `SignalRMS` |
| --- | ---: | ---: | ---: | ---: |
| Sine | 0.70711 | 0.70711 | 0.70711 | 1.00000 |
| Triangle | 0.71228 | 0.58103 | 5.65685 | 1.00000 |
| Square | 0.78291 | 0.28840 | 5.65685 | 1.00000 |
| Sawtooth | 0.90262 | 0.19027 | 5.65685 | 1.00000 |

#### Measured absolute peak amplitude

| Waveform | `None` | `SUM` | `CoeffRMS` | `SignalRMS` |
| --- | ---: | ---: | ---: | ---: |
| Sine | 1.00000 | 1.00000 | 1.00000 | 1.41421 |
| Triangle | 1.22589 | 1.00000 | 9.73592 | 1.72108 |
| Square | 0.92603 | 0.34113 | 6.69099 | 1.18281 |
| Sawtooth | 1.82733 | 0.38520 | 11.45220 | 2.02448 |

### Observations

- With `SUM`, Sawtooth RMS fell from 0.52705 at the
  [default two harmonics](test-default-wave-forms/) to 0.19027 at 64.
- With `CoeffRMS`, Triangle, Square, and Sawtooth all reached 5.65685 RMS
  despite their different peaks. Each used 64 coefficient slots.
- With `SignalRMS`, all four waveforms reached 1.0 RMS and all four
  exceeded 1.0 in absolute peak amplitude. Sawtooth had the highest
  sampled peak at 2.02448.

### Future evaluation

The next experiment will compare a target RMS of 0.3 with the 1.0 results
above to measure the change in output level and peak headroom.

## Default sine

`test-default-sine` generates one Sine CSV and one graph. It verifies the
default oscillator configuration.

## Default waveforms

`test-default-wave-forms` uses the default harmonic settings for Sine,
Triangle, Square, and Sawtooth.

The Triangle waveform uses the minimum harmonic setting. It contains the
fundamental and the third harmonic, so it looks and sounds similar to a sine
wave. It is still a triangle-wave approximation in the additive model.

The default graphs are therefore useful for checking the default settings,
but they do not represent fully developed ideal waveforms.

## Harmonic limit

`test-harmonic-limit` requests more than the supported maximum number of
harmonics. The oscillator clamps the value to 64.

For Triangle and Square, only odd harmonics contribute. Thus, a maximum of 64
means that the active harmonic numbers are `1, 3, 5, ..., 63`.

## Aliasing allowed

In `test-aliasing-allowed`, the fundamental frequency itself is above the
Nyquist frequency.

- `normal` filters the fundamental and is silent.
- `aliasing` keeps the out-of-band frequency, which produces an aliased signal.

This test intentionally compares a silent normal buffer with a non-silent
aliasing buffer.

## Harmonics above Nyquist

In `test-harmonics-above-nyquist-are-filtered`, the fundamental frequency is
below Nyquist, but higher harmonics exceed it.

- `normal` keeps harmonics at or below Nyquist.
- `aliasing` keeps the higher harmonics as well.
- `normal` is not silent because the fundamental and lower harmonics remain.
- Triangle graphs can look almost identical because triangle-wave harmonic
  amplitudes decrease as `1 / n²`.

## Regenerating the graphs

The test suite exercises all four modes for the default waveforms and the
harmonic limit. It exports CSVs only for the current default mode.
The plotting script uses the most recently modified CSV for each test
and waveform. Run both commands from the project root.

```bash
python3 tools/visualize_oscillator.py --generate-inputs
python3 tools/visualize_oscillator.py --generate-outputs
```

The following commands delete **all** oscillator CSVs and PNGs, including
the recorded experiments above. Save any datasets you want to keep first.

```bash
python3 tools/visualize_oscillator.py --clear-inputs
python3 tools/visualize_oscillator.py --clear-outputs
```
