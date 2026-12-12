/*
 *  db.h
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
#ifndef XLINPM_DB_H
#define XLINPM_DB_H

/* libarchive */
#include <archive.h>
#include <archive_entry.h>

#include "xlinpm.h"
#include "pkghash.h"
#include "signing.h"

/* Database entries */
typedef enum _xlinpm_dbinfrq_t {
	INFRQ_BASE = (1 << 0),
	INFRQ_DESC = (1 << 1),
	INFRQ_FILES = (1 << 2),
	INFRQ_SCRIPTLET = (1 << 3),
	INFRQ_DSIZE = (1 << 4),
	/* ALL should be info stored in the package or database */
	INFRQ_ALL = INFRQ_BASE | INFRQ_DESC | INFRQ_FILES |
		INFRQ_SCRIPTLET | INFRQ_DSIZE,
	INFRQ_ERROR = (1 << 30)
} xlinpm_dbinfrq_t;

/** Database status. Bitflags. */
enum _xlinpm_dbstatus_t {
	DB_STATUS_VALID = (1 << 0),
	DB_STATUS_INVALID = (1 << 1),
	DB_STATUS_EXISTS = (1 << 2),
	DB_STATUS_MISSING = (1 << 3),

	DB_STATUS_LOCAL = (1 << 10),
	DB_STATUS_PKGCACHE = (1 << 11),
	DB_STATUS_GRPCACHE = (1 << 12)
};

struct db_operations {
	int (*validate) (xlinpm_db_t *);
	int (*populate) (xlinpm_db_t *);
	void (*unregister) (xlinpm_db_t *);
};

/* Database */
struct _xlinpm_db_t {
	xlinpm_handle_t *handle;
	char *treename;
	/* do not access directly, use _xlinpm_db_path(db) for lazy access */
	char *_path;
	xlinpm_pkghash_t *pkgcache;
	xlinpm_list_t *grpcache;
	xlinpm_list_t *cache_servers;
	xlinpm_list_t *servers;
	const struct db_operations *ops;

	/* bitfields for validity, local, loaded caches, etc. */
	/* From _xlinpm_dbstatus_t */
	int status;
	/* xlinpm_siglevel_t */
	int siglevel;
	/* xlinpm_db_usage_t */
	int usage;
};


/* db.c, database general calls */
xlinpm_db_t *_xlinpm_db_new(const char *treename, int is_local);
void _xlinpm_db_free(xlinpm_db_t *db);
const char *_xlinpm_db_path(xlinpm_db_t *db);
int _xlinpm_db_cmp(const void *d1, const void *d2);
int _xlinpm_db_search(xlinpm_db_t *db, const xlinpm_list_t *needles,
		xlinpm_list_t **ret);
xlinpm_db_t *_xlinpm_db_register_local(xlinpm_handle_t *handle);
xlinpm_db_t *_xlinpm_db_register_sync(xlinpm_handle_t *handle, const char *treename,
		int level);
void _xlinpm_db_unregister(xlinpm_db_t *db);

/* be_*.c, backend specific calls */
int _xlinpm_local_db_prepare(xlinpm_db_t *db, xlinpm_pkg_t *info);
int _xlinpm_local_db_write(xlinpm_db_t *db, xlinpm_pkg_t *info, int inforeq);
int _xlinpm_local_db_remove(xlinpm_db_t *db, xlinpm_pkg_t *info);
char *_xlinpm_local_db_pkgpath(xlinpm_db_t *db, xlinpm_pkg_t *info, const char *filename);

/* cache bullshit */
/* packages */
void _xlinpm_db_free_pkgcache(xlinpm_db_t *db);
int _xlinpm_db_add_pkgincache(xlinpm_db_t *db, xlinpm_pkg_t *pkg);
int _xlinpm_db_remove_pkgfromcache(xlinpm_db_t *db, xlinpm_pkg_t *pkg);
xlinpm_pkghash_t *_xlinpm_db_get_pkgcache_hash(xlinpm_db_t *db);
xlinpm_list_t *_xlinpm_db_get_pkgcache(xlinpm_db_t *db);
xlinpm_pkg_t *_xlinpm_db_get_pkgfromcache(xlinpm_db_t *db, const char *target);
/* groups */
xlinpm_list_t *_xlinpm_db_get_groupcache(xlinpm_db_t *db);
xlinpm_group_t *_xlinpm_db_get_groupfromcache(xlinpm_db_t *db, const char *target);

#endif /* XLINPM_DB_H */
