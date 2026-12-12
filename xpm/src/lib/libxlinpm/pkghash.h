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

#ifndef XLINPM_PKGHASH_H
#define XLINPM_PKGHASH_H

#include <stdlib.h>

#include "xlinpm.h"
#include "xlinpm_list.h"


/**
 * @brief A hash table for holding xlinpm_pkg_t objects.
 *
 * A combination of a hash table and a list, allowing for fast look-up
 * by package name but also iteration over the packages.
 */
struct _xlinpm_pkghash_t {
	/** data held by the hash table */
	xlinpm_list_t **hash_table;
	/** head node of the hash table data in normal list format */
	xlinpm_list_t *list;
	/** number of buckets in hash table */
	unsigned int buckets;
	/** number of entries in hash table */
	unsigned int entries;
	/** max number of entries before a resize is needed */
	unsigned int limit;
};

typedef struct _xlinpm_pkghash_t xlinpm_pkghash_t;

xlinpm_pkghash_t *_xlinpm_pkghash_create(unsigned int size);

xlinpm_pkghash_t *_xlinpm_pkghash_add(xlinpm_pkghash_t **hash, xlinpm_pkg_t *pkg);
xlinpm_pkghash_t *_xlinpm_pkghash_add_sorted(xlinpm_pkghash_t **hash, xlinpm_pkg_t *pkg);
xlinpm_pkghash_t *_xlinpm_pkghash_remove(xlinpm_pkghash_t *hash, xlinpm_pkg_t *pkg, xlinpm_pkg_t **data);

void _xlinpm_pkghash_free(xlinpm_pkghash_t *hash);

xlinpm_pkg_t *_xlinpm_pkghash_find(xlinpm_pkghash_t *hash, const char *name);

#endif /* XLINPM_PKGHASH_H */
