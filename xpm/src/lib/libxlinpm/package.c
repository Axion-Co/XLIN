/*
 *  package.c
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
 *  Copyright (c) 2005 by Aurelien Foret <orelien@chez.com>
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

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

/* libxlinpm */
#include "package.h"
#include "xlinpm_list.h"
#include "log.h"
#include "util.h"
#include "db.h"
#include "handle.h"
#include "deps.h"

int SYMEXPORT xlinpm_pkg_free(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);

	/* Only free packages loaded in user space */
	if(pkg->origin == XLINPM_PKG_FROM_FILE) {
		_xlinpm_pkg_free(pkg);
	}

	return 0;
}

int SYMEXPORT xlinpm_pkg_checkmd5sum(xlinpm_pkg_t *pkg)
{
	char *fpath;
	int retval;

	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	/* We only inspect packages from sync repositories */
	ASSERT(pkg->origin == XLINPM_PKG_FROM_SYNCDB,
			RET_ERR(pkg->handle, XLINPM_ERR_WRONG_ARGS, -1));

	fpath = _xlinpm_filecache_find(pkg->handle, pkg->filename);

	retval = _xlinpm_test_checksum(fpath, pkg->md5sum, XLINPM_PKG_VALIDATION_MD5SUM);

	FREE(fpath);

	if(retval == 1) {
		pkg->handle->pm_errno = XLINPM_ERR_PKG_INVALID;
		retval = -1;
	}

	return retval;
}

/* Default package accessor functions. These will get overridden by any
 * backend logic that needs lazy access, such as the local database through
 * a lazy-load cache. However, the defaults will work just fine for fully-
 * populated package structures. */
static const char *_pkg_get_base(xlinpm_pkg_t *pkg)        { return pkg->base; }
static const char *_pkg_get_desc(xlinpm_pkg_t *pkg)        { return pkg->desc; }
static const char *_pkg_get_url(xlinpm_pkg_t *pkg)         { return pkg->url; }
static xlinpm_time_t _pkg_get_builddate(xlinpm_pkg_t *pkg)   { return pkg->builddate; }
static xlinpm_time_t _pkg_get_installdate(xlinpm_pkg_t *pkg) { return pkg->installdate; }
static const char *_pkg_get_packager(xlinpm_pkg_t *pkg)    { return pkg->packager; }
static const char *_pkg_get_arch(xlinpm_pkg_t *pkg)        { return pkg->arch; }
static off_t _pkg_get_isize(xlinpm_pkg_t *pkg)             { return pkg->isize; }
static xlinpm_pkgreason_t _pkg_get_reason(xlinpm_pkg_t *pkg) { return pkg->reason; }
static int _pkg_get_validation(xlinpm_pkg_t *pkg) { return pkg->validation; }
static int _pkg_has_scriptlet(xlinpm_pkg_t *pkg)           { return pkg->scriptlet; }

static xlinpm_list_t *_pkg_get_licenses(xlinpm_pkg_t *pkg)   { return pkg->licenses; }
static xlinpm_list_t *_pkg_get_groups(xlinpm_pkg_t *pkg)     { return pkg->groups; }
static xlinpm_list_t *_pkg_get_depends(xlinpm_pkg_t *pkg)    { return pkg->depends; }
static xlinpm_list_t *_pkg_get_optdepends(xlinpm_pkg_t *pkg) { return pkg->optdepends; }
static xlinpm_list_t *_pkg_get_checkdepends(xlinpm_pkg_t *pkg) { return pkg->checkdepends; }
static xlinpm_list_t *_pkg_get_makedepends(xlinpm_pkg_t *pkg) { return pkg->makedepends; }
static xlinpm_list_t *_pkg_get_conflicts(xlinpm_pkg_t *pkg)  { return pkg->conflicts; }
static xlinpm_list_t *_pkg_get_provides(xlinpm_pkg_t *pkg)   { return pkg->provides; }
static xlinpm_list_t *_pkg_get_replaces(xlinpm_pkg_t *pkg)   { return pkg->replaces; }
static xlinpm_filelist_t *_pkg_get_files(xlinpm_pkg_t *pkg)  { return &(pkg->files); }
static xlinpm_list_t *_pkg_get_backup(xlinpm_pkg_t *pkg)     { return pkg->backup; }
static xlinpm_list_t *_pkg_get_xdata(xlinpm_pkg_t *pkg)      { return pkg->xdata; }

