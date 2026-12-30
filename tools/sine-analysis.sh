#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
python=python3
if [[ -x .venv/bin/python ]]; then
    python=.venv/bin/python
elif ! command -v python3 >/dev/null; then
    python=python
fi
export MPLBACKEND=Agg
dir=apps/wav-renderer/wav-evidences

# Keep the original voice-count series, including the 9.25 s release render.
history=$("$python" -B tools/visualize_pcm_waveform.py \
    "$dir/20261220_213208.wav" \
    "$dir/20261220_215336.wav" \
    "$dir/20261220_221345.wav" \
    "$dir/20261220_222316.wav" \
    "$dir/20261227_151001.wav" \
    --voices 4,8,12,16,4 \
    --chart "$dir/sine-analysis.png" \
    --chart-title "Sine wave PCM analysis")

# Use the same plotter with normalization modes as the x-axis labels.
normalization=$(PYTHONPATH=tools "$python" -B - "$dir" <<'PY'
import sys
from math import log10
from pathlib import Path
from visualize_pcm_waveform import analyze, save_analysis_chart

directory = Path(sys.argv[1])
modes = ["SUM", "CoeffRMS", "SignalRMS"]
rows = [analyze(directory / f"20261230_{mode}_Sine.wav", 0.5, 0) for mode in modes]
save_analysis_chart(rows, modes, directory / "normalization-sine.png",
                    "Sine - Normalization Comparison", "Normalization mode")

print("| Mode | WAV | Peak | RMS | Boundary max delta | Global max delta | Rail samples | Tail RMS (100 ms) |")
print("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |")
for mode, row in zip(modes, rows):
    print(f"| {mode} | [{row['file']}](./{row['file']}) | {row['peak']:.5f} | "
          f"{row['rms']:.5f} | {row['boundary_jump']:.5f} | {row['global_jump']:.5f} | "
          f"{row['rail_count']} ({row['rail_pct']:.3f}%) | {row['tail_rms']:.5f} |")
print()
if rows[0]["sha256"] == rows[1]["sha256"]:
    print("The SUM and CoeffRMS sine files are byte-for-byte identical.")
delta = 20 * log10(rows[2]["rms"] / rows[0]["rms"])
print(f"SignalRMS raises the measured mix RMS by {delta:.2f} dB relative to SUM.")
if not any(row["rail_count"] for row in rows):
    print("All three rail counts are zero, so the lower-right panel has no visible bars.")
PY
)

cat <<EOF | tee "$dir/sine-analysis.md"
# Sine wave PCM analysis

## Earlier voice and release tests

The last point is the four-voice render with the full 1.25 s release.

![Sine wave PCM analysis by voice count](./sine-analysis.png)

$history

## Normalization with four voices

The [December 30 renders](../wav-renderer-status.md) use master gain 0.2
and run for 9.25 s at 48 kHz. Compare these three files at the same volume.
The earlier voice tests used a different master gain.

![Sine wave PCM analysis by normalization mode](./normalization-sine.png)

$normalization
EOF
