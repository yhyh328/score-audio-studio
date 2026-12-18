#!/usr/bin/env bash
set -euo pipefail

# Run from the repository root.
cd "$(dirname "$0")/.."

# Verify MSYS2 UCRT64 environment.
if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
    echo "Error: This script requires MSYS2 UCRT64." >&2
    exit 1
fi

# ============================================================
# 1. TypeScript
# ============================================================

echo "=== Verify TypeScript ==="

npm ci
npm run typecheck
npm test
npm run build

# ============================================================
# 2. Playback Runtime
# ============================================================

echo "=== Verify Playback Runtime ==="

cmake \
    -S packages/playback-runtime \
    -B build-win/ci-playback-runtime \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g" \
    -DBUILD_TESTING=ON

cmake \
    --build build-win/ci-playback-runtime

ctest \
    --test-dir build-win/ci-playback-runtime \
    --output-on-failure

# ============================================================
# 3. DSP Core
# ============================================================

echo "=== Verify DSP Core ==="

cmake \
    -S packages/dsp-core \
    -B build-win/ci-dsp-core \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g" \
    -DBUILD_TESTING=ON

cmake \
    --build build-win/ci-dsp-core

ctest \
    --test-dir build-win/ci-dsp-core \
    --output-on-failure

# ============================================================
# 4. PortAudio Player
# ============================================================

echo "=== Build PortAudio Player ==="

cmake \
    -S apps/portaudio-player \
    -B build-win/ci-portaudio-player \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release

cmake \
    --build build-win/ci-portaudio-player

# ============================================================
# 5. DSP Playground
# ============================================================

echo "=== Build DSP Playground ==="

cmake \
    -S apps/dsp-playground \
    -B build-win/ci-dsp-playground \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_DSP_PLAYGROUND_BENCHMARK=OFF

cmake \
    --build build-win/ci-dsp-playground

echo "=== Windows verification completed successfully ==="

