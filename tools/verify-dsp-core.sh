#!/usr/bin/env bash
set -euo pipefail

if [[ "${MSYSTEM:-}" == "UCRT64" ]]; then
  cmake \
    -S packages/dsp-core \
    -B build-win/dsp-core \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g" \
    -DBUILD_TESTING=ON

  cmake \
    --build build-win/dsp-core
  
  ctest \
    --test-dir build-win/dsp-core \
    --output-on-failure

else
  cmake \
    -S packages/dsp-core \
    -B build/dsp-core \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug

  cmake \
    --build build/dsp-core \
    --clean-first

  ctest \
    --test-dir build/dsp-core \
    --output-on-failure

fi
