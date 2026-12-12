/*
 *  pkghash.h
 *
 *  Copyright (c) 2011-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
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

#ifndef XPM_PKGHASH_H
#define XPM_PKGHASH_H

#include <stdlib.h>

#include "xpm.h"
#include "xpm_list.h"


/**
 * @brief A hash table for holding xpm_pkg_t objects.
 *
 * A combination of a hash table and a list, allowing for fast look-up
 * by package name but also iteration over the packages.
 */
struct _xpm_pkghash_t {
	/** data held by the hash table */
	xpm_list_t **hash_table;
	/** head node of the hash table data in normal list format */
	xpm_list_t *list;
	/** number of buckets in hash table */
	unsigned int buckets;
	/** number of entries in hash table */
	unsigned int entries;
	/** max number of entries before a resize is needed */
	unsigned int limit;
};

typedef struct _xpm_pkghash_t xpm_pkghash_t;

xpm_pkghash_t *_xpm_pkghash_create(unsigned int size);

xpm_pkghash_t *_xpm_pkghash_add(xpm_pkghash_t **hash, xpm_pkg_t *pkg);
xpm_pkghash_t *_xpm_pkghash_add_sorted(xpm_pkghash_t **hash, xpm_pkg_t *pkg);
xpm_pkghash_t *_xpm_pkghash_remove(xpm_pkghash_t *hash, xpm_pkg_t *pkg, xpm_pkg_t **data);

void _xpm_pkghash_free(xpm_pkghash_t *hash);

xpm_pkg_t *_xpm_pkghash_find(xpm_pkghash_t *hash, const char *name);

#endif /* XPM_PKGHASH_H */
