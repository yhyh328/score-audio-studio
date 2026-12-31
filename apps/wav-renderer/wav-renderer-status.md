# Wav Renderer Status

## Summary

Introducing a **5 ms fade-out during voice stealing** noticeably reduced audible clicks at note transitions, although some artifacts remain. In the original four-voice sine comparison, the maximum sample discontinuity at note boundaries fell from **0.4404 to 0.0190** (approximately **95.7%**). A later render, after separating the steal tail from the replacement voice, measured **0.0233**.

The **2026-12-30 harmonic normalization comparison** adds 12 WAV renders of the same test score. It compares `SUM`, `CoeffRMS`, and `SignalRMS` under identical render settings. `SignalRMS` gave the most consistent **measured final-mix RMS across waveforms in this test**, but it does **not** guarantee equal perceived loudness or prevent clipping at higher gains.

The recordings and PCM measurements below are experimental evidence, not proof that all remaining clicks or real-time playback issues have been resolved.

## C4 and chord output levels — 2026-12-31

At unity instrument and master gain, **4 of 12 C4 settings** and **7 of 12 chord
settings** exceeded full scale before PCM conversion. A single sawtooth reached
**3.16547** with `CoeffRMS` and **1.11916** with `SignalRMS`. The largest chord
peak was **4.24313** for triangle with `CoeffRMS`.

![Float and WAV peaks, active and full-file RMS for C4](./wav-evidences/20261231-c4-levels.png)

### Scores and measurement windows

- [C4 fixture](../../docs/Score/test-score-c4.json) — one 10/4 measure, PPQ 480,
  120 BPM. MIDI 60 at `mf` (72/127) lasts 2,880 ticks (3 s), followed by a
  1,920-tick rest (2 s). The compiler emits just two events at frames 0 and
  144,000. The [offline test](./tests/SingleNoteLevels.cpp) explicitly renders
  240,000 frames (5 s) because the trailing rest emits no event. Release occupies
  the first 1.25 s of the rest. Active RMS covers frames [0, 204000), including
  release, and full RMS includes the remaining 36,000 silent frames. Each note
  in the [16-note melody](../../docs/Score/test-score-single-note.json) lasts
  only 0.5 s and ends during attack. The separate C4 fixture reaches sustain
  and releases in isolation without editing or extracting notes from the melody.
