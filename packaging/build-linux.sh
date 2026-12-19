#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
version=$(cat VERSION)
[[ $(uname -s) == Linux && $(uname -m) == x86_64 ]]
LC_ALL=C file supereqonomize | grep -q 'ELF 64-bit .*x86-64'
reported=$(QT_QPA_PLATFORM=offscreen ./supereqonomize --version)
[[ "$reported" == *" $version" ]]

name="supereqonomize-$version-linux-x86_64"
mkdir -p build/linux
work=$(mktemp -d "$PWD/build/linux.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir "$work/$name"
install -m 755 supereqonomize "$work/$name/"
cp COPYING LICENSE.md "$work/$name/"
cd build/linux
tar -czf "$name.tar.gz" -C "$work" "$name"
sha256sum "$name.tar.gz" > "$name.tar.gz.sha256"
sha256sum --check "$name.tar.gz.sha256"
