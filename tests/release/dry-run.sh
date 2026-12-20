#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp -r scripts "$tmp/"
cd "$tmp"
unset GITHUB_WORKSPACE GIT_DIR GIT_WORK_TREE
git init -q -b master
git init -q --bare remote.git
git remote add origin "$tmp/remote.git"
git config commit.gpgsign false
git config tag.gpgsign false
git config user.name Tester
git config user.email test@example.org
export GITHUB_REF=refs/heads/master GITHUB_REPOSITORY=test/repo GITHUB_OUTPUT=$tmp/output
export BRANCH='' GITHUB_SHA SOURCE VERSION PREVIOUS
gh() {
    case "$1 $2" in
        'api '*) if [[ $* == *length ]]; then echo 0; else cat releases; fi ;;
        'release view') [[ -f "draft-$3" ]] && cat "draft-$3" ;;
        'release create') echo true > "draft-$3" ;;
        'release upload') [[ ! -f interrupt ]] ;;
        'release edit') echo false > "draft-$3"; echo "$3" >> releases ;;
        'pr list') cat reviews ;;
        'pr create') echo "$*" >> reviews ;;
        *) exit 2 ;;
    esac
}
export -f gh
touch releases reviews
plan() {
    GITHUB_SHA=$(git rev-parse origin/master)
    : > output
    scripts/release.sh plan
    SOURCE=$(sed -n 's/^source=//p' output)
    VERSION=$(sed -n 's/^version=//p' output)
    PREVIOUS=$(sed -n 's/^previous=//p' output)
    [[ $VERSION == "$1" ]]
    mkdir -p artifacts
    (cd artifacts; file="supereqonomize-${VERSION}-linux-x86_64.tar.gz"; echo package > "$file"; sha256sum "$file" > "$file.sha256")
}
publish() {
    scripts/release.sh publish
    git reset --hard -q HEAD
    [[ $(git show "v$VERSION:VERSION") == "$VERSION" ]]
    [[ $(git cat-file -t "v$VERSION") == tag ]]
    git cat-file tag "v$VERSION" | sed '1,/^$/d' | cmp - notes.md
}
echo upstream > data
git add data
git commit -qm "Inherited upstream change"
git rev-parse HEAD > scripts/fork-base
echo 0.1.0-SNAPSHOT > VERSION
echo original > data
git add scripts VERSION data
git commit -qm Initial
for subject in \
    'feat(manual): Show version' 'fix: Open manual' 'custom: Legacy change' \
    'feat(api)!: Remove old API' 'fix(ui): Align heading' 'ci: Test releases' \
    'docs: Explain imports' 'perf: Speed up imports'; do
    echo "$subject" >> history
    git add history
    git commit -qm "$subject"
done
git push -q origin master
plan 0.1.0
touch interrupt
if scripts/release.sh publish; then exit 1; fi
first=$(git rev-parse v0.1.0)
rm interrupt
publish
[[ $(git rev-parse v0.1.0) == "$first" ]]
sed -E 's/ \(\[.*$//' notes.md > summary
diff -u - summary <<'EOF'
SuperEqonomize v0.1.0

## Breaking changes

- **api**: Remove old API

## Features

- **manual**: Show version

## Bug fixes

- **ui**: Align heading
- Open manual

## Performance

- Speed up imports

## Documentation

- Explain imports

## Maintenance

- Test releases

## Other

- custom: Legacy change
- Initial
EOF
grep -Fq "https://github.com/test/repo/commit/$(git rev-parse master)" notes.md
if grep -q 'Inherited upstream change' notes.md; then exit 1; fi
echo 0.2.0-SNAPSHOT > VERSION
git commit -qam Snapshot
git push -q origin master
BRANCH=fix
git switch -qc fix v0.1.0
echo fixed > data
git commit -qam Fix
git push -q origin fix
plan 0.1.1
publish
grep -q '^- Fix (' notes.md
if sed -E 's/ \(\[.*$//' notes.md > summary
diff -u - summary <<'EOF'
SuperEqonomize v0.1.0

## Breaking changes

- **api**: Remove old API

## Features

- **manual**: Show version

## Bug fixes

- **ui**: Align heading
- Open manual

## Performance

- Speed up imports

## Documentation

- Explain imports

## Maintenance

- Test releases

## Other

- custom: Legacy change
- Initial
EOF
grep -Fq "https://github.com/test/repo/commit/$(git rev-parse master)" notes.md; then exit 1; fi
scripts/release.sh integrate
scripts/release.sh integrate
[[ $(git log -1 --format=%s origin/master) == "Merge hotfix v0.1.1 [skip ci]" ]]
[[ $(git show origin/master:data) == fixed && $(git show origin/master:VERSION) == 0.2.0-SNAPSHOT ]]
echo development > data
git commit -qam Development
git push -q origin HEAD:master
BRANCH=second
git switch -qc second v0.1.1
echo conflicting > data
git commit -qam Conflict
git push -q origin second
plan 0.1.2
publish
scripts/release.sh integrate
[[ $(git show origin/master:data) == development ]]
grep -q review/hotfix-v0.1.2 reviews
echo 'Release, retry, hotfix and conflict checks passed.'