static void *_pkg_changelog_open(xlinpm_pkg_t UNUSED *pkg)
{
	return NULL;
}

static size_t _pkg_changelog_read(void UNUSED *ptr, size_t UNUSED size,
		const xlinpm_pkg_t UNUSED *pkg, UNUSED void *fp)
{
	return 0;
}

static int _pkg_changelog_close(const xlinpm_pkg_t UNUSED *pkg,
		void UNUSED *fp)
{
	return EOF;
}

static struct archive *_pkg_mtree_open(xlinpm_pkg_t UNUSED *pkg)
{
	return NULL;
}

static int _pkg_mtree_next(const xlinpm_pkg_t UNUSED *pkg,
		struct archive UNUSED *archive, struct archive_entry UNUSED **entry)
{
	return -1;
}

static int _pkg_mtree_close(const xlinpm_pkg_t UNUSED *pkg,
		struct archive UNUSED *archive)
{
	return -1;
}

static int _pkg_force_load(xlinpm_pkg_t UNUSED *pkg) { return 0; }

/** The standard package operations struct. Get fields directly from the
 * struct itself with no abstraction layer or any type of lazy loading.
 */
const struct pkg_operations default_pkg_ops = {
	.get_base        = _pkg_get_base,
	.get_desc        = _pkg_get_desc,
	.get_url         = _pkg_get_url,
	.get_builddate   = _pkg_get_builddate,
	.get_installdate = _pkg_get_installdate,
	.get_packager    = _pkg_get_packager,
	.get_arch        = _pkg_get_arch,
	.get_isize       = _pkg_get_isize,
	.get_reason      = _pkg_get_reason,
	.get_validation  = _pkg_get_validation,
	.has_scriptlet   = _pkg_has_scriptlet,

	.get_licenses    = _pkg_get_licenses,
	.get_groups      = _pkg_get_groups,
	.get_depends     = _pkg_get_depends,
	.get_optdepends  = _pkg_get_optdepends,
	.get_checkdepends = _pkg_get_checkdepends,
	.get_makedepends = _pkg_get_makedepends,
	.get_conflicts   = _pkg_get_conflicts,
	.get_provides    = _pkg_get_provides,
	.get_replaces    = _pkg_get_replaces,
	.get_files       = _pkg_get_files,
	.get_backup      = _pkg_get_backup,
	.get_xdata       = _pkg_get_xdata,

	.changelog_open  = _pkg_changelog_open,
	.changelog_read  = _pkg_changelog_read,
	.changelog_close = _pkg_changelog_close,

	.mtree_open      = _pkg_mtree_open,
	.mtree_next      = _pkg_mtree_next,
	.mtree_close     = _pkg_mtree_close,

	.force_load      = _pkg_force_load,
};

/* Public functions for getting package information. These functions
 * delegate the hard work to the function callbacks attached to each
 * package, which depend on where the package was loaded from. */
const char SYMEXPORT *xlinpm_pkg_get_filename(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->filename;
}

const char SYMEXPORT *xlinpm_pkg_get_base(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_base(pkg);
}

xlinpm_handle_t SYMEXPORT *xlinpm_pkg_get_handle(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	return pkg->handle;
}

const char SYMEXPORT *xlinpm_pkg_get_name(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->name;
}

const char SYMEXPORT *xlinpm_pkg_get_version(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->version;
}

xlinpm_pkgfrom_t SYMEXPORT xlinpm_pkg_get_origin(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->origin;
}

const char SYMEXPORT *xlinpm_pkg_get_desc(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_desc(pkg);
}

