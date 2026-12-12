#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Axion Co.
# SPDX-License-Identifier: GPL-2.0-or-later
"""X2: derive the xpm source tree from the pristine pacman source (mechanical rename).

Usage: rename.py PRISTINE_DIR OUT_DIR

Rules (see xpm/CHANGES.md):
  pacman -> xpm, makepkg -> xpm-build (xpm_build in identifiers), libalpm/alpm -> libxlinpm/xlinpm,
  PKGBUILD/.PKGINFO/.BUILDINFO/.SRCINFO/.MTREE/.pkg.tar -> XBUILD/.XPKGINFO/.XBUILDINFO/.XSRCINFO/.XMTREE/.xpkg.tar.
Kept unchanged: licence and copyright notices, authorship files, the upstream NEWS history.
"""
import os, re, shutil, sys

WHOLE_FILE_KEEP = {"COPYING", "AUTHORS", "TRANSLATORS", "NEWS", ".mailmap"}
PATH_KEEP = {"test/pacman/ChangeLog"}  # historical changelog of the test framework, kept verbatim
LINE_KEEP = re.compile(r"Copyright|SPDX-License|pacman-dev@|Pacman Development Team|Pacman Team|@archlinux\.org|@lists\.archlinux\.org|GPL|General Public License", re.I)

URLS = [
    (re.compile(r"https?://gitlab\.archlinux\.org/pacman/pacman/-/issues/?"), "https://github.com/Axion-Co/XLIN/issues"),
    (re.compile(r"https?://gitlab\.archlinux\.org/pacman/pacman[^\s\"')>]*"), "https://github.com/Axion-Co/XLIN/tree/main/xpm"),
    (re.compile(r"https?://app\.transifex\.com/toofishes/archlinux-pacman/?[^\s\"')>]*"), "https://github.com/Axion-Co/XLIN/tree/main/xpm"),
    (re.compile(r"https?://(www\.)?archlinux\.org/pacman/?[^\s\"')>]*"), "https://github.com/Axion-Co/XLIN/tree/main/xpm"),
    (re.compile(r"https?://explore\.transifex\.com/toofishes/archlinux-pacman/?[^\s\"')>]*"), "https://github.com/Axion-Co/XLIN/tree/main/xpm"),
    (re.compile(r"https?://sources\.archlinux\.org/other/pacman/?[^\s\"')>]*"), "https://github.com/Axion-Co/XLIN/tree/main/xpm"),
    (re.compile(r"https?://lists\.archlinux\.org/[^\s\"')>\]]*"), "https://github.com/Axion-Co/XLIN/issues"),
    (re.compile(r"https?://(wiki|bugs|www|gitlab)\.archlinux\.org/[^\s\"')>\]]*"), "https://github.com/Axion-Co/XLIN"),
    (re.compile(r"https?://www\.archlinux\.org/?"), "https://example.org/"),
    (re.compile(r"ftp://ftp\.archlinux\.org/\$repo/os/\$arch"), "https://repo.example.invalid/$repo/os/$arch"),
    (re.compile(r"archlinux-pacman\.pacman-pot|archlinux-pacman\.libalpm-pot|archlinux-pacman\.pacman-scripts-pot"), "xpm"),
]
TEXT = [
    ("heavily influenced by Arch Linux", "heavily influenced by the upstream defaults"),
    ("hosted by Arch Linux", "hosted on GitHub"),
    ("Arch Linux", "Xlin"),
    ("ArchLinux", "Xlin"),
    ("archlinux-keyring", "xlin-keyring"),
    ("archlinux", "xlin"),
]

def ident_sub(m, word, plain, ident):
    s, e = m.start(), m.end()
    text = m.string
    before = text[s - 1] if s > 0 else ""
    after = text[e] if e < len(text) else ""
    return ident if (before == "_" or after in "_(" or before.isalnum() or after.isalnum()) else plain

