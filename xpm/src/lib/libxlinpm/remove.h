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
#ifndef XLINPM_REMOVE_H
#define XLINPM_REMOVE_H

#include "db.h"
#include "xlinpm_list.h"
#include "trans.h"

int _xlinpm_remove_prepare(xlinpm_handle_t *handle, xlinpm_list_t **data);
int _xlinpm_remove_packages(xlinpm_handle_t *handle, int run_ldconfig);

int _xlinpm_remove_single_package(xlinpm_handle_t *handle,
		xlinpm_pkg_t *oldpkg, xlinpm_pkg_t *newpkg,
		size_t targ_count, size_t pkg_count);

#endif /* XLINPM_REMOVE_H */