const char SYMEXPORT *xlinpm_pkg_get_url(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_url(pkg);
}

xlinpm_time_t SYMEXPORT xlinpm_pkg_get_builddate(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_builddate(pkg);
}

xlinpm_time_t SYMEXPORT xlinpm_pkg_get_installdate(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_installdate(pkg);
}

const char SYMEXPORT *xlinpm_pkg_get_packager(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_packager(pkg);
}

const char SYMEXPORT *xlinpm_pkg_get_md5sum(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->md5sum;
}

const char SYMEXPORT *xlinpm_pkg_get_sha256sum(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->sha256sum;
}

const char SYMEXPORT *xlinpm_pkg_get_base64_sig(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->base64_sig;
}

int SYMEXPORT xlinpm_pkg_get_sig(xlinpm_pkg_t *pkg, unsigned char **sig, size_t *sig_len)
{
	ASSERT(pkg != NULL, return -1);

	if(pkg->base64_sig) {
		int ret = xlinpm_decode_signature(pkg->base64_sig, sig, sig_len);
		if(ret != 0) {
			RET_ERR(pkg->handle, XLINPM_ERR_SIG_INVALID, -1);
		}
		return 0;
	} else {
		char *pkgpath = NULL, *sigpath = NULL;
		xlinpm_errno_t err;
		int ret = -1;

		pkgpath = _xlinpm_filecache_find(pkg->handle, pkg->filename);
		if(!pkgpath) {
			GOTO_ERR(pkg->handle, XLINPM_ERR_PKG_NOT_FOUND, cleanup);
		}
		sigpath = _xlinpm_sigpath(pkg->handle, pkgpath);
		if(!sigpath || _xlinpm_access(pkg->handle, NULL, sigpath, R_OK)) {
			GOTO_ERR(pkg->handle, XLINPM_ERR_SIG_MISSING, cleanup);
		}
		err = _xlinpm_read_file(sigpath, sig, sig_len);
		if(err == XLINPM_ERR_OK) {
			_xlinpm_log(pkg->handle, XLINPM_LOG_DEBUG, "found detached signature %s with size %ld\n",
				sigpath, *sig_len);
		} else {
			GOTO_ERR(pkg->handle, err, cleanup);
		}
		ret = 0;
cleanup:
		FREE(pkgpath);
		FREE(sigpath);
		return ret;
	}
}

const char SYMEXPORT *xlinpm_pkg_get_arch(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_arch(pkg);
}

off_t SYMEXPORT xlinpm_pkg_get_size(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->size;
}

off_t SYMEXPORT xlinpm_pkg_get_isize(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_isize(pkg);
}

xlinpm_pkgreason_t SYMEXPORT xlinpm_pkg_get_reason(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_reason(pkg);
}

