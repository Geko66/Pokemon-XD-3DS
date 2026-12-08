#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 XD-3DS contributors
# check_dco.sh — Check that each commit in the range has a DCO sign-off
# ("Signed-off-by: Name <email>") matching its author, subject to the historical
# exception documented in CONTRIBUTING.md.
#
# Usage:
#   bash tools/check_dco.sh <base>..<head>     # e.g. origin/main..HEAD
#
# Exit code 0 = no violations, 1 = missing or mismatched sign-off,
# 2 = invalid usage or range. GitHub Actions also receives error annotations.
#
# Note: commit 920e2db (M0) predates the adoption of the DCO and is unsigned;
# history is not rewritten. This check is meant for new contributions.
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "usage: $0 <base>..<head>" >&2
    exit 2
fi
range="$1"
base="${range%%..*}"
head="${range#*..}"
if [[ "$range" != *..* || "$range" == *...* || -z "$base" || -z "$head" || "$head" == *..* ]] ||
    ! base_commit="$(git rev-parse --verify --quiet --end-of-options "$base^{commit}")" ||
    ! head_commit="$(git rev-parse --verify --quiet --end-of-options "$head^{commit}")" ||
    ! commits="$(git rev-list "$base_commit..$head_commit" --)"; then
    echo "ERROR: invalid DCO commit range: $range (expected <base>..<head>)" >&2
    exit 2
fi

github_initial_commit=b54359a54c4b4faab36d5a962864b7c2720836ea
signed=0
exceptions=0
failures=0
count=0
while IFS= read -r sha; do
    [[ -z "$sha" ]] && continue
    count=$((count + 1))
    if [[ "$sha" == "$github_initial_commit" ]]; then
        exceptions=$((exceptions + 1))
        echo "HISTORICAL EXCEPTION (unsigned): $sha"
        continue
    fi
    author_email="$(git log -1 --format='%ae' "$sha")"
    subject="$(git log -1 --format='%s' "$sha")"
    signoffs="$(git log -1 --format='%(trailers:key=Signed-off-by,valueonly)' "$sha" | sed '/^[[:space:]]*$/d')"

    if [[ -z "$signoffs" ]]; then
        failures=$((failures + 1))
        echo "MISSING sign-off: ${sha:0:10} $subject"
        [[ "${GITHUB_ACTIONS:-}" == "true" ]] && \
            echo "::error::Commit ${sha:0:10} has no 'Signed-off-by:' line (see CONTRIBUTING.md)."
        continue
    fi
    # Case-insensitive substring match done in bash (no grep: portable to Git Bash).
    if [[ "${signoffs,,}" != *"<${author_email,,}>"* ]]; then
        failures=$((failures + 1))
        echo "MISMATCH: ${sha:0:10} $subject (no sign-off matches the author email)"
        [[ "${GITHUB_ACTIONS:-}" == "true" ]] && \
            echo "::error::Commit ${sha:0:10}: no Signed-off-by matches the commit author email."
        continue
    fi
    signed=$((signed + 1))
    echo "ok: ${sha:0:10} $subject"
done <<< "$commits"

summary="$count commit(s) checked, $signed signed off, $exceptions historical exception(s), $failures violation(s)."
if [[ $failures -gt 0 ]]; then
    echo "FAILED: $summary"
    exit 1
fi
echo "OK: $summary"
