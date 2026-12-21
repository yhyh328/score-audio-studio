#!/usr/bin/env bash
set -euo pipefail

python \
    tools/visualize_pcm_waveform.py \
    apps/wav-renderer/wav-evidences/20261220_213208.wav \
    apps/wav-renderer/wav-evidences/20261220_215336.wav \
    apps/wav-renderer/wav-evidences/20261220_221345.wav \
    apps/wav-renderer/wav-evidences/20261220_222316.wav \
    --voices 4,8,12,16 \
    --chart apps/wav-renderer/wav-evidences/sine-analysis.png \
    --chart-title "Sine wave PCM analysis" \
    --save apps/wav-renderer/wav-evidences/sine-analysis.md
