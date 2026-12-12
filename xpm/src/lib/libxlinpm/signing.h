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
#ifndef XLINPM_SIGNING_H
#define XLINPM_SIGNING_H

#include "xlinpm.h"

char *_xlinpm_sigpath(xlinpm_handle_t *handle, const char *path);
int _xlinpm_gpgme_checksig(xlinpm_handle_t *handle, const char *path,
		const char *base64_sig, xlinpm_siglist_t *result);

int _xlinpm_check_pgp_helper(xlinpm_handle_t *handle, const char *path,
		const char *base64_sig, int optional, int marginal, int unknown,
		xlinpm_siglist_t **sigdata);
int _xlinpm_process_siglist(xlinpm_handle_t *handle, const char *identifier,
		xlinpm_siglist_t *siglist, int optional, int marginal, int unknown);

int _xlinpm_key_in_keychain(xlinpm_handle_t *handle, const char *fpr);
int _xlinpm_key_import(xlinpm_handle_t *handle, const char *uid, const char *fpr);

#endif /* XLINPM_SIGNING_H */
