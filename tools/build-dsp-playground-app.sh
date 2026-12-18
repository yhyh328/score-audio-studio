#!/usr/bin/env bash
set -euo pipefail

if [[ "$(git config --bool core.symlinks)" == "false" ]]; then
  echo "core.symlinks is false. Enabling symbolic links..."
  git config core.symlinks true
  git restore --source=HEAD --worktree -- \
      apps/dsp-playground/config/json-music-scores \
      apps/dsp-playground/config/instrument-presets
fi

build_type="${DSP_PLAYGROUND_BUILD_TYPE:-Release}"

if [[ "${MSYSTEM:-}" == "UCRT64" ]]; then
  build_dir="build-win/dsp-playground"
  default_benchmark="OFF"
else
  build_dir="build/dsp-playground"
  default_benchmark="ON"
fi

enable_benchmark="${DSP_PLAYGROUND_ENABLE_BENCHMARK:-$default_benchmark}"

cmake \
    -S apps/dsp-playground \
    -B "$build_dir" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE="$build_type" \
    -DBUILD_DSP_PLAYGROUND_BENCHMARK="$enable_benchmark"

cmake \
    --build "$build_dir" \
    --target dsp_playground
    