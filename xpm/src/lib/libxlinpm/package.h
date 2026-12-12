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
#ifndef XLINPM_PACKAGE_H
#define XLINPM_PACKAGE_H

#include <sys/types.h> /* off_t */

/* libarchive */
#include <archive.h>
#include <archive_entry.h>

#include "xlinpm.h"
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
	const char *(*get_base) (xlinpm_pkg_t *);
	const char *(*get_desc) (xlinpm_pkg_t *);
	const char *(*get_url) (xlinpm_pkg_t *);
	xlinpm_time_t (*get_builddate) (xlinpm_pkg_t *);
	xlinpm_time_t (*get_installdate) (xlinpm_pkg_t *);
	const char *(*get_packager) (xlinpm_pkg_t *);
	const char *(*get_arch) (xlinpm_pkg_t *);
	off_t (*get_isize) (xlinpm_pkg_t *);
	xlinpm_pkgreason_t (*get_reason) (xlinpm_pkg_t *);
	int (*get_validation) (xlinpm_pkg_t *);
	int (*has_scriptlet) (xlinpm_pkg_t *);

	xlinpm_list_t *(*get_licenses) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_groups) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_depends) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_optdepends) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_checkdepends) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_makedepends) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_conflicts) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_provides) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_replaces) (xlinpm_pkg_t *);
	xlinpm_filelist_t *(*get_files) (xlinpm_pkg_t *);
	xlinpm_list_t *(*get_backup) (xlinpm_pkg_t *);

	xlinpm_list_t *(*get_xdata) (xlinpm_pkg_t *);

	void *(*changelog_open) (xlinpm_pkg_t *);
	size_t (*changelog_read) (void *, size_t, const xlinpm_pkg_t *, void *);
	int (*changelog_close) (const xlinpm_pkg_t *, void *);

	struct archive *(*mtree_open) (xlinpm_pkg_t *);
	int (*mtree_next) (const xlinpm_pkg_t *, struct archive *, struct archive_entry **);
	int (*mtree_close) (const xlinpm_pkg_t *, struct archive *);

	int (*force_load) (xlinpm_pkg_t *);
};

/** The standard package operations struct. get fields directly from the
 * struct itself with no abstraction layer or any type of lazy loading.
 * The actual definition is in package.c so it can have access to the
 * default accessor functions which are defined there.
 */
extern const struct pkg_operations default_pkg_ops;

struct _xlinpm_pkg_t {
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

	xlinpm_time_t builddate;
	xlinpm_time_t installdate;

	off_t size;
	off_t isize;
	off_t download_size;

	xlinpm_handle_t *handle;

	xlinpm_list_t *licenses;
	xlinpm_list_t *replaces;
	xlinpm_list_t *groups;
	xlinpm_list_t *backup;
	xlinpm_list_t *depends;
	xlinpm_list_t *optdepends;
	xlinpm_list_t *checkdepends;
	xlinpm_list_t *makedepends;
	xlinpm_list_t *conflicts;
	xlinpm_list_t *provides;
	xlinpm_list_t *removes; /* in transaction targets only */
	xlinpm_pkg_t *oldpkg; /* in transaction targets only */

	const struct pkg_operations *ops;

	xlinpm_filelist_t files;

	/* origin == PKG_FROM_FILE, use pkg->origin_data.file
	 * origin == PKG_FROM_*DB, use pkg->origin_data.db */
	union {
		xlinpm_db_t *db;
		char *file;
	} origin_data;

	xlinpm_pkgfrom_t origin;
	xlinpm_pkgreason_t reason;
	int scriptlet;

	xlinpm_list_t *xdata;

	/* Bitfield from xlinpm_dbinfrq_t */
	int infolevel;
	/* Bitfield from xlinpm_pkgvalidation_t */
	int validation;
};

xlinpm_file_t *_xlinpm_file_copy(xlinpm_file_t *dest, const xlinpm_file_t *src);

xlinpm_pkg_t *_xlinpm_pkg_new(void);
int _xlinpm_pkg_dup(xlinpm_pkg_t *pkg, xlinpm_pkg_t **new_ptr);
void _xlinpm_pkg_free(xlinpm_pkg_t *pkg);
void _xlinpm_pkg_free_trans(xlinpm_pkg_t *pkg);

int _xlinpm_pkg_validate_internal(xlinpm_handle_t *handle,
		const char *pkgfile, xlinpm_pkg_t *syncpkg, int level,
		xlinpm_siglist_t **sigdata, int *validation);
xlinpm_pkg_t *_xlinpm_pkg_load_internal(xlinpm_handle_t *handle,
		const char *pkgfile, int full);

int _xlinpm_pkg_cmp(const void *p1, const void *p2);
int _xlinpm_pkg_compare_versions(xlinpm_pkg_t *local_pkg, xlinpm_pkg_t *pkg);

xlinpm_pkg_xdata_t *_xlinpm_pkg_parse_xdata(const char *string);
void _xlinpm_pkg_xdata_free(xlinpm_pkg_xdata_t *pd);

int _xlinpm_pkg_check_meta(xlinpm_pkg_t *pkg);

#endif /* XLINPM_PACKAGE_H */
