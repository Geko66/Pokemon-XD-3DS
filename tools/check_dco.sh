#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 XD-3DS contributors
# check_dco.sh — Verify that every non-merge commit in a range carries a DCO
# sign-off ("Signed-off-by: Name <email>") whose email matches the commit author.
#
# Usage:
#   bash tools/check_dco.sh <base>..<head>     # e.g. origin/main..HEAD
#
# Exit code 0 = all commits signed off, 1 = at least one missing/mismatched,
# 2 = usage error. On GitHub Actions failures are also emitted as annotations.
#
# Note: commit 920e2db (M0) predates the adoption of the DCO and is unsigned;
# history is not rewritten. This check is meant for new contributions.
set -euo pipefail

if [[ $# -ne 1 || "$1" != *..* ]]; then
    echo "usage: $0 <base>..<head>" >&2
    exit 2
fi
range="$1"

failures=0
count=0
while IFS= read -r sha; do
    [[ -z "$sha" ]] && continue
    count=$((count + 1))
    author_email="$(git log -1 --format='%ae' "$sha")"
    subject="$(git log -1 --format='%s' "$sha")"
    signoffs="$(git log -1 --format='%(trailers:key=Signed-off-by,valueonly)' "$sha" | sed '/^[[:space:]]*$/d')"

    if [[ -z "$signoffs" ]]; then
        failures=$((failures + 1))
        echo "MISSING sign-off: ${sha:0:10} $subject"
        [[ "${GITHUB_ACTIONS:-}" == "true" ]] && \
            echo "::error::Commit ${sha:0:10} has no 'Signed-off-by:' line. Amend with: git commit --amend -s (see CONTRIBUTING.md)"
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
    echo "ok: ${sha:0:10} $subject"
done < <(git rev-list --no-merges "$range")

if [[ $count -eq 0 ]]; then
    echo "No commits to check in $range."
    exit 0
fi
if [[ $failures -gt 0 ]]; then
    echo "FAILED: $failures of $count commit(s) without a valid DCO sign-off."
    exit 1
fi
echo "OK: $count commit(s) signed off."
