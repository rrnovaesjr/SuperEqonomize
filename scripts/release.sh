#!/usr/bin/env bash
set -euo pipefail

fail() { echo "$*" >&2; exit 1; }
stable='^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$'

plan() {
    [[ $GITHUB_REF == refs/heads/master ]] || fail "Dispatch from master"
    [[ $(git rev-parse origin/master) == "$GITHUB_SHA" ]] || fail "Master moved"
    releases=$(gh api --paginate "repos/$GITHUB_REPOSITORY/releases" \
        --jq '.[] | select(.draft == false and .prerelease == false) | .tag_name')
    latest=$(printf '%s\n' "$releases" | sed -nE '/^v[0-9]+[.][0-9]+[.][0-9]+$/p' | sort -V | tail -1)
    if [[ -n $latest ]]; then
        [[ ${latest#v} =~ $stable ]] || fail "Invalid previous version"
    fi
    snapshot=$(git show "$GITHUB_SHA:VERSION")
    [[ $snapshot == *-SNAPSHOT && ${snapshot%-SNAPSHOT} =~ $stable ]] || fail "Master must be a snapshot"
    source=$GITHUB_SHA
    version=${snapshot%-SNAPSHOT}
    if [[ -n $BRANCH ]]; then
        git check-ref-format "refs/heads/$BRANCH"
        [[ $BRANCH != master && -n $latest ]] || fail "Supply a hotfix branch from a stable release"
        source=$(git rev-parse --verify "refs/remotes/origin/$BRANCH^{commit}")
        git merge-base --is-ancestor "$latest" "$source" || fail "Branch must include $latest"
        [[ $(git show "$source:VERSION") == "${latest#v}" ]] || fail "Leave VERSION unchanged on the hotfix branch"
        git diff --quiet "$latest" "$source" && fail "No hotfix changes"
        IFS=. read -r major minor patch <<< "${latest#v}"
        version="$major.$minor.$((10#$patch + 1))"
    fi
    if [[ -n $latest ]]; then
        dpkg --compare-versions "$version" gt "${latest#v}" || fail "Version must exceed $latest"
    fi
    printf 'source=%s\nversion=%s\nprevious=%s\n' "$source" "$version" "$latest" >> "$GITHUB_OUTPUT"
}

publish() {
    [[ $(git rev-parse origin/master) == "$GITHUB_SHA" ]] || fail "Master moved during checks"
    tag=v$VERSION
    package="supereqonomize-${VERSION}-linux-x86_64.tar.gz"
    (cd artifacts && sha256sum "$package" | cmp - "$package.sha256")
    scripts/changelog.sh "$tag" "$SOURCE" "$PREVIOUS" > notes.md
    # Create a commit without checking out hotfix code in a write-enabled job.
    git read-tree "$SOURCE"
    blob=$(printf '%s\n' "$VERSION" | git hash-object -w --stdin)
    git update-index --add --cacheinfo "100644,$blob,VERSION"
    tree=$(git write-tree)
    if git show-ref --verify --quiet "refs/tags/$tag"; then
        [[ $(git rev-parse "$tag^") == "$SOURCE" && $(git rev-parse "$tag^{tree}") == "$tree" ]] ||
            fail "Tag already identifies another build"
    else
        commit=$(git commit-tree "$tree" -p "$SOURCE" -m "Release $tag")
        git tag -a "$tag" "$commit" --cleanup=verbatim -F notes.md
        git push origin "refs/tags/$tag"
    fi
    if ! gh release view "$tag" >/dev/null 2>&1; then
        gh release create "$tag" --verify-tag --draft --title "$tag" --notes-file notes.md
    fi
    draft=$(gh release view "$tag" --json isDraft --jq .isDraft)
    if [[ $draft == true ]]; then
        gh release upload "$tag" "artifacts/$package" "artifacts/$package.sha256" --clobber
        gh release edit "$tag" --draft=false --latest
    fi
}

integrate() {
    git merge-base --is-ancestor "$SOURCE" origin/master && return 0
    git switch --detach origin/master
    # Merge the tested branch, excluding the release-only version commit.
    if git merge --no-ff --no-commit "$SOURCE" || git rev-parse --verify MERGE_HEAD >/dev/null; then
        git restore --source=HEAD --staged --worktree VERSION
        if [[ $(cat VERSION) == "$VERSION-SNAPSHOT" ]]; then
            patch=${VERSION##*.}
            printf "%s.%s-SNAPSHOT\n" "${VERSION%.*}" "$((patch + 1))" > VERSION
            git add VERSION
        fi
        if [[ -z $(git ls-files -u) ]] && git commit -m "Merge hotfix v$VERSION [skip ci]" &&
            git push origin HEAD:refs/heads/master; then
            return 0
        fi
    fi
    review="review/hotfix-v$VERSION"
    git push origin "$SOURCE:refs/heads/$review"
    existing=$(gh pr list --base master --head "$review" --json number --jq '.[].number')
    if [[ -z $existing ]]; then
        gh pr create --base master --head "$review" --title "Review hotfix v$VERSION" \
            --body "Automatic integration failed. Resolve conflicts, retain master's snapshot VERSION, and verify the fix and regression tests before merging."
    fi
}

case "$1" in
    plan) plan ;;
    integrate) integrate ;;
    publish)
        git config user.name 'github-actions[bot]'
        git config user.email '41898282+github-actions[bot]@users.noreply.github.com'
        "$1" ;;
    *) exit 2 ;;
esac