- [Chord fixture](../../docs/Score/test-score-chord.json) — the former
  `test-score.json` has the same Git blob (`be104e8`) as in `67e4e97`.
  The DSP, compiler, runtime, WAV writer and render settings match the
  [December 30 experiment](#harmonic-normalization-comparison--2026-12-30).
  We reused its 12 WAVs, charts and pre-clamp float measurements from WSL.
  Rereading the 444,000-frame WAVs on UCRT64 reproduced every peak and RMS
  to five decimal places. We did not rerender the chord or rerun its float pass.
- Both tests use 48 kHz stereo PCM16, four voices, instrument gain 1.0,
  master gain 0.2 for WAV and 1.0 for float, 16 harmonic slots (one for sine),
  aliasing disabled and `SignalRMS` target 1.0. The linear envelope has 1.25 s
  attack to 1.0, 1.25 s decay to 0.7, sustain setting 1.25 s and 1.25 s release.
  C4 holds 0.7 from 2.50 s until NoteOff at 3.00 s. The engine maximum is
  8,192 frames and both passes process blocks of up to 512 frames.

### C4 results and chord peak ratios

WAV levels use left-channel PCM divided by 32,767. Each C4 float pass uses
a fresh engine at gain 1.0. We read `AudioEngine::process` directly, check
both channels and count a frame once when `abs(left[i]) > 1.0f`. The final
column divides the archived chord float peak by the C4 float peak.

| Wave | Mode | WAV peak | Full RMS | Active RMS | Float peak | Over frames | Chord / C4 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Sine | SUM | 0.11335 | 0.047798 | 0.051845 | 0.56681 | 0 | 1.659 |
| Sine | CoeffRMS | 0.11335 | 0.047798 | 0.051845 | 0.56681 | 0 | 1.659 |
| Sine | SignalRMS | 0.16031 | 0.067602 | 0.073325 | 0.80159 | 0 | 1.659 |
| Triangle | SUM | 0.11335 | 0.040038 | 0.043427 | 0.56681 | 0 | 1.568 |
| Triangle | CoeffRMS | 0.54131 | 0.191228 | 0.207416 | 2.70661 | 70,934 | 1.568 |
| Triangle | SignalRMS | 0.19138 | 0.067602 | 0.073325 | 0.95693 | 0 | 1.568 |
| Square | SUM | 0.05194 | 0.025919 | 0.028113 | 0.25982 | 0 | 1.568 |
| Square | CoeffRMS | 0.38322 | 0.191227 | 0.207415 | 1.91618 | 108,494 | 1.568 |
| Square | SignalRMS | 0.13547 | 0.067601 | 0.073323 | 0.67747 | 0 | 1.568 |
| Sawtooth | SUM | 0.05890 | 0.017790 | 0.019296 | 0.29464 | 0 | 1.312 |
| Sawtooth | CoeffRMS | 0.63308 | 0.191228 | 0.207416 | 3.16547 | 69,163 | 1.312 |
| Sawtooth | SignalRMS | 0.22382 | 0.067602 | 0.073325 | 1.11916 | 807 | 1.312 |

**All 24 WAVs** have identical left and right samples, zero samples per
channel at the renderer rails (±32,767) or near them (absolute PCM ≥ 32,766),
and a final frame of (0, 0). The last nonzero C4 float sample is at index
203,998 in every case. The last nonzero PCM indices range from 203,885 to
203,992 for C4 and 443,917 to 443,995 for chords. PCM quantization turns
small release samples into zeros. The chord files end at the release boundary
without a separate silence window.

### Separating oscillator level from voice summation

- `SUM` bounds the individual oscillator peak. `CoeffRMS` normalizes the
  coefficient array, counting zero slots. With all harmonics below Nyquist,
  the theoretical signal RMS is √(N/2), or 2.828 for 16 slots and 0.707 for
  one slot. This explains the 9.03 dB difference from `SignalRMS` for the
  three nonsine waves. The two sine WAVs for `SUM` and `CoeffRMS` match byte for byte.
- `SignalRMS` targets oscillator RMS before velocity and ADSR. During the
  0.5 s C4 sustain window, the expected WAV RMS is 1 × (72/127) × 0.7 × 0.2
  ≈ 0.07937. We measured 0.07928–0.07940. The full chord RMS spans
  0.05959–0.06002, yet its float peaks span 1.06250–1.50017. Equal RMS
  allows different peak-to-RMS ratios.
- For a closer comparison, take the absolute WAV peak in frames [0, 24000)
  of each file. Both start with the same C4 at `mf`. Adding E4 and G4
  before the first NoteOff increases peak by **2.83× for sine, 2.52× for
  triangle, 2.78× for square and 2.24× for sawtooth** (rounded across modes).
  The full-score ratios in the table also reflect different pitches,
  velocities, envelopes, release overlap and voice stealing. Each triad lasts
  0.5 s and ends during attack. Full-file RMS alone cannot rank perceived loudness.
- At master gain 0.2, the largest WAV peaks leave **3.97 dB** of sample headroom
  for C4 and **1.43 dB** for chords. For the observed maximum, the unity-peak
  ceiling is about 1/4.24313 ≈ 0.2357. This ceiling depends on the score.
  Reserve mix headroom at the master and calibrate unusually hot presets at
  the instrument. No gain, normalization default or DSP behavior changed.

### Reproducing the C4 test on MSYS2 UCRT64

Run from the repository root with Node 24, GCC, CMake, Ninja and UCRT Python
with NumPy and Matplotlib. Use a fresh output directory for each run.
`DSP_PLAYGROUND` exposes the same instrument setter as the original comparison.
The chart command uses the existing PCM analyzer and keeps the old charts intact.

```bash
set -eo pipefail
b=build-win/levels-20261231
out=tmp/20261231-c4
test ! -e "$out" || { echo "Select a fresh WAV directory"; exit 1; }
mkdir -p "$b" tmp
node node_modules/typescript/bin/tsc --build
cmake -S packages/dsp-core -B "$b/release" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS=-DDSP_PLAYGROUND -DBUILD_TESTING=OFF
cmake --build "$b/release" -j 2
node apps/dsp-playground/script/emitPlaybackBuffer.mjs docs/Score/test-score-c4.json 48000 > "$b/c4.bin"
g++ -std=c++20 -O3 -DNDEBUG -DDSP_PLAYGROUND -Wall -Wextra \
  -Ipackages/dsp-core/include -Ipackages/playback-runtime/include -Iapps/wav-renderer/include \
  apps/wav-renderer/tests/SingleNoteLevels.cpp apps/wav-renderer/src/WavRenderer.cpp \
  "$b/release/libscore_audio_studio_dsp_core.a" \
  "$b/release/playback-runtime/libscore_audio_studio_playback_runtime.a" -o "$b/c4_levels.exe"
"$b/c4_levels.exe" "$b/c4.bin" "$out" | tee "$b/c4-float.csv"
PYTHON=python3 bash tools/normalization-analysis.sh --c4 "$out" "$b/c4-float.csv" "$b/c4.png"
```

If the original December 31 WAVs and `c4-float.csv` are already in
`tmp/20261231-c4`, redraw the chart without rendering audio.

```bash
mkdir -p build-win/levels-20261231
PYTHON=python3 bash tools/normalization-analysis.sh --c4 \
  tmp/20261231-c4 tmp/20261231-c4/c4-float.csv build-win/levels-20261231/c4.png
```

The original run used local commit `61e4ec4` plus the C4 fixture and test.
CTest initially passed 6/8 because two test emitters referenced the old score
path. Both now load `test-score-chord.json` directly. All 8 CTest cases passed
with assertions enabled and no temporary score copy. Vitest passed 301 tests.

## Harmonic normalization comparison — 2026-12-30

### Experiment summary

Each cell shows **RMS / absolute peak** for the exported WAV at **master gain 0.2**.
Read across a row to compare modes for one waveform, or down a column to see
how much the output level varies across waveforms.

| Waveform | SUM | CoeffRMS | SignalRMS |
| --- | ---: | ---: | ---: |
| Sine | 0.04231 / 0.18802 | 0.04231 / 0.18802 | 0.05984 / 0.26594 |
| Triangle | 0.03542 / 0.17771 | 0.16918 / 0.84860 | 0.05981 / 0.30003 |
| Square | 0.02284 / 0.08148 | 0.16856 / 0.60103 | 0.05959 / 0.21250 |
| Sawtooth | 0.01579 / 0.07727 | 0.16979 / 0.83044 | 0.06002 / 0.29359 |

`SignalRMS` held the mix RMS within **0.05959–0.06002**. For triangle, square
and sawtooth, `SUM` gave the lowest RMS and `CoeffRMS` the highest.
The largest difference was **20.6 dB** on sawtooth.

#### Render settings

| Parameter | Setting or result |
| --- | --- |
| Test score | [`docs/Score/test-score-chord.json`](../../docs/Score/test-score-chord.json) |
| WAV format | Stereo, 48 kHz, 16-bit PCM |
| Duration | 9.25 s (444,000 frames), including the 1.25 s release after the 8.00 s score |
| Voices | 4 |
| Harmonics | 16 requested, 1 for sine, Nyquist filtering enabled |
| Normalization modes | `SUM`, `CoeffRMS`, `SignalRMS` |
| SignalRMS target | 1.0 per oscillator |
| Instrument gain | 1.0 |
| Master gain | 0.2 for all 12 WAVs, with no per-file gain adjustment |
| ADSR | Linear attack to 1.0 in 1.25 s, decay to 0.7 in 1.25 s, sustain setting 1.25 s, release 1.25 s |
| Samples near the PCM rails | 0 per channel in all 12 WAVs (absolute PCM value ≥ 32,766) |
| Highest WAV peak | 0.84860 (Triangle, `CoeffRMS`), leaving 1.43 dB of sample headroom |
| Stereo output | Left and right samples are identical. The engine does not yet apply panning. |

At **master gain 1.0**, a separate floating-point pass exceeded `[-1, 1]`
in **7 of 12** waveform and mode combinations. The largest peak was **4.24313**
for triangle with `CoeffRMS`. A fixed gain of **0.2** preserved the differences
between modes without clipping the exported WAVs.

### Listen and compare

Select a mode name to open its WAV. Compare the files at a low, fixed volume.
The WAV columns use all 444,000 left-channel samples divided by 32,767.
The last two columns show the separate gain-1.0 pass before clamping and PCM conversion.

| Waveform | Mode (WAV) | WAV RMS | WAV peak | Float peak, gain 1.0 | Out-of-range frames, gain 1.0 |
| --- | --- | ---: | ---: | ---: | ---: |
| Sine | [SUM](./wav-evidences/20261230_SUM_Sine.wav) | 0.04231 | 0.18802 | 0.94026 | 0 |
| Sine | [CoeffRMS](./wav-evidences/20261230_CoeffRMS_Sine.wav) | 0.04231 | 0.18802 | 0.94026 | 0 |
| Sine | [SignalRMS](./wav-evidences/20261230_SignalRMS_Sine.wav) | 0.05984 | 0.26594 | 1.32973 | 1,006 |
| Triangle | [SUM](./wav-evidences/20261230_SUM_Triangle.wav) | 0.03542 | 0.17771 | 0.88859 | 0 |
| Triangle | [CoeffRMS](./wav-evidences/20261230_CoeffRMS_Triangle.wav) | 0.16918 | 0.84860 | 4.24313 | 100,394 |
| Triangle | [SignalRMS](./wav-evidences/20261230_SignalRMS_Triangle.wav) | 0.05981 | 0.30003 | 1.50017 | 1,059 |
| Square | [SUM](./wav-evidences/20261230_SUM_Square.wav) | 0.02284 | 0.08148 | 0.40749 | 0 |
| Square | [CoeffRMS](./wav-evidences/20261230_CoeffRMS_Square.wav) | 0.16856 | 0.60103 | 3.00521 | 89,342 |
| Square | [SignalRMS](./wav-evidences/20261230_SignalRMS_Square.wav) | 0.05959 | 0.21250 | 1.06250 | 103 |
| Sawtooth | [SUM](./wav-evidences/20261230_SUM_Sawtooth.wav) | 0.01579 | 0.07727 | 0.38650 | 0 |
| Sawtooth | [CoeffRMS](./wav-evidences/20261230_CoeffRMS_Sawtooth.wav) | 0.16979 | 0.83044 | 4.15235 | 100,003 |
| Sawtooth | [SignalRMS](./wav-evidences/20261230_SignalRMS_Sawtooth.wav) | 0.06002 | 0.29359 | 1.46808 | 999 |

### Observations

- **`SUM`** produced the lowest sawtooth output (RMS **0.01579**). With 16 coefficient slots, the sum-of-absolute-coefficients method can substantially reduce the final signal level.
- **`CoeffRMS`** produced the highest triangle peak (**0.84860** in the WAV at gain 0.2). For the nonsine waveforms it measured approximately **9.03 dB above `SignalRMS`** in RMS level under these conditions.
- **`SignalRMS`** kept the final-mix RMS between **0.05959 and 0.06002** across the four waveforms. Its **target RMS of 1.0 applies to each oscillator**, *before* ADSR, velocity, polyphonic summation, and master gain; the final-mix RMS is not targeted directly.
- The sawtooth `CoeffRMS` WAV is approximately **20.6 dB above `SUM`** in RMS. Compare the files at a **low, fixed playback volume**.
- **All 12 WAVs end at zero** according to the recorded measurements. At master gain 0.2, the highest WAV peak is **0.84860** (approximately **1.43 dB sample headroom**); no output samples were reported as clipped. The separate gain-1.0 measurements show that several modes *would* exceed `[-1, 1]` without gain reduction or output limiting.
- The `SUM` and `CoeffRMS` sine WAVs are **byte-identical** because sine uses one coefficient. `SignalRMS` raises the sine level by approximately **3.01 dB**.

See [harmonic normalization formulas and oscillator-level experiments](../../docs/Oscillator/README.md#harmonic-normalization). These measurements do **not** establish a universal best normalization mode.

### Reproducing the comparison

The offline runs used the WSL Ubuntu Release build of DSP Playground
(local commit `67e4e97`). Its playback compiler supplied the same score events to
`AudioEngine` for every run. The engine allowed blocks of up to 8,192 frames,
and `WavRenderer` wrote the mix in 512-frame blocks.

In DSP Playground, import the test score and apply the [render settings](#render-settings)
with **Set Instrument**. Click **Stop** if playback is running or paused.
Choose a mode under **Select Normalization Type**. The [selector](../dsp-playground/src/main.cpp)
applies the mode to all registered instruments. Export each WAV at master gain 0.2.

For the separate **master gain 1.0** pass, we started a fresh engine for each
waveform and mode, rewound the score and called `AudioEngine::process()` over
all 444,000 frames in blocks of 512 (96 in the last block). Before clamping
or PCM conversion, we verified that both channels matched and recorded the
largest absolute left-channel sample as the peak. We counted each frame once
if `std::abs(left[i]) > 1.0f`. Scaling the quantized gain-0.2 WAVs cannot
recover the exact counts.

## Earlier voice and release tests

These recordings were rendered on WSL Ubuntu in Release mode, at **48 kHz**, with an **8,192-frame engine maximum block size**, **512-frame offline blocks**, and **16 requested harmonics** (one for sine). The earlier **December 20** recordings end at the **8.00 s score boundary**; the **December 27** recordings include the additional **1.25 s release** and run **9.25 s**.

### `Sine Wave`

- [20261227_151001.wav](./wav-evidences/20261227_151001.wav) — **4 voices**, 9.25 s, release included.
- [20261220_213208.wav](./wav-evidences/20261220_213208.wav) — **4 voices**, 8.00 s.
- [20261220_215336.wav](./wav-evidences/20261220_215336.wav) — **8 voices**, 8.00 s.
- [20261220_221345.wav](./wav-evidences/20261220_221345.wav) — **12 voices**, 8.00 s.
- [20261220_222316.wav](./wav-evidences/20261220_222316.wav) — **16 voices**, 8.00 s.

### `Triangle Wave`

- [20261227_151004.wav](./wav-evidences/20261227_151004.wav) — **4 voices**, 9.25 s, release included.
- [20261220_213217.wav](./wav-evidences/20261220_213217.wav) — **4 voices**, 8.00 s.
- [20261220_215359.wav](./wav-evidences/20261220_215359.wav) — **8 voices**, 8.00 s.
- [20261220_221520.wav](./wav-evidences/20261220_221520.wav) — **12 voices**, 8.00 s.
- [20261220_222322.wav](./wav-evidences/20261220_222322.wav) — **16 voices**, 8.00 s.

### `Square Wave`

- [20261227_151008.wav](./wav-evidences/20261227_151008.wav) — **4 voices**, 9.25 s, release included.
- [20261220_213221.wav](./wav-evidences/20261220_213221.wav) — **4 voices**, 8.00 s.
- [20261220_215433.wav](./wav-evidences/20261220_215433.wav) — **8 voices**, 8.00 s.
- [20261220_221524.wav](./wav-evidences/20261220_221524.wav) — **12 voices**, 8.00 s.
- [20261220_222327.wav](./wav-evidences/20261220_222327.wav) — **16 voices**, 8.00 s.

### `Sawtooth Wave`

- [20261227_151012.wav](./wav-evidences/20261227_151012.wav) — **4 voices**, 9.25 s, release included.
- [20261220_213224.wav](./wav-evidences/20261220_213224.wav) — **4 voices**, 8.00 s.
- [20261220_215443.wav](./wav-evidences/20261220_215443.wav) — **8 voices**, 8.00 s.
- [20261220_221528.wav](./wav-evidences/20261220_221528.wav) — **12 voices**, 8.00 s.
- [20261220_222332.wav](./wav-evidences/20261220_222332.wav) — **16 voices**, 8.00 s.

### Voice stealing

A 5 ms fade-out reduced audible clicks during voice stealing, although some artifacts remain. The original four-voice sine test on December 26 measured a drop in the maximum sample jump at note boundaries from **0.4404 to 0.0190 (95.7%)**. The replacement December 27 render measured **0.0233** after changing how stolen voices are faded while replacement notes start immediately.

For the December 27 sine render, the sample peak was **0.9402** and full-file RMS **0.2116**. These measurements describe the **earlier voice-stealing comparison**, not the December 30 normalization comparison at master gain 0.2.

See the [PCM measurements](./wav-evidences/sine-analysis.md) and [waveform comparison](./wav-evidences/sine-analysis.png). A lower boundary jump does not, by itself, prove that every audible click has been eliminated or that NoteOn timing is sample-accurate.

### PCM analysis

Run the following commands from the repository root.

```bash
pip install -r tools/requirements.txt

bash tools/sine-analysis.sh
bash tools/normalization-analysis.sh
```

For individual WAV analysis:

```bash
python3 tools/visualize_pcm_waveform.py --help
```