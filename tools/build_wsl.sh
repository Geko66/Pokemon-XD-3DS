#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 XD-3DS contributors
# build_wsl.sh — Build the 3DS prototype and run host tests inside Linux/WSL.
#
# Usage (from Windows PowerShell):
#   wsl -d Ubuntu -- bash tools/build_wsl.sh            # build .3dsx + run tests
#   wsl -d Ubuntu -- bash tools/build_wsl.sh clean      # clean build outputs
#
# Requires devkitPro (devkitARM, libctru, citro3d, picasso, 3dstools) installed
# at /opt/devkitpro, and a host C compiler for the unit tests.
set -euo pipefail

export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
export DEVKITARM="${DEVKITARM:-$DEVKITPRO/devkitARM}"
export PATH="$DEVKITPRO/tools/bin:$DEVKITARM/bin:$PATH"

cd "$(dirname "$0")/.."

if [[ "${1:-}" == "clean" ]]; then
    make clean
    make -C tests clean
    exit 0
fi

echo "== toolchain =="
arm-none-eabi-gcc --version | head -n 1
echo
echo "== 3DS build =="
make -j"$(nproc)"
echo
echo "== host unit tests =="
make -C tests
