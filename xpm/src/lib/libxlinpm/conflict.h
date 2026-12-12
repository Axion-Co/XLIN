/*
 *  conflict.h
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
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
#ifndef XLINPM_CONFLICT_H
#define XLINPM_CONFLICT_H

#include "xlinpm.h"
#include "db.h"
#include "package.h"

xlinpm_conflict_t *_xlinpm_conflict_dup(const xlinpm_conflict_t *conflict);
xlinpm_list_t *_xlinpm_innerconflicts(xlinpm_handle_t *handle, xlinpm_list_t *packages);
xlinpm_list_t *_xlinpm_outerconflicts(xlinpm_db_t *db, xlinpm_list_t *packages);
xlinpm_list_t *_xlinpm_db_find_fileconflicts(xlinpm_handle_t *handle,
		xlinpm_list_t *upgrade, xlinpm_list_t *remove);

#endif /* XLINPM_CONFLICT_H */
