#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
version=$(cat VERSION)
arch=$(dpkg --print-architecture)
mkdir -p build/packages
work=$(mktemp -d "$PWD/build/deb.XXXXXX")
trap 'rm -rf "$work"' EXIT
root="$work/root"
make install INSTALL_ROOT="$root"
binary="$root/usr/bin/supereqonomize"
reported=$(QT_QPA_PLATFORM=offscreen "$binary" --version)
[[ "$reported" == *" $version" ]]

# Debian sorts a tilde before the corresponding stable version.
deb_version=${version/-SNAPSHOT/~snapshot}
mkdir -p "$work/debian" "$root/DEBIAN" "$root/usr/share/doc/supereqonomize"
cp COPYING LICENSE.md "$root/usr/share/doc/supereqonomize/"
cat > "$work/debian/control" <<CONTROL
Source: supereqonomize
Section: utils
Priority: optional
Maintainer: SuperEqonomize contributors <rrnovaesjr@users.noreply.github.com>

Package: supereqonomize
Architecture: $arch
Description: Personal accounting and investment management
CONTROL
deps=$(cd "$work" && dpkg-shlibdeps -O "$binary")
[[ "$deps" == shlibs:Depends=*libqt* ]]
sed '/^Source:/d; /^$/d' "$work/debian/control" > "$root/DEBIAN/control"
printf 'Version: %s\nDepends: %s\n' "$deb_version" "${deps#shlibs:Depends=}" >> "$root/DEBIAN/control"
cd build/packages
package="supereqonomize_${deb_version}_${arch}.deb"
dpkg-deb --root-owner-group --build "$root" "$package"
sha256sum "$package" > "$package.sha256"
sha256sum --check "$package.sha256"
