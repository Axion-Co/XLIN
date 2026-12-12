#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Axion Co.
# SPDX-License-Identifier: GPL-2.0-or-later
# Signed-package test for xpm. Uses only a THROWAWAY key created here; never a real XlinOS key.
# Shows: a package signed by a trusted key installs; unsigned, tampered, wrong-key and
# unknown-key packages are refused and install nothing.
# Usage: signed-package.sh XPM_SOURCE_TREE WORK_DIR   (run as root in a throwaway container or VM:
#   xpm-key and the installs need root; the package build runs as the unprivileged user xpmtest)
set -euo pipefail
src=$(cd "${1:?xpm source tree}" && pwd)
work=${2:?work dir}
[ "$(id -u)" = 0 ] || { echo "run as root in a throwaway environment" >&2; exit 2; }
id xpmtest >/dev/null 2>&1 || useradd -m xpmtest
mkdir -p "$work"; chmod 755 "$work"; work=$(cd "$work" && pwd)
asb() { setpriv --reuid=xpmtest --regid=xpmtest --init-groups env HOME="$work/home" TMPDIR="$work/home" GNUPGHOME="$work/gnupg-build" PATH="$PATH" LD_LIBRARY_PATH="$LD_LIBRARY_PATH" "$@"; }
inst=$work/inst
mkdir -p "$work/home" "$work/gnupg-build"; chown -R xpmtest "$work/home" "$work/gnupg-build"; chmod 700 "$work/gnupg-build"
pass=0; fail=0
ok()  { echo "PASS: $*"; pass=$((pass+1)); }
bad() { echo "FAIL: $*"; fail=$((fail+1)); }

# 1. build and install xpm into a private prefix
meson setup "$work/build" "$src" --prefix="$inst" --libdir=lib -Dsysconfdir="$inst/etc" -Dlocalstatedir="$work/var" >/dev/null
ninja -C "$work/build" >/dev/null
meson install -C "$work/build" >/dev/null
export PATH="$inst/bin:$PATH" LD_LIBRARY_PATH="$inst/lib"
chmod -R a+rX "$work/inst"
xpm --version | sed -n 2p

# 2. two throwaway keys: the trusted one and an untrusted one
gen() { asb gpg --batch --quiet --passphrase '' --quick-generate-key "$1" ed25519 sign never >/dev/null 2>&1; asb gpg --list-keys --with-colons "$1" | awk -F: '/^fpr/ {print $10; exit}'; }
trusted=$(gen "XPM test signer <test-signer@example.invalid>")
other=$(gen "XPM other signer <other-signer@example.invalid>")
[ -n "$trusted" ] && [ -n "$other" ] && ok "throwaway keys created (never used outside this test)" || { bad "key creation"; exit 1; }
asb gpg --armor --export "$trusted" > "$work/trusted.asc"

# 3. xpm configuration and keyring: only the trusted key is in it
mkconf() { # $1 = root
	cat > "$1.conf" <<C
[options]
RootDir = $1
DBPath = $1/var/lib/xpm
CacheDir = $1/var/cache/xpm/pkg
LogFile = $1/var/log/xpm.log
GPGDir = $work/xpm-gnupg
HookDir = $1/etc/xpm.d/hooks
Architecture = auto
SigLevel = Required DatabaseOptional
LocalFileSigLevel = Required
C
	mkdir -p "$1/var/lib/xpm" "$1/var/cache/xpm/pkg" "$1/var/log" "$1/etc/xpm.d/hooks"
}
mkdir -p "$work/xpm-gnupg"
mkconf "$work/root-good"
xpm-key --config "$work/root-good.conf" --init >"$work/key.out" 2>&1 || { cat "$work/key.out"; exit 1; }
xpm-key --config "$work/root-good.conf" --add "$work/trusted.asc" >>"$work/key.out" 2>&1 || { cat "$work/key.out"; exit 1; }
xpm-key --config "$work/root-good.conf" --lsign-key "$trusted" >>"$work/key.out" 2>&1 || { cat "$work/key.out"; exit 1; }
ok "keyring holds only the throwaway trusted key"

# 4. build one package, sign it with the trusted key, and make variants
mkdir -p "$work/pkg" && chown xpmtest "$work/pkg" && cd "$work/pkg"
cat > XBUILD <<'B'
pkgname=xpm-signed-test
pkgver=1.0
pkgrel=1
pkgdesc="Test package for the xpm signing test"
arch=('any')
license=('MIT')
package() {
	install -Dm644 /dev/null "$pkgdir/usr/share/xpm-signed-test/marker"
	echo "signed test package" > "$pkgdir/usr/share/xpm-signed-test/marker"
}
B
build() { asb bash -c "cd '$work/pkg' && xpm-build --config '$inst/etc/xpm-build.conf' -f --sign --key '$1'" >"$work/build.out" 2>&1 || { sed 's/^/    /' "$work/build.out"; return 1; }; }
build "$trusted"
pkg=$(ls xpm-signed-test-1.0-1-any.xpkg.tar.* | grep -v '\.sig$' | head -1)
[ -n "$pkg" ] && [ -f "$pkg.sig" ] && ok "package built and signed: $pkg" || { bad "package build"; exit 1; }
cp "$pkg" "$work/signed.xpkg.tar"; cp "$pkg.sig" "$work/signed.xpkg.tar.sig"
cp "$pkg" "$work/unsigned.xpkg.tar"
cp "$pkg" "$work/tampered.xpkg.tar"; cp "$pkg.sig" "$work/tampered.xpkg.tar.sig"; printf 'x' >> "$work/tampered.xpkg.tar"
rm -f "$pkg" "$pkg.sig"; build "$other"
cp "$pkg" "$work/wrongkey.xpkg.tar"; cp "$pkg.sig" "$work/wrongkey.xpkg.tar.sig"

installed() { [ -e "$1/usr/share/xpm-signed-test/marker" ]; }
try() { # name, file, expect(pass|refuse), message that must appear for a refusal
	local name=$1 file=$2 expect=$3 why=${4:-} root=$work/root-$1
	mkconf "$root"
	cp -r "$work/xpm-gnupg" "$work/xpm-gnupg-$name" 2>/dev/null || true
	sed -i "s#GPGDir = .*#GPGDir = $work/xpm-gnupg#" "$root.conf"
	if timeout 120 xpm --noconfirm --config "$root.conf" -U "$file" >"$work/$name.out" 2>&1; then rc=0; else rc=$?; fi
	if [ "$expect" = pass ]; then
		[ $rc = 0 ] && installed "$root" && ok "$name: installed (exit 0)" || { bad "$name: expected install, exit $rc"; sed 's/^/    /' "$work/$name.out"; }
	else
		[ $rc != 0 ] && ! installed "$root" && grep -qa -- "$why" "$work/$name.out" && ok "$name: refused (exit $rc, \"$why\"), nothing installed" || { bad "$name: expected refusal, exit $rc"; sed 's/^/    /' "$work/$name.out"; }
	fi
}
try signed    "$work/signed.xpkg.tar"    pass
try unsigned  "$work/unsigned.xpkg.tar"  refuse "package missing required signature"
try tampered  "$work/tampered.xpkg.tar"  refuse "invalid or corrupted package (PGP signature)"
try wrongkey  "$work/wrongkey.xpkg.tar"  refuse "required key missing from keyring"
echo "signed-package test: $pass passed, $fail failed"
[ "$fail" = 0 ]
