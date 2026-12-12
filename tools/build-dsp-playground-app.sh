#!/usr/bin/env bash
set -euo pipefail

build_type="${DSP_PLAYGROUND_BUILD_TYPE:-Release}"
enable_benchmark="${DSP_PLAYGROUND_ENABLE_BENCHMARK:-ON}"

cmake \
  -S apps/dsp-playground \
  -B build/dsp-playground \
  -G Ninja \
  -DCMAKE_BUILD_TYPE="${build_type}" \
  -DBUILD_DSP_PLAYGROUND_BENCHMARK="${enable_benchmark}"

cmake \
  --build build/dsp-playground \
  --target dsp_playground