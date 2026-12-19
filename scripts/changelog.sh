#!/usr/bin/env bash
set -euo pipefail
# Use the same Markdown for the annotated tag and GitHub release.
printf 'SuperEqonomize %s\n\n' "$1"
range=$2
if [[ -n ${3:-} ]]; then range="$3..$2"; fi
git log --no-merges --format='- %s (%h)' "$range" -- . ':(exclude)VERSION'
