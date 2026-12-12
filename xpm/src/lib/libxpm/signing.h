/*
 *  signing.h
 *
 *  Copyright (c) 2008-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef XPM_SIGNING_H
#define XPM_SIGNING_H

#include "xpm.h"

char *_xpm_sigpath(xpm_handle_t *handle, const char *path);
int _xpm_gpgme_checksig(xpm_handle_t *handle, const char *path,
		const char *base64_sig, xpm_siglist_t *result);

int _xpm_check_pgp_helper(xpm_handle_t *handle, const char *path,
		const char *base64_sig, int optional, int marginal, int unknown,
		xpm_siglist_t **sigdata);
int _xpm_process_siglist(xpm_handle_t *handle, const char *identifier,
		xpm_siglist_t *siglist, int optional, int marginal, int unknown);

int _xpm_key_in_keychain(xpm_handle_t *handle, const char *fpr);
int _xpm_key_import(xpm_handle_t *handle, const char *uid, const char *fpr);

#endif /* XPM_SIGNING_H */
