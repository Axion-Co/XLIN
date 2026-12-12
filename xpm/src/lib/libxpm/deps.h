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
#ifndef XPM_DEPS_H
#define XPM_DEPS_H

#include "db.h"
#include "sync.h"
#include "package.h"
#include "xpm.h"

xpm_depend_t *_xpm_dep_dup(const xpm_depend_t *dep);
xpm_list_t *_xpm_sortbydeps(xpm_handle_t *handle,
		xpm_list_t *targets, xpm_list_t *ignore, int reverse);
int _xpm_recursedeps(xpm_db_t *db, xpm_list_t **targs, int include_explicit);
int _xpm_resolvedeps(xpm_handle_t *handle, xpm_list_t *localpkgs, xpm_pkg_t *pkg,
		xpm_list_t *preferred, xpm_list_t **packages, xpm_list_t *remove,
		xpm_list_t **data);
int _xpm_depcmp_literal(xpm_pkg_t *pkg, xpm_depend_t *dep);
int _xpm_depcmp_provides(xpm_depend_t *dep, xpm_list_t *provisions);
int _xpm_depcmp(xpm_pkg_t *pkg, xpm_depend_t *dep);

#endif /* XPM_DEPS_H */
