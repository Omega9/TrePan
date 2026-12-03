#!/usr/bin/env bash
# Build TrePan (VST3 + Standalone) on Linux / macOS.
set -euo pipefail
cd "$(dirname "$0")/.."

BUILD_DIR="${BUILD_DIR:-build}"
CONFIG="${CONFIG:-Release}"

cmake -S . -B "$BUILD_DIR" -G "${GENERATOR:-Ninja}" -DCMAKE_BUILD_TYPE="$CONFIG"
cmake --build "$BUILD_DIR" --config "$CONFIG" -j

echo
echo "Done:"
echo "  VST3:        $BUILD_DIR/TrePan_artefacts/$CONFIG/VST3/TrePan.vst3"
echo "  Standalone:  $BUILD_DIR/TrePan_artefacts/$CONFIG/Standalone/TrePan"
echo "  VST3 is also copied into the user VST3 folder (~/.vst3 etc.)."
