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
repo="https://github.com/${GITHUB_REPOSITORY:-rrnovaesjr/SuperEqonomize}"
git log --no-merges --format='%H %h %s' "$base..$2" -- . ':(exclude)VERSION' |
awk -v repo="$repo" '
BEGIN {
    title[1] = "Breaking changes"
    title[2] = "Features"
    title[3] = "Bug fixes"
    title[4] = "Performance"
    title[5] = "Documentation"
    title[6] = "Maintenance"
    title[7] = "Other"
    group["feat"] = 2
    group["fix"] = 3
    group["perf"] = 4
    group["docs"] = 5
    split("build chore ci refactor style test", maintenance)
    for (i in maintenance) group[maintenance[i]] = 6
}
{
    hash = $1
    short = $2
    sub(/^[^ ]+ [^ ]+ /, "")
    section = 7
    if (match($0, /^[a-z]+(\([^)]+\))?!?: /) && length($0) > RLENGTH) {
        prefix = substr($0, 1, RLENGTH - 2)
        description = substr($0, RLENGTH + 1)
        type = prefix
        sub(/[(!].*$/, "", type)
        if (type in group) {
            section = sub(/!$/, "", prefix) ? 1 : group[type]
            scope = substr(prefix, length(type) + 2)
            sub(/\)$/, "", scope)
            $0 = (scope ? "**" scope "**: " : "") description
        }
    }
    entries[section] = entries[section] "- " $0 " ([" short "](" repo "/commit/" hash "))\n"
}
END {
    for (i = 1; i <= 7; i++) {
        if (!(i in entries)) continue
        printf "%s## %s\n\n%s", separator, title[i], entries[i]
        separator = "\n"
    }
}'
if [[ -n ${3:-} ]]; then
    printf '\n[Full changelog](%s/compare/%s...%s)\n' "$repo" "$3" "$1"
fi
