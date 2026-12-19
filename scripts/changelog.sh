#!/usr/bin/env bash
set -euo pipefail
# Use the same Markdown for the annotated tag and GitHub release.
printf 'SuperEqonomize %s\n\n' "$1"
base=${3:-}
if [[ -z $base ]]; then
    # The first release starts after the last commit inherited from Eqonomize.
    base=$(cat "$(dirname "$0")/fork-base")
    if ! git merge-base --is-ancestor "$base" "$2"; then
        echo "Cannot verify the fork point. Check scripts/fork-base and fetch full history." >&2
        exit 1
    fi
fi
git log --no-merges --format='- %s (%h)' "$base..$2" -- . ':(exclude)VERSION'
