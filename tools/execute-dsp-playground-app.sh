#!/usr/bin/env bash
set -euo pipefail

if [[ "${MSYSTEM:-}" == "UCRT64" ]]; then
  ./build-win/dsp-playground/dsp_playground.exe
else
  ./build/dsp-playground/dsp_playground
fi
