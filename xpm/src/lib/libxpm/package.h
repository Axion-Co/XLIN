/*
 *  package.h
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
 *  Copyright (c) 2005 by Aurelien Foret <orelien@chez.com>
 *  Copyright (c) 2006 by David Kimpe <dnaku@frugalware.org>
 *  Copyright (c) 2005, 2006 by Christian Hamar <krics@linuxforum.hu>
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
#ifndef XPM_PACKAGE_H
#define XPM_PACKAGE_H

#include <sys/types.h> /* off_t */

/* libarchive */
#include <archive.h>
#include <archive_entry.h>

#include "xpm.h"
#include "backup.h"
#include "db.h"
#include "signing.h"

/** Package operations struct. This struct contains function pointers to
 * all methods used to access data in a package to allow for things such
 * as lazy package initialization (such as used by the file backend). Each
 * backend is free to define a struct containing pointers to a specific
 * implementation of these methods. Some backends may find using the
 * defined default_pkg_ops struct to work just fine for their needs.
 */
struct pkg_operations {
	const char *(*get_base) (xpm_pkg_t *);
	const char *(*get_desc) (xpm_pkg_t *);
	const char *(*get_url) (xpm_pkg_t *);
	xpm_time_t (*get_builddate) (xpm_pkg_t *);
	xpm_time_t (*get_installdate) (xpm_pkg_t *);
	const char *(*get_packager) (xpm_pkg_t *);
	const char *(*get_arch) (xpm_pkg_t *);
	off_t (*get_isize) (xpm_pkg_t *);
	xpm_pkgreason_t (*get_reason) (xpm_pkg_t *);
	int (*get_validation) (xpm_pkg_t *);
	int (*has_scriptlet) (xpm_pkg_t *);

	xpm_list_t *(*get_licenses) (xpm_pkg_t *);
	xpm_list_t *(*get_groups) (xpm_pkg_t *);
	xpm_list_t *(*get_depends) (xpm_pkg_t *);
	xpm_list_t *(*get_optdepends) (xpm_pkg_t *);
	xpm_list_t *(*get_checkdepends) (xpm_pkg_t *);
	xpm_list_t *(*get_makedepends) (xpm_pkg_t *);
	xpm_list_t *(*get_conflicts) (xpm_pkg_t *);
	xpm_list_t *(*get_provides) (xpm_pkg_t *);
	xpm_list_t *(*get_replaces) (xpm_pkg_t *);
	xpm_filelist_t *(*get_files) (xpm_pkg_t *);
	xpm_list_t *(*get_backup) (xpm_pkg_t *);

	xpm_list_t *(*get_xdata) (xpm_pkg_t *);

	void *(*changelog_open) (xpm_pkg_t *);
	size_t (*changelog_read) (void *, size_t, const xpm_pkg_t *, void *);
	int (*changelog_close) (const xpm_pkg_t *, void *);

	struct archive *(*mtree_open) (xpm_pkg_t *);
	int (*mtree_next) (const xpm_pkg_t *, struct archive *, struct archive_entry **);
	int (*mtree_close) (const xpm_pkg_t *, struct archive *);

	int (*force_load) (xpm_pkg_t *);
};

/** The standard package operations struct. get fields directly from the
 * struct itself with no abstraction layer or any type of lazy loading.
 * The actual definition is in package.c so it can have access to the
 * default accessor functions which are defined there.
 */
extern const struct pkg_operations default_pkg_ops;

struct _xpm_pkg_t {
	unsigned long name_hash;
	char *filename;
	char *base;
	char *name;
	char *version;
	char *desc;
	char *url;
	char *packager;
	char *md5sum;
	char *sha256sum;
	char *base64_sig;
	char *arch;

	xpm_time_t builddate;
	xpm_time_t installdate;

	off_t size;
	off_t isize;
	off_t download_size;

	xpm_handle_t *handle;

	xpm_list_t *licenses;
	xpm_list_t *replaces;
	xpm_list_t *groups;
	xpm_list_t *backup;
	xpm_list_t *depends;
	xpm_list_t *optdepends;
	xpm_list_t *checkdepends;
	xpm_list_t *makedepends;
	xpm_list_t *conflicts;
	xpm_list_t *provides;
	xpm_list_t *removes; /* in transaction targets only */
	xpm_pkg_t *oldpkg; /* in transaction targets only */

	const struct pkg_operations *ops;

	xpm_filelist_t files;

	/* origin == PKG_FROM_FILE, use pkg->origin_data.file
	 * origin == PKG_FROM_*DB, use pkg->origin_data.db */
	union {
		xpm_db_t *db;
		char *file;
	} origin_data;

	xpm_pkgfrom_t origin;
	xpm_pkgreason_t reason;
	int scriptlet;

	xpm_list_t *xdata;

	/* Bitfield from xpm_dbinfrq_t */
	int infolevel;
	/* Bitfield from xpm_pkgvalidation_t */
	int validation;
};

xpm_file_t *_xpm_file_copy(xpm_file_t *dest, const xpm_file_t *src);

xpm_pkg_t *_xpm_pkg_new(void);
int _xpm_pkg_dup(xpm_pkg_t *pkg, xpm_pkg_t **new_ptr);
void _xpm_pkg_free(xpm_pkg_t *pkg);
void _xpm_pkg_free_trans(xpm_pkg_t *pkg);

int _xpm_pkg_validate_internal(xpm_handle_t *handle,
		const char *pkgfile, xpm_pkg_t *syncpkg, int level,
		xpm_siglist_t **sigdata, int *validation);
xpm_pkg_t *_xpm_pkg_load_internal(xpm_handle_t *handle,
		const char *pkgfile, int full);

int _xpm_pkg_cmp(const void *p1, const void *p2);
int _xpm_pkg_compare_versions(xpm_pkg_t *local_pkg, xpm_pkg_t *pkg);

xpm_pkg_xdata_t *_xpm_pkg_parse_xdata(const char *string);
void _xpm_pkg_xdata_free(xpm_pkg_xdata_t *pd);

int _xpm_pkg_check_meta(xpm_pkg_t *pkg);

#endif /* XPM_PACKAGE_H */
