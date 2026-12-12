/*
 *  sync.h
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
 *  Copyright (c) 2005 by Aurelien Foret <orelien@chez.com>
 *  Copyright (c) 2005, 2006 by Miklos Vajna <vmiklos@frugalware.org>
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
#ifndef XLINPM_SYNC_H
#define XLINPM_SYNC_H

#include "xlinpm.h"

int _xlinpm_sync_prepare(xlinpm_handle_t *handle, xlinpm_list_t **data);
int _xlinpm_sync_load(xlinpm_handle_t *handle, xlinpm_list_t **data);
int _xlinpm_sync_check(xlinpm_handle_t *handle, xlinpm_list_t **data);
int _xlinpm_sync_commit(xlinpm_handle_t *handle);

#endif /* XLINPM_SYNC_H */