int SYMEXPORT xlinpm_pkg_get_validation(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_validation(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_licenses(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_licenses(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_groups(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_groups(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_depends(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_depends(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_optdepends(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_optdepends(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_checkdepends(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_checkdepends(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_makedepends(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_makedepends(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_conflicts(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_conflicts(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_provides(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_provides(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_replaces(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_replaces(pkg);
}

xlinpm_filelist_t SYMEXPORT *xlinpm_pkg_get_files(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_files(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_backup(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_backup(pkg);
}

xlinpm_db_t SYMEXPORT *xlinpm_pkg_get_db(xlinpm_pkg_t *pkg)
{
	/* Sanity checks */
	ASSERT(pkg != NULL, return NULL);
	ASSERT(pkg->origin != XLINPM_PKG_FROM_FILE, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;

	return pkg->origin_data.db;
}

void SYMEXPORT *xlinpm_pkg_changelog_open(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->changelog_open(pkg);
}

size_t SYMEXPORT xlinpm_pkg_changelog_read(void *ptr, size_t size,
		const xlinpm_pkg_t *pkg, void *fp)
{
	ASSERT(pkg != NULL, return 0);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->changelog_read(ptr, size, pkg, fp);
}

int SYMEXPORT xlinpm_pkg_changelog_close(const xlinpm_pkg_t *pkg, void *fp)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->changelog_close(pkg, fp);
}

struct archive SYMEXPORT *xlinpm_pkg_mtree_open(xlinpm_pkg_t * pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->mtree_open(pkg);
}

int SYMEXPORT xlinpm_pkg_mtree_next(const xlinpm_pkg_t * pkg, struct archive *archive,
	struct archive_entry **entry)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->mtree_next(pkg, archive, entry);
}

int SYMEXPORT xlinpm_pkg_mtree_close(const xlinpm_pkg_t * pkg, struct archive *archive)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->mtree_close(pkg, archive);
}

int SYMEXPORT xlinpm_pkg_has_scriptlet(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return -1);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->has_scriptlet(pkg);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_get_xdata(xlinpm_pkg_t *pkg)
{
	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;
	return pkg->ops->get_xdata(pkg);
}

static void find_requiredby(xlinpm_pkg_t *pkg, xlinpm_db_t *db, xlinpm_list_t **reqs,
		int optional)
{
	const xlinpm_list_t *i;
	pkg->handle->pm_errno = XLINPM_ERR_OK;

	for(i = _xlinpm_db_get_pkgcache(db); i; i = i->next) {
		xlinpm_pkg_t *cachepkg = i->data;
		xlinpm_list_t *j;

		if(optional == 0) {
			j = xlinpm_pkg_get_depends(cachepkg);
		} else {
			j = xlinpm_pkg_get_optdepends(cachepkg);
		}

		for(; j; j = j->next) {
			if(_xlinpm_depcmp(pkg, j->data)) {
				const char *cachepkgname = cachepkg->name;
				if(xlinpm_list_find_str(*reqs, cachepkgname) == NULL) {
					*reqs = xlinpm_list_add(*reqs, strdup(cachepkgname));
				}
			}
		}
	}
}

static xlinpm_list_t *compute_requiredby(xlinpm_pkg_t *pkg, int optional)
{
	const xlinpm_list_t *i;
	xlinpm_list_t *reqs = NULL;
	xlinpm_db_t *db;

	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XLINPM_ERR_OK;

	if(pkg->origin == XLINPM_PKG_FROM_FILE) {
		/* The sane option; search locally for things that require this. */
		find_requiredby(pkg, pkg->handle->db_local, &reqs, optional);
	} else {
		/* We have a DB package. if it is a local package, then we should
		 * only search the local DB; else search all known sync databases. */
		db = pkg->origin_data.db;
		if(db->status & DB_STATUS_LOCAL) {
			find_requiredby(pkg, db, &reqs, optional);
		} else {
			for(i = pkg->handle->dbs_sync; i; i = i->next) {
				db = i->data;
				find_requiredby(pkg, db, &reqs, optional);
			}
			reqs = xlinpm_list_msort(reqs, xlinpm_list_count(reqs), _xlinpm_str_cmp);
		}
	}
	return reqs;
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_compute_requiredby(xlinpm_pkg_t *pkg)
{
	return compute_requiredby(pkg, 0);
}

xlinpm_list_t SYMEXPORT *xlinpm_pkg_compute_optionalfor(xlinpm_pkg_t *pkg)
{
	return compute_requiredby(pkg, 1);
}

xlinpm_file_t *_xlinpm_file_copy(xlinpm_file_t *dest,
		const xlinpm_file_t *src)
{
	STRDUP(dest->name, src->name, return NULL);
	dest->size = src->size;
	dest->mode = src->mode;

	return dest;
}

xlinpm_pkg_t *_xlinpm_pkg_new(void)
{
	xlinpm_pkg_t *pkg;

	CALLOC(pkg, 1, sizeof(xlinpm_pkg_t), return NULL);

	return pkg;
}

static xlinpm_list_t *list_depdup(xlinpm_list_t *old)
{
	xlinpm_list_t *i, *new = NULL;
	for(i = old; i; i = i->next) {
		new = xlinpm_list_add(new, _xlinpm_dep_dup(i->data));
	}
	return new;
}

/**
 * Duplicate a package data struct.
 * @param pkg the package to duplicate
 * @param new_ptr location to store duplicated package pointer
 * @return 0 on success, -1 on fatal error, 1 on non-fatal error
 */
int _xlinpm_pkg_dup(xlinpm_pkg_t *pkg, xlinpm_pkg_t **new_ptr)
{
	xlinpm_pkg_t *newpkg;
	xlinpm_list_t *i;
	int ret = 0;

	if(!pkg || !pkg->handle) {
		return -1;
	}

	if(!new_ptr) {
		RET_ERR(pkg->handle, XLINPM_ERR_WRONG_ARGS, -1);
	}

	if(pkg->ops->force_load(pkg)) {
		_xlinpm_log(pkg->handle, XLINPM_LOG_WARNING,
				_("could not fully load metadata for package %s-%s\n"),
				pkg->name, pkg->version);
		ret = 1;
		pkg->handle->pm_errno = XLINPM_ERR_PKG_INVALID;
	}

	CALLOC(newpkg, 1, sizeof(xlinpm_pkg_t), goto cleanup);

	newpkg->name_hash = pkg->name_hash;
	STRDUP(newpkg->filename, pkg->filename, goto cleanup);
	STRDUP(newpkg->base, pkg->base, goto cleanup);
	STRDUP(newpkg->name, pkg->name, goto cleanup);
	STRDUP(newpkg->version, pkg->version, goto cleanup);
	STRDUP(newpkg->desc, pkg->desc, goto cleanup);
	STRDUP(newpkg->url, pkg->url, goto cleanup);
	newpkg->builddate = pkg->builddate;
	newpkg->installdate = pkg->installdate;
	STRDUP(newpkg->packager, pkg->packager, goto cleanup);
	STRDUP(newpkg->md5sum, pkg->md5sum, goto cleanup);
	STRDUP(newpkg->sha256sum, pkg->sha256sum, goto cleanup);
	STRDUP(newpkg->arch, pkg->arch, goto cleanup);
	newpkg->size = pkg->size;
	newpkg->isize = pkg->isize;
	newpkg->scriptlet = pkg->scriptlet;
	newpkg->reason = pkg->reason;
	newpkg->validation = pkg->validation;

	newpkg->licenses   = xlinpm_list_strdup(pkg->licenses);
	newpkg->replaces   = list_depdup(pkg->replaces);
	newpkg->groups     = xlinpm_list_strdup(pkg->groups);
	for(i = pkg->backup; i; i = i->next) {
		newpkg->backup = xlinpm_list_add(newpkg->backup, _xlinpm_backup_dup(i->data));
	}
	newpkg->depends    = list_depdup(pkg->depends);
	newpkg->optdepends = list_depdup(pkg->optdepends);
	newpkg->conflicts  = list_depdup(pkg->conflicts);
	newpkg->provides   = list_depdup(pkg->provides);

	if(pkg->files.count) {
		size_t filenum;
		size_t len = sizeof(xlinpm_file_t) * pkg->files.count;
		MALLOC(newpkg->files.files, len, goto cleanup);
		for(filenum = 0; filenum < pkg->files.count; filenum++) {
			if(!_xlinpm_file_copy(newpkg->files.files + filenum,
						pkg->files.files + filenum)) {
				goto cleanup;
			}
		}
		newpkg->files.count = pkg->files.count;
	}

	/* internal */
	newpkg->infolevel = pkg->infolevel;
	newpkg->origin = pkg->origin;
	if(newpkg->origin == XLINPM_PKG_FROM_FILE) {
		STRDUP(newpkg->origin_data.file, pkg->origin_data.file, goto cleanup);
	} else {
		newpkg->origin_data.db = pkg->origin_data.db;
	}
	newpkg->ops = pkg->ops;
	newpkg->handle = pkg->handle;

	*new_ptr = newpkg;
	return ret;

cleanup:
	_xlinpm_pkg_free(newpkg);
	RET_ERR(pkg->handle, XLINPM_ERR_MEMORY, -1);
}

static void free_deplist(xlinpm_list_t *deps)
{
	xlinpm_list_free_inner(deps, (xlinpm_list_fn_free)xlinpm_dep_free);
	xlinpm_list_free(deps);
}

xlinpm_pkg_xdata_t *_xlinpm_pkg_parse_xdata(const char *string)
{
	xlinpm_pkg_xdata_t *pd;
	const char *sep;
	if(string == NULL || (sep = strchr(string, '=')) == NULL) {
		return NULL;
	}

	CALLOC(pd, 1, sizeof(xlinpm_pkg_xdata_t), return NULL);
	STRNDUP(pd->name, string, sep - string, FREE(pd); return NULL);
	STRDUP(pd->value, sep + 1, FREE(pd->name); FREE(pd); return NULL);

	return pd;
}

void _xlinpm_pkg_xdata_free(xlinpm_pkg_xdata_t *pd)
{
	if(pd) {
		free(pd->name);
		free(pd->value);
		free(pd);
	}
}

void _xlinpm_pkg_free(xlinpm_pkg_t *pkg)
{
	if(pkg == NULL) {
		return;
	}

	FREE(pkg->filename);
	FREE(pkg->base);
	FREE(pkg->name);
	FREE(pkg->version);
	FREE(pkg->desc);
	FREE(pkg->url);
	FREE(pkg->packager);
	FREE(pkg->md5sum);
	FREE(pkg->sha256sum);
	FREE(pkg->base64_sig);
	FREE(pkg->arch);

	FREELIST(pkg->licenses);
	free_deplist(pkg->replaces);
	FREELIST(pkg->groups);
	if(pkg->files.count) {
		size_t i;
		for(i = 0; i < pkg->files.count; i++) {
			FREE(pkg->files.files[i].name);
		}
		free(pkg->files.files);
	}
	xlinpm_list_free_inner(pkg->backup, (xlinpm_list_fn_free)_xlinpm_backup_free);
	xlinpm_list_free(pkg->backup);
	xlinpm_list_free_inner(pkg->xdata, (xlinpm_list_fn_free)_xlinpm_pkg_xdata_free);
	xlinpm_list_free(pkg->xdata);
	free_deplist(pkg->depends);
	free_deplist(pkg->optdepends);
	free_deplist(pkg->checkdepends);
	free_deplist(pkg->makedepends);
	free_deplist(pkg->conflicts);
	free_deplist(pkg->provides);
	xlinpm_list_free(pkg->removes);
	_xlinpm_pkg_free(pkg->oldpkg);

	if(pkg->origin == XLINPM_PKG_FROM_FILE) {
		FREE(pkg->origin_data.file);
	}
	FREE(pkg);
}

/* This function should be used when removing a target from upgrade/sync target list
 * Case 1: If pkg is a loaded package file (XLINPM_PKG_FROM_FILE), it will be freed.
 * Case 2: If pkg is a pkgcache entry (XLINPM_PKG_FROM_CACHE), it won't be freed,
 *         only the transaction specific fields of pkg will be freed.
 */
void _xlinpm_pkg_free_trans(xlinpm_pkg_t *pkg)
{
	if(pkg == NULL) {
		return;
	}

	if(pkg->origin == XLINPM_PKG_FROM_FILE) {
		_xlinpm_pkg_free(pkg);
		return;
	}

	xlinpm_list_free(pkg->removes);
	pkg->removes = NULL;
	_xlinpm_pkg_free(pkg->oldpkg);
	pkg->oldpkg = NULL;
}

/* Is spkg an upgrade for localpkg? */
int _xlinpm_pkg_compare_versions(xlinpm_pkg_t *spkg, xlinpm_pkg_t *localpkg)
{
	return xlinpm_pkg_vercmp(spkg->version, localpkg->version);
}

/* Helper function for comparing packages
 */
int _xlinpm_pkg_cmp(const void *p1, const void *p2)
{
	const xlinpm_pkg_t *pkg1 = p1;
	const xlinpm_pkg_t *pkg2 = p2;
	return strcmp(pkg1->name, pkg2->name);
}

/* Test for existence of a package in a xlinpm_list_t*
 * of xlinpm_pkg_t*
 */
xlinpm_pkg_t SYMEXPORT *xlinpm_pkg_find(xlinpm_list_t *haystack, const char *needle)
{
	xlinpm_list_t *lp;
	unsigned long needle_hash;

	if(needle == NULL || haystack == NULL) {
		return NULL;
	}

	needle_hash = _xlinpm_hash_sdbm(needle);

	for(lp = haystack; lp; lp = lp->next) {
		xlinpm_pkg_t *info = lp->data;

		if(info) {
			if(info->name_hash != needle_hash) {
				continue;
			}

			/* finally: we had hash match, verify string match */
			if(strcmp(info->name, needle) == 0) {
				return info;
			}
		}
	}
	return NULL;
}

int SYMEXPORT xlinpm_pkg_should_ignore(xlinpm_handle_t *handle, xlinpm_pkg_t *pkg)
{
	xlinpm_list_t *groups = NULL;

	/* first see if the package is ignored */
	if(xlinpm_list_find(handle->ignorepkg, pkg->name, _xlinpm_fnmatch)) {
		return 1;
	}

	/* next see if the package is in a group that is ignored */
	for(groups = xlinpm_pkg_get_groups(pkg); groups; groups = groups->next) {
		char *grp = groups->data;
		if(xlinpm_list_find(handle->ignoregroup, grp, _xlinpm_fnmatch)) {
			return 1;
		}
	}

	return 0;
}

/* check that package metadata meets our requirements */
int _xlinpm_pkg_check_meta(xlinpm_pkg_t *pkg)
{
	char *c;
	int error_found = 0;

#define EPKGMETA(error) do { \
	error_found = -1; \
	_xlinpm_log(pkg->handle, XLINPM_LOG_ERROR, error, pkg->name, pkg->version); \
} while(0)

	/* sanity check */
	if(pkg->handle == NULL) {
		return -1;
	}

	/* immediate bail if package doesn't have name or version */
	if(pkg->name == NULL || pkg->name[0] == '\0'
			|| pkg->version == NULL || pkg->version[0] == '\0') {
		_xlinpm_log(pkg->handle, XLINPM_LOG_ERROR,
				_("invalid package metadata (name or version missing)"));
		return -1;
	}

	if(pkg->name[0] == '-' || pkg->name[0] == '.') {
		EPKGMETA(_("invalid metadata for package %s-%s "
					"(package name cannot start with '.' or '-')\n"));
	}
	if(_xlinpm_fnmatch(pkg->name, "[![:alnum:]+_.@-]") == 0) {
		EPKGMETA(_("invalid metadata for package %s-%s "
					"(package name contains invalid characters)\n"));
	}

	/* multiple '-' in pkgver can cause local db entries for different packages
	 * to overlap (e.g. foo-1=2-3 and foo=1-2-3 both give foo-1-2-3) */
	if((c = strchr(pkg->version, '-')) && (strchr(c + 1, '-'))) {
		EPKGMETA(_("invalid metadata for package %s-%s "
					"(package version contains invalid characters)\n"));
	}
	if(strchr(pkg->version, '/')) {
		EPKGMETA(_("invalid metadata for package %s-%s "
					"(package version contains invalid characters)\n"));
	}

	/* local db entry is <pkgname>-<pkgver> */
	if(strlen(pkg->name) + strlen(pkg->version) + 1 > NAME_MAX) {
		EPKGMETA(_("invalid metadata for package %s-%s "
					"(package name and version too long)\n"));
	}

#undef EPKGMETA

	return error_found;
}
