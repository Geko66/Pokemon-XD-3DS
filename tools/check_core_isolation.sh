#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 XD-3DS contributors
# check_core_isolation.sh — Enforce the layering rule of CLAUDE.md §4:
# platform-independent code must not include libctru / citro3d / citro2d headers.
#
# Checked (must be platform-free):
#   source/core/            portable core
#   source/main.c           subsystem wiring
#   source/platform/*.h     platform INTERFACES (implementations live in platform/3ds/)
#   tests/                  host tests
#
# Allowed to use libctru/citro3d: source/platform/3ds/ only.
#
# Exit code 0 = clean, 1 = violation found. On GitHub Actions each violation is
# also emitted as an error annotation (file + line).
set -euo pipefail

cd "$(dirname "$0")/.."

# Headers that belong to the 3DS platform layer only.
FORBIDDEN='^[[:space:]]*#[[:space:]]*include[[:space:]]*[<"](3ds\.h|3ds/|citro3d\.h|citro2d\.h|c3d/|c2d/|tex3ds\.h)'

CHECK_PATHS=(source/core source/main.c tests)
for header in source/platform/*.h; do
    CHECK_PATHS+=("$header")
done

violations=0
while IFS= read -r match; do
    [[ -z "$match" ]] && continue
    file="${match%%:*}"
    rest="${match#*:}"
    line="${rest%%:*}"
    text="${rest#*:}"
    violations=$((violations + 1))
    echo "VIOLATION: $file:$line: $text"
    if [[ "${GITHUB_ACTIONS:-}" == "true" ]]; then
        echo "::error file=$file,line=$line::Platform header included outside source/platform/3ds: $text"
    fi
done < <(grep -rnE "$FORBIDDEN" "${CHECK_PATHS[@]}" --include='*.c' --include='*.h' --include='*.cpp' --include='*.hpp' || true)

# Sanity check: the 3DS layer must exist and actually use libctru, otherwise
# the rule above would pass vacuously after a refactor.
if ! grep -rqE "$FORBIDDEN" source/platform/3ds; then
    echo "ERROR: no libctru/citro3d include found in source/platform/3ds (layout changed?)"
    [[ "${GITHUB_ACTIONS:-}" == "true" ]] && echo "::error::source/platform/3ds no longer includes libctru/citro3d; update check_core_isolation.sh"
    exit 1
fi

if [[ $violations -gt 0 ]]; then
    echo "FAILED: $violations platform include(s) outside source/platform/3ds."
    exit 1
fi

echo "OK: core, main.c, platform interfaces and tests are free of libctru/citro3d headers."
