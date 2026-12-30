#!/usr/bin/env bash
set -euo pipefail

if (( $# > 2 )) || [[ ${1:-} == --help || ${1:-} == -h ]]; then
    echo "Usage: bash tools/normalization-analysis.sh [WAV_DIR [CHART_DIR]]"
    echo "Default: read the 12 reference WAVs and refresh the four charts beside them."
    if (( $# > 2 )); then exit 2; fi
    exit 0
fi

root=$(cd "$(dirname "$0")/.." && pwd)
wav_dir=${1:-"$root/apps/wav-renderer/wav-evidences"}
chart_dir=${2:-"$wav_dir"}
python=python3
if [[ -x $root/.venv/bin/python ]]; then
    python="$root/.venv/bin/python"
elif ! command -v python3 >/dev/null; then
    python=python
fi
export MPLBACKEND=Agg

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
