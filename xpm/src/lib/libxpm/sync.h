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
#ifndef XPM_SYNC_H
#define XPM_SYNC_H

#include "xpm.h"

int _xpm_sync_prepare(xpm_handle_t *handle, xpm_list_t **data);
int _xpm_sync_load(xpm_handle_t *handle, xpm_list_t **data);
int _xpm_sync_check(xpm_handle_t *handle, xpm_list_t **data);
int _xpm_sync_commit(xpm_handle_t *handle);

#endif /* XPM_SYNC_H */
