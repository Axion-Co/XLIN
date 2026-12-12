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
#ifndef XPM_DB_H
#define XPM_DB_H

/* libarchive */
#include <archive.h>
#include <archive_entry.h>

#include "xpm.h"
#include "pkghash.h"
#include "signing.h"

/* Database entries */
typedef enum _xpm_dbinfrq_t {
	INFRQ_BASE = (1 << 0),
	INFRQ_DESC = (1 << 1),
	INFRQ_FILES = (1 << 2),
	INFRQ_SCRIPTLET = (1 << 3),
	INFRQ_DSIZE = (1 << 4),
	/* ALL should be info stored in the package or database */
	INFRQ_ALL = INFRQ_BASE | INFRQ_DESC | INFRQ_FILES |
		INFRQ_SCRIPTLET | INFRQ_DSIZE,
	INFRQ_ERROR = (1 << 30)
} xpm_dbinfrq_t;

/** Database status. Bitflags. */
enum _xpm_dbstatus_t {
	DB_STATUS_VALID = (1 << 0),
	DB_STATUS_INVALID = (1 << 1),
	DB_STATUS_EXISTS = (1 << 2),
	DB_STATUS_MISSING = (1 << 3),

	DB_STATUS_LOCAL = (1 << 10),
	DB_STATUS_PKGCACHE = (1 << 11),
	DB_STATUS_GRPCACHE = (1 << 12)
};

struct db_operations {
	int (*validate) (xpm_db_t *);
	int (*populate) (xpm_db_t *);
	void (*unregister) (xpm_db_t *);
};

/* Database */
struct _xpm_db_t {
	xpm_handle_t *handle;
	char *treename;
	/* do not access directly, use _xpm_db_path(db) for lazy access */
	char *_path;
	xpm_pkghash_t *pkgcache;
	xpm_list_t *grpcache;
	xpm_list_t *cache_servers;
	xpm_list_t *servers;
	const struct db_operations *ops;

	/* bitfields for validity, local, loaded caches, etc. */
	/* From _xpm_dbstatus_t */
	int status;
	/* xpm_siglevel_t */
	int siglevel;
	/* xpm_db_usage_t */
	int usage;
};


/* db.c, database general calls */
xpm_db_t *_xpm_db_new(const char *treename, int is_local);
void _xpm_db_free(xpm_db_t *db);
const char *_xpm_db_path(xpm_db_t *db);
int _xpm_db_cmp(const void *d1, const void *d2);
int _xpm_db_search(xpm_db_t *db, const xpm_list_t *needles,
		xpm_list_t **ret);
xpm_db_t *_xpm_db_register_local(xpm_handle_t *handle);
xpm_db_t *_xpm_db_register_sync(xpm_handle_t *handle, const char *treename,
		int level);
void _xpm_db_unregister(xpm_db_t *db);

/* be_*.c, backend specific calls */
int _xpm_local_db_prepare(xpm_db_t *db, xpm_pkg_t *info);
int _xpm_local_db_write(xpm_db_t *db, xpm_pkg_t *info, int inforeq);
int _xpm_local_db_remove(xpm_db_t *db, xpm_pkg_t *info);
char *_xpm_local_db_pkgpath(xpm_db_t *db, xpm_pkg_t *info, const char *filename);

/* cache bullshit */
/* packages */
void _xpm_db_free_pkgcache(xpm_db_t *db);
int _xpm_db_add_pkgincache(xpm_db_t *db, xpm_pkg_t *pkg);
int _xpm_db_remove_pkgfromcache(xpm_db_t *db, xpm_pkg_t *pkg);
xpm_pkghash_t *_xpm_db_get_pkgcache_hash(xpm_db_t *db);
xpm_list_t *_xpm_db_get_pkgcache(xpm_db_t *db);
xpm_pkg_t *_xpm_db_get_pkgfromcache(xpm_db_t *db, const char *target);
/* groups */
xpm_list_t *_xpm_db_get_groupcache(xpm_db_t *db);
xpm_group_t *_xpm_db_get_groupfromcache(xpm_db_t *db, const char *target);

#endif /* XPM_DB_H */
