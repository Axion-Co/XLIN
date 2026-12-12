/*
 *  deps.h
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
 *  Copyright (c) 2005 by Aurelien Foret <orelien@chez.com>
 *  Copyright (c) 2006 by Miklos Vajna <vmiklos@frugalware.org>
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
#ifndef XLINPM_DEPS_H
#define XLINPM_DEPS_H

#include "db.h"
#include "sync.h"
#include "package.h"
#include "xlinpm.h"

xlinpm_depend_t *_xlinpm_dep_dup(const xlinpm_depend_t *dep);
xlinpm_list_t *_xlinpm_sortbydeps(xlinpm_handle_t *handle,
		xlinpm_list_t *targets, xlinpm_list_t *ignore, int reverse);
int _xlinpm_recursedeps(xlinpm_db_t *db, xlinpm_list_t **targs, int include_explicit);
int _xlinpm_resolvedeps(xlinpm_handle_t *handle, xlinpm_list_t *localpkgs, xlinpm_pkg_t *pkg,
		xlinpm_list_t *preferred, xlinpm_list_t **packages, xlinpm_list_t *remove,
		xlinpm_list_t **data);
int _xlinpm_depcmp_literal(xlinpm_pkg_t *pkg, xlinpm_depend_t *dep);
int _xlinpm_depcmp_provides(xlinpm_depend_t *dep, xlinpm_list_t *provisions);
int _xlinpm_depcmp(xlinpm_pkg_t *pkg, xlinpm_depend_t *dep);

#endif /* XLINPM_DEPS_H */
