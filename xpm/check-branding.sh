#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Axion Co.
# SPDX-License-Identifier: GPL-2.0-or-later
# X2 exit check: no upstream product name is left in the xpm tree outside licence and attribution text.
# Usage: check-branding.sh XPM_TREE
set -euo pipefail
tree=${1:?tree}
cd "$tree"
hits=$(grep -rIiE 'pacman|alpm|makepkg|arch ?linux' . \
	--exclude=NEWS --exclude=AUTHORS --exclude=COPYING --exclude=TRANSLATORS --exclude=.mailmap \
	--exclude=NOTICE --exclude=CHANGES --exclude=ChangeLog \
	| grep -viE 'Copyright|SPDX-License|pacman-dev@|@archlinux\.org|@lists\.archlinux|Pacman Development Team|General Public License' || true)
# also file and directory names
names=$(find . -iname '*pacman*' -o -iname '*alpm*' -o -iname '*makepkg*' | grep -v '^./NEWS' || true)
if [ -n "$hits$names" ]; then
	echo "upstream branding found:" >&2
	printf '%s\n%s\n' "$hits" "$names" | head -50 >&2
	exit 1
fi
echo "branding check passed: no upstream product names outside notices"
