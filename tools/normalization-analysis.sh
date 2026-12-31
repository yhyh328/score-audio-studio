#!/usr/bin/env bash
set -euo pipefail

usage() {
    echo "Usage: bash tools/normalization-analysis.sh [WAV_DIR [CHART_DIR]]"
    echo "       bash tools/normalization-analysis.sh --c4 WAV_DIR FLOAT_CSV CHART_PNG"
    echo "Default: read the 12 reference WAVs and refresh the four charts beside them."
    exit "$1"
}

case ${1:-} in
    --help|-h) usage 0 ;;
    --c4) (( $# == 4 )) || usage 2 ;;
    *) (( $# <= 2 )) || usage 2 ;;
esac

root=$(cd "$(dirname "$0")/.." && pwd)
python=python3
if [[ -x $root/.venv/bin/python ]]; then
    python="$root/.venv/bin/python"
elif ! command -v python3 >/dev/null; then
    python=python
fi
export MPLBACKEND=Agg

if [[ ${1:-} == --c4 ]]; then
    PYTHONPATH="$root/tools" "${PYTHON:-$python}" -B - "$2" "$3" "$4" <<'PY'
import csv, sys, wave
from pathlib import Path
import matplotlib.pyplot as plt
import numpy as np
from visualize_pcm_waveform import analyze

directory, probe, chart = map(Path, sys.argv[1:])
with probe.open(newline="") as f:
    readings = {(r["wave"], r["mode"]): r for r in csv.DictReader(f)}
waves = ["Sine", "Triangle", "Square", "Sawtooth"]
modes = ["SUM", "CoeffRMS", "SignalRMS"]
levels = []
print("wave,mode,wav_peak,rms_active,rms_full,float_peak,over_frames,rails,near_rails,last_pcm")
for name in waves:
    for mode in modes:
        path = directory / f"{mode}_{name}.wav"
        row = analyze(path, 0.5, 0)
        if not row["stereo_same"] or row["rate"] != 48000 or row["seconds"] != 5:
            raise ValueError(f"Expected matching stereo channels, 5 s at 48 kHz: {path}")
        with wave.open(str(path), "rb") as wav:
            left = np.frombuffer(wav.readframes(wav.getnframes()), dtype="<i2")[::2]
        # NoteOff at 3 s. The last 0.75 s must be silent after the 1.25 s release.
        if not left[144000:204000].any() or left[203999:].any():
            raise ValueError(f"Missing release or nonzero tail: {path}")
        rails = np.count_nonzero((left <= -32767) | (left >= 32767))
        active = np.sqrt(np.mean((left[:204000] / 32767.0) ** 2))
        r = readings[name, mode]
        peak = float(r["float_peak"])
        levels.append((peak, row["peak"], active, row["rms"]))
        print(name, mode, row["peak"], active, row["rms"], peak, r["over_frames"],
              rails, row["rail_count"], left[-1], sep=",")

fig, axes = plt.subplots(2, 2, figsize=(13, 8), sharey=True)
fig.subplots_adjust(left=.10, right=.97, top=.83, bottom=.08, wspace=.25, hspace=.38)
fig.suptitle("C4 (mf)  /  Harmonic normalization at 48 kHz", fontsize=18, weight="bold", y=.98)
titles = ["Float peak   /   Master 1.0", "WAV peak   /   Master 0.2",
          "WAV RMS   /   Active incl. release  (0–4.25 s)", "WAV RMS   /   Full file  (0–5 s)"]
data = np.array(levels).reshape(4, 3, 4)
for k, ax in enumerate(axes.flat):
    for i, (mode, color) in enumerate(zip(modes, ("#3566A4", "#BD5119", "#008375"))):
        bars = ax.barh(np.arange(4) + (i-1)*.24, data[:, i, k], .21, color=color, label=mode)
        ax.bar_label(bars, fmt="%.4f", padding=4, fontsize=9,
                     bbox=dict(facecolor="white", edgecolor="none", pad=.2))
    ax.set(title=titles[k], yticks=range(4), yticklabels=waves, ylim=(3.55, -.55),
           xlim=(0, [4, .8, .26, .26][k]), xlabel="Amplitude / full scale")
    ax.set_axisbelow(True)
    ax.grid(axis="x", alpha=.23)
    ax.spines[["top", "right", "left"]].set_visible(False)
    ax.tick_params(axis="y", length=0, pad=8, labelleft=True)
axes[0, 0].axvline(1, color="#802D45", ls="--", lw=1.3, label="PCM clamp threshold (1.0)")
fig.legend(*axes[0, 0].get_legend_handles_labels(), loc="upper center",
           bbox_to_anchor=(.5, .94), ncol=4, frameon=False)
fig.savefig(chart, dpi=150)
PY
    exit 0
fi

wav_dir=${1:-"$root/apps/wav-renderer/wav-evidences"}
chart_dir=${2:-"$wav_dir"}
waves=(Sine Triangle Square Sawtooth)
modes=(SUM CoeffRMS SignalRMS)
# Check the complete set before replacing any chart.
for wave in "${waves[@]}"; do
    for mode in "${modes[@]}"; do
        path="$wav_dir/20261230_${mode}_${wave}.wav"
        if [[ ! -f $path ]]; then
            echo "Missing WAV: $path" >&2
            exit 1
        fi
    done
done

for wave in "${waves[@]}"; do
    files=()
    for mode in "${modes[@]}"; do
        files+=("$wav_dir/20261230_${mode}_${wave}.wav")
    done
    printf '## %s\n\n' "$wave"
    "$python" -B "$root/tools/visualize_pcm_waveform.py" "${files[@]}" \
        --labels SUM,CoeffRMS,SignalRMS \
        --chart-title "$wave - Normalization Comparison" \
        --chart "$chart_dir/normalization-${wave,,}.png"
    printf '\n'
done
