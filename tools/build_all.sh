#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

echo "=== Windows Simulator (CMake) ==="
cmake -B build-win
cmake --build build-win --config Debug

echo "=== Unit test ==="
ctest --test-dir build-win -C Debug --output-on-failure

if [[ -n "${IDF_PATH:-}" ]]; then
  echo "=== ESP32-P4 Firmware ==="
  # shellcheck disable=SC1091
  source "$IDF_PATH/export.sh"
  idf.py set-target esp32p4
  idf.py build
else
  echo "IDF_PATH not set — skipping ESP32 build (CI sets this)."
fi

echo "Build checks passed."