def rename_text(t):
    for rx, rep in URLS:
        t = rx.sub(rep, t)
    # makepkg family first (so "libmakepkg" does not become "libxpm-build")
    t = re.sub(r"libmakepkg", "libxpmbuild", t)
    t = re.sub(r"LIBMAKEPKG", "LIBXPMBUILD", t)
    t = re.sub(r"MAKEPKG", "XPM_BUILD", t)
    t = re.sub(r"Makepkg", "Xpm-build", t)
    t = re.sub(r"makepkg", lambda m: ident_sub(m, "makepkg", "xpm-build", "xpm_build"), t)
    # package formats (ADR-0001 rename map)
    t = t.replace("PKGBUILD", "XBUILD").replace("pkgbuild", "xbuild")
    t = t.replace("SRCINFO", "XSRCINFO").replace("PKGINFO", "XPKGINFO").replace("BUILDINFO", "XBUILDINFO")
    t = t.replace(".MTREE", ".XMTREE").replace(".pkg.tar", ".xpkg.tar")
    t = t.replace('.pkg"', '.xpkg"').replace("dbext or .pkg", "dbext or .xpkg")
    # libalpm / alpm -> libxlinpm / xlinpm (not libxpm: that name belongs to the X11 libXpm)
    t = t.replace("libalpm", "libxlinpm").replace("LIBALPM", "LIBXLINPM")
    t = t.replace("ALPM", "XLINPM").replace("Alpm", "Xlinpm").replace("alpm", "xlinpm")
    # pacman
    t = t.replace("PACMAN", "XPM").replace("Pacman", "Xpm").replace("pacman", "xpm")
    for a, b in TEXT:
        t = t.replace(a, b)
    return t

ART = [
    (' .--.                  ', ' ' * 23),
    ("/ _.-' .-.  .-.  .-.   ", ' ' * 23),
    ("\\\\  '-. '-'  '-'  '-'   ", ' ' * 23),
    ('\tprintf(" \'--\'\\n");\n', ''),
]

def special(rp, text):
    if rp == "lib/libalpm/dload.c":
        # hard-coded length of "alpmtmp.XXXXXX" (14); the renamed template "xlinpmtmp.XXXXXX" is 16
        a = "len = strlen(localpath) + 14 + 1;"
        assert a in text
        text = text.replace(a, "len = strlen(localpath) + 16 + 1;")
    if rp.endswith("tests/upgrade-download-pkg-and-sig-with-filename.py"):
        text = re.sub(r"\.pkg\b", ".xpkg", text)
    if rp == "src/pacman/pacman.c":
        for a, b in ART:
            assert a in text, a
            text = text.replace(a, b)
    return text

def rename_path(p):
    parts = p.split("/")
    return "/".join(rename_text(x) for x in parts)

def rename_line_aware(text):
    out = []
    for line in text.splitlines(keepends=True):
        out.append(line if LINE_KEEP.search(line) else rename_text(line))
    return "".join(out)

def main(src, dst):
    if os.path.exists(dst):
        shutil.rmtree(dst)
    for root, dirs, files in os.walk(src):
        dirs.sort()
        rel = os.path.relpath(root, src)
        rel = "" if rel == "." else rel
        for f in sorted(files):
            rp = os.path.join(rel, f) if rel else f
            sp = os.path.join(src, rp)
            keep = (os.path.basename(rp) in WHOLE_FILE_KEEP and "/" not in rp) or rp in PATH_KEEP
            tp = rp if (keep and rp not in PATH_KEEP) else rename_path(rp)
            tp = os.path.join(dst, tp)
            os.makedirs(os.path.dirname(tp), exist_ok=True)
            if os.path.islink(sp):
                os.symlink(rename_text(os.readlink(sp)), tp)
                continue
            data = open(sp, "rb").read()
            try:
                text = data.decode("utf-8")
            except UnicodeDecodeError:
                shutil.copy2(sp, tp)
                continue
            if "\0" in text or keep:
                new = data
            else:
                new = rename_line_aware(special(rp, text)).encode("utf-8")
            open(tp, "wb").write(new)
            os.chmod(tp, os.stat(sp).st_mode & 0o777)

def add_notice(dst):
    here = os.path.dirname(os.path.abspath(__file__))
    shutil.copy(os.path.join(here, "NOTICE"), os.path.join(dst, "NOTICE"))

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
    add_notice(sys.argv[2])
