/*
 *  remove.h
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
#ifndef XPM_REMOVE_H
#define XPM_REMOVE_H

#include "db.h"
#include "xpm_list.h"
#include "trans.h"

int _xpm_remove_prepare(xpm_handle_t *handle, xpm_list_t **data);
int _xpm_remove_packages(xpm_handle_t *handle, int run_ldconfig);

int _xpm_remove_single_package(xpm_handle_t *handle,
		xpm_pkg_t *oldpkg, xpm_pkg_t *newpkg,
		size_t targ_count, size_t pkg_count);

#endif /* XPM_REMOVE_H */
