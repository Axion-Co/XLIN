# xpm

XPM is planned as a renamed derivative of pacman (see `docs/DESIGN.md`). **Status: milestones X0 to X2.** The pinned upstream source is stored unmodified and built unmodified in CI; `src/` is the renamed tree (the `xpm` program) generated from it by `rename.py`. Package formats are renamed (XBUILD, `.XPKGINFO`, `.xpkg.tar.*`), so Arch packages are not accepted. The library is `libxlinpm` (header `xlinpm.h`). No XlinOS keyring, repository or release exists.

- `upstream.env`: the pin (version, commit, SHA-256 of the tar).
- `upstream/pacman-v7.1.0.tar.xz`: the pacman 7.1.0 tag archive, compressed with xz. It is **third-party code under GPL-2.0-or-later** (see `COPYING` inside the archive; authorship is in its `AUTHORS`).
- `rename.py`, `NOTICE`, `CHANGES`: the mechanical rename, the attribution notice and the change list. `src/` is its committed output; CI regenerates it and requires an identical tree.
- `tests/signed-package.sh`: signed-package test with throwaway keys (a signed package installs; unsigned, tampered and wrong-key packages are refused); run in CI in a throwaway Arch container.
- `check-branding.sh`: the X2 exit check.
- `src/`: the xpm source, GPL-2.0-or-later.
- `verify-source.sh`: verifies the pin and unpacks the source.
- `../.github/workflows/xpm.yml`: the CI job (unmodified build and upstream test suite in an Arch container).
- `docs/`: the XPM design and package-management notes, moved here from the XlinOS repository. Links in them to XlinOS documents (SECURITY-ARCHITECTURE, LICENSING, ROADMAP) point to the `madhav-sharma-co/XlinOS` repository.

The source copy was attached by the maintainer on 2026-12-12; no upstream signature was verified, because a GitLab tag archive carries none.
