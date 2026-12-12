/*
 *  handle.c
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
 *  Copyright (c) 2005 by Aurelien Foret <orelien@chez.com>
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

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <sys/types.h>
#include <syslog.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pwd.h>

/* libxlinpm */
#include "handle.h"
#include "xlinpm_list.h"
#include "util.h"
#include "log.h"
#include "trans.h"
#include "xlinpm.h"
#include "deps.h"

xlinpm_handle_t *_xlinpm_handle_new(void)
{
	xlinpm_handle_t *handle;

	CALLOC(handle, 1, sizeof(xlinpm_handle_t), return NULL);
	handle->lockfd = -1;

	return handle;
}

/* free all in-memory resources */
void _xlinpm_handle_free(xlinpm_handle_t *handle)
{
	xlinpm_list_t *i;
	xlinpm_db_t *db;

	if(handle == NULL) {
		return;
	}

	/* close local database */
	if((db = handle->db_local)) {
		db->ops->unregister(db);
	}

	/* unregister all sync dbs */
	for(i = handle->dbs_sync; i; i = i->next) {
		db = i->data;
		db->ops->unregister(db);
	}
	xlinpm_list_free(handle->dbs_sync);

	/* close logfile */
	if(handle->logstream) {
		fclose(handle->logstream);
		handle->logstream = NULL;
	}
	if(handle->usesyslog) {
		handle->usesyslog = 0;
		closelog();
	}

#ifdef HAVE_LIBGPGME
	FREELIST(handle->known_keys);
#endif

#ifdef HAVE_LIBCURL
	curl_multi_cleanup(handle->curlm);
	curl_global_cleanup();
	FREELIST(handle->server_errors);
#endif

	/* free memory */
	_xlinpm_trans_free(handle->trans);
	FREE(handle->root);
	FREE(handle->dbpath);
	FREE(handle->dbext);
	FREELIST(handle->cachedirs);
	FREELIST(handle->hookdirs);
	FREE(handle->logfile);
	FREE(handle->lockfile);
	FREELIST(handle->architectures);
	FREE(handle->gpgdir);
	FREE(handle->sandboxuser);
	FREELIST(handle->noupgrade);
	FREELIST(handle->noextract);
	FREELIST(handle->ignorepkg);
	FREELIST(handle->ignoregroup);
	FREELIST(handle->overwrite_files);

	xlinpm_list_free_inner(handle->assumeinstalled, (xlinpm_list_fn_free)xlinpm_dep_free);
	xlinpm_list_free(handle->assumeinstalled);

	FREE(handle);
}

/** Lock the database */
int _xlinpm_handle_lock(xlinpm_handle_t *handle)
{
	char *dir, *ptr;

	ASSERT(handle->lockfile != NULL, return -1);
	ASSERT(handle->lockfd < 0, return 0);

	/* create the dir of the lockfile first */
	STRDUP(dir, handle->lockfile, return -1);
	ptr = strrchr(dir, '/');
	if(ptr) {
		*ptr = '\0';
	}
	if(_xlinpm_makepath(dir)) {
		FREE(dir);
		return -1;
	}
	FREE(dir);

	do {
		handle->lockfd = open(handle->lockfile, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0000);
	} while(handle->lockfd == -1 && errno == EINTR);

	return (handle->lockfd >= 0 ? 0 : -1);
}

int SYMEXPORT xlinpm_unlock(xlinpm_handle_t *handle)
{
	ASSERT(handle != NULL, return -1);
	ASSERT(handle->lockfile != NULL, return 0);
	ASSERT(handle->lockfd >= 0, return 0);

	close(handle->lockfd);
	handle->lockfd = -1;

	if(unlink(handle->lockfile) != 0) {
		RET_ERR_ASYNC_SAFE(handle, XLINPM_ERR_SYSTEM, -1);
	} else {
		return 0;
	}
}

int _xlinpm_handle_unlock(xlinpm_handle_t *handle)
{
	if(xlinpm_unlock(handle) != 0) {
		if(errno == ENOENT) {
			_xlinpm_log(handle, XLINPM_LOG_WARNING,
					_("lock file missing %s\n"), handle->lockfile);
			xlinpm_logaction(handle, XLINPM_CALLER_PREFIX,
					"warning: lock file missing %s\n", handle->lockfile);
			return 0;
		} else {
			_xlinpm_log(handle, XLINPM_LOG_WARNING,
					_("could not remove lock file %s\n"), handle->lockfile);
			xlinpm_logaction(handle, XLINPM_CALLER_PREFIX,
					"warning: could not remove lock file %s\n", handle->lockfile);
			return -1;
		}
	}

	return 0;
}


xlinpm_cb_log SYMEXPORT xlinpm_option_get_logcb(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->logcb;
}

void SYMEXPORT *xlinpm_option_get_logcb_ctx(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->logcb_ctx;
}

xlinpm_cb_download SYMEXPORT xlinpm_option_get_dlcb(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->dlcb;
}

void SYMEXPORT *xlinpm_option_get_dlcb_ctx(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->dlcb_ctx;
}

xlinpm_cb_fetch SYMEXPORT xlinpm_option_get_fetchcb(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->fetchcb;
}

void SYMEXPORT *xlinpm_option_get_fetchcb_ctx(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->fetchcb_ctx;
}

xlinpm_cb_event SYMEXPORT xlinpm_option_get_eventcb(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->eventcb;
}

void SYMEXPORT *xlinpm_option_get_eventcb_ctx(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->eventcb_ctx;
}

xlinpm_cb_question SYMEXPORT xlinpm_option_get_questioncb(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->questioncb;
}

void SYMEXPORT *xlinpm_option_get_questioncb_ctx(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->questioncb_ctx;
}

xlinpm_cb_progress SYMEXPORT xlinpm_option_get_progresscb(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->progresscb;
}

void SYMEXPORT *xlinpm_option_get_progresscb_ctx(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->progresscb_ctx;
}

const char SYMEXPORT *xlinpm_option_get_root(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->root;
}

const char SYMEXPORT *xlinpm_option_get_dbpath(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->dbpath;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_hookdirs(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->hookdirs;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_cachedirs(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->cachedirs;
}

const char SYMEXPORT *xlinpm_option_get_logfile(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->logfile;
}

const char SYMEXPORT *xlinpm_option_get_lockfile(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->lockfile;
}

const char SYMEXPORT *xlinpm_option_get_gpgdir(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->gpgdir;
}

const char SYMEXPORT *xlinpm_option_get_sandboxuser(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->sandboxuser;
}

int SYMEXPORT xlinpm_option_get_usesyslog(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	return handle->usesyslog;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_noupgrades(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->noupgrade;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_noextracts(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->noextract;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_ignorepkgs(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->ignorepkg;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_ignoregroups(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->ignoregroup;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_overwrite_files(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->overwrite_files;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_assumeinstalled(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->assumeinstalled;
}

xlinpm_list_t SYMEXPORT *xlinpm_option_get_architectures(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->architectures;
}

int SYMEXPORT xlinpm_option_get_checkspace(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	return handle->checkspace;
}

const char SYMEXPORT *xlinpm_option_get_dbext(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->dbext;
}

int SYMEXPORT xlinpm_option_get_parallel_downloads(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	return handle->parallel_downloads;
}

int SYMEXPORT xlinpm_option_set_logcb(xlinpm_handle_t *handle, xlinpm_cb_log cb, void *ctx)
{
	CHECK_HANDLE(handle, return -1);
	handle->logcb = cb;
	handle->logcb_ctx = ctx;
	return 0;
}

int SYMEXPORT xlinpm_option_set_dlcb(xlinpm_handle_t *handle, xlinpm_cb_download cb, void *ctx)
{
	CHECK_HANDLE(handle, return -1);
	handle->dlcb = cb;
	handle->dlcb_ctx = ctx;
	return 0;
}

int SYMEXPORT xlinpm_option_set_fetchcb(xlinpm_handle_t *handle, xlinpm_cb_fetch cb, void *ctx)
{
	CHECK_HANDLE(handle, return -1);
	handle->fetchcb = cb;
	handle->fetchcb_ctx = ctx;
	return 0;
}

int SYMEXPORT xlinpm_option_set_eventcb(xlinpm_handle_t *handle, xlinpm_cb_event cb, void *ctx)
{
	CHECK_HANDLE(handle, return -1);
	handle->eventcb = cb;
	handle->eventcb_ctx = ctx;
	return 0;
}

int SYMEXPORT xlinpm_option_set_questioncb(xlinpm_handle_t *handle, xlinpm_cb_question cb, void *ctx)
{
	CHECK_HANDLE(handle, return -1);
	handle->questioncb = cb;
	handle->questioncb_ctx = ctx;
	return 0;
}

int SYMEXPORT xlinpm_option_set_progresscb(xlinpm_handle_t *handle, xlinpm_cb_progress cb, void *ctx)
{
	CHECK_HANDLE(handle, return -1);
	handle->progresscb = cb;
	handle->progresscb_ctx = ctx;
	return 0;
}

static char *canonicalize_path(const char *path)
{
	char *new_path;
	size_t len;

	/* verify path ends in a '/' */
	len = strlen(path);
	if(path[len - 1] != '/') {
		len += 1;
	}
	CALLOC(new_path, len + 1, sizeof(char), return NULL);
	strcpy(new_path, path);
	new_path[len - 1] = '/';
	return new_path;
}

xlinpm_errno_t _xlinpm_set_directory_option(const char *value,
		char **storage, int must_exist)
{
	struct stat st;
	char real[PATH_MAX];
	const char *path;

	path = value;
	if(!path) {
		return XLINPM_ERR_WRONG_ARGS;
	}
	if(must_exist) {
		if(stat(path, &st) == -1 || !S_ISDIR(st.st_mode)) {
			return XLINPM_ERR_NOT_A_DIR;
		}
		if(!realpath(path, real)) {
			return XLINPM_ERR_NOT_A_DIR;
		}
		path = real;
	}

	if(*storage) {
		FREE(*storage);
	}
	*storage = canonicalize_path(path);
	if(!*storage) {
		return XLINPM_ERR_MEMORY;
	}
	return 0;
}

int SYMEXPORT xlinpm_option_add_hookdir(xlinpm_handle_t *handle, const char *hookdir)
{
	char *newhookdir;

	CHECK_HANDLE(handle, return -1);
	ASSERT(hookdir != NULL, RET_ERR(handle, XLINPM_ERR_WRONG_ARGS, -1));

	newhookdir = canonicalize_path(hookdir);
	if(!newhookdir) {
		RET_ERR(handle, XLINPM_ERR_MEMORY, -1);
	}
	handle->hookdirs = xlinpm_list_add(handle->hookdirs, newhookdir);
	_xlinpm_log(handle, XLINPM_LOG_DEBUG, "option 'hookdir' = %s\n", newhookdir);
	return 0;
}

int SYMEXPORT xlinpm_option_set_hookdirs(xlinpm_handle_t *handle, xlinpm_list_t *hookdirs)
{
	xlinpm_list_t *i;
	CHECK_HANDLE(handle, return -1);
	if(handle->hookdirs) {
		FREELIST(handle->hookdirs);
	}
	for(i = hookdirs; i; i = i->next) {
		int ret = xlinpm_option_add_hookdir(handle, i->data);
		if(ret) {
			return ret;
		}
	}
	return 0;
}

int SYMEXPORT xlinpm_option_remove_hookdir(xlinpm_handle_t *handle, const char *hookdir)
{
	char *vdata = NULL;
	char *newhookdir;
	CHECK_HANDLE(handle, return -1);
	ASSERT(hookdir != NULL, RET_ERR(handle, XLINPM_ERR_WRONG_ARGS, -1));

	newhookdir = canonicalize_path(hookdir);
	if(!newhookdir) {
		RET_ERR(handle, XLINPM_ERR_MEMORY, -1);
	}
	handle->hookdirs = xlinpm_list_remove_str(handle->hookdirs, newhookdir, &vdata);
	FREE(newhookdir);
	if(vdata != NULL) {
		FREE(vdata);
		return 1;
	}
	return 0;
}

int SYMEXPORT xlinpm_option_add_cachedir(xlinpm_handle_t *handle, const char *cachedir)
{
	char *newcachedir;

	CHECK_HANDLE(handle, return -1);
	ASSERT(cachedir != NULL, RET_ERR(handle, XLINPM_ERR_WRONG_ARGS, -1));
	/* don't stat the cachedir yet, as it may not even be needed. we can
	 * fail later if it is needed and the path is invalid. */

	newcachedir = canonicalize_path(cachedir);
	if(!newcachedir) {
		RET_ERR(handle, XLINPM_ERR_MEMORY, -1);
	}
	handle->cachedirs = xlinpm_list_add(handle->cachedirs, newcachedir);
	_xlinpm_log(handle, XLINPM_LOG_DEBUG, "option 'cachedir' = %s\n", newcachedir);
	return 0;
}

int SYMEXPORT xlinpm_option_set_cachedirs(xlinpm_handle_t *handle, xlinpm_list_t *cachedirs)
{
	xlinpm_list_t *i;
	CHECK_HANDLE(handle, return -1);
	if(handle->cachedirs) {
		FREELIST(handle->cachedirs);
	}
	for(i = cachedirs; i; i = i->next) {
		int ret = xlinpm_option_add_cachedir(handle, i->data);
		if(ret) {
			return ret;
		}
	}
	return 0;
}

int SYMEXPORT xlinpm_option_remove_cachedir(xlinpm_handle_t *handle, const char *cachedir)
{
	char *vdata = NULL;
	char *newcachedir;
	CHECK_HANDLE(handle, return -1);
	ASSERT(cachedir != NULL, RET_ERR(handle, XLINPM_ERR_WRONG_ARGS, -1));

	newcachedir = canonicalize_path(cachedir);
	if(!newcachedir) {
		RET_ERR(handle, XLINPM_ERR_MEMORY, -1);
	}
	handle->cachedirs = xlinpm_list_remove_str(handle->cachedirs, newcachedir, &vdata);
	FREE(newcachedir);
	if(vdata != NULL) {
		FREE(vdata);
		return 1;
	}
	return 0;
}

int SYMEXPORT xlinpm_option_set_logfile(xlinpm_handle_t *handle, const char *logfile)
{
	char *oldlogfile = handle->logfile;

	CHECK_HANDLE(handle, return -1);
	if(!logfile) {
		handle->pm_errno = XLINPM_ERR_WRONG_ARGS;
		return -1;
	}

	STRDUP(handle->logfile, logfile, RET_ERR(handle, XLINPM_ERR_MEMORY, -1));

	/* free the old logfile path string, and close the stream so logaction
	 * will reopen a new stream on the new logfile */
	if(oldlogfile) {
		FREE(oldlogfile);
	}
	if(handle->logstream) {
		fclose(handle->logstream);
		handle->logstream = NULL;
	}
	_xlinpm_log(handle, XLINPM_LOG_DEBUG, "option 'logfile' = %s\n", handle->logfile);
	return 0;
}

int SYMEXPORT xlinpm_option_set_gpgdir(xlinpm_handle_t *handle, const char *gpgdir)
{
	int err;
	CHECK_HANDLE(handle, return -1);
	if((err = _xlinpm_set_directory_option(gpgdir, &(handle->gpgdir), 0))) {
		RET_ERR(handle, err, -1);
	}
	_xlinpm_log(handle, XLINPM_LOG_DEBUG, "option 'gpgdir' = %s\n", handle->gpgdir);
	return 0;
}

int SYMEXPORT xlinpm_option_set_sandboxuser(xlinpm_handle_t *handle, const char *sandboxuser)
{
	struct passwd const *pw = NULL;
	CHECK_HANDLE(handle, return -1);
	if(handle->sandboxuser) {
		FREE(handle->sandboxuser);
	}

	if(sandboxuser != NULL) {
		pw = getpwnam(sandboxuser);
		if(pw == NULL) {
			_xlinpm_log(handle, XLINPM_LOG_DEBUG, "'sandboxuser' (%s) does not exist", sandboxuser);
			return 1;
		}
	}

	STRDUP(handle->sandboxuser, sandboxuser, RET_ERR(handle, XLINPM_ERR_MEMORY, -1));

	_xlinpm_log(handle, XLINPM_LOG_DEBUG, "option 'sandboxuser' = %s\n", handle->sandboxuser);
	return 0;
}

int SYMEXPORT xlinpm_option_set_usesyslog(xlinpm_handle_t *handle, int usesyslog)
{
	CHECK_HANDLE(handle, return -1);
	handle->usesyslog = usesyslog;
	return 0;
}

static int _xlinpm_option_strlist_add(xlinpm_handle_t *handle, xlinpm_list_t **list, const char *str)
{
	char *dup;
	CHECK_HANDLE(handle, return -1);
	STRDUP(dup, str, RET_ERR(handle, XLINPM_ERR_MEMORY, -1));
	*list = xlinpm_list_add(*list, dup);
	return 0;
}

static int _xlinpm_option_strlist_set(xlinpm_handle_t *handle, xlinpm_list_t **list, xlinpm_list_t *newlist)
{
	CHECK_HANDLE(handle, return -1);
	FREELIST(*list);
	*list = xlinpm_list_strdup(newlist);
	return 0;
}

static int _xlinpm_option_strlist_rem(xlinpm_handle_t *handle, xlinpm_list_t **list, const char *str)
{
	char *vdata = NULL;
	CHECK_HANDLE(handle, return -1);
	*list = xlinpm_list_remove_str(*list, str, &vdata);
	if(vdata != NULL) {
		FREE(vdata);
		return 1;
	}
	return 0;
}

int SYMEXPORT xlinpm_option_add_noupgrade(xlinpm_handle_t *handle, const char *pkg)
{
	return _xlinpm_option_strlist_add(handle, &(handle->noupgrade), pkg);
}

int SYMEXPORT xlinpm_option_set_noupgrades(xlinpm_handle_t *handle, xlinpm_list_t *noupgrade)
{
	return _xlinpm_option_strlist_set(handle, &(handle->noupgrade), noupgrade);
}

int SYMEXPORT xlinpm_option_remove_noupgrade(xlinpm_handle_t *handle, const char *pkg)
{
	return _xlinpm_option_strlist_rem(handle, &(handle->noupgrade), pkg);
}

int SYMEXPORT xlinpm_option_match_noupgrade(xlinpm_handle_t *handle, const char *path)
{
	return _xlinpm_fnmatch_patterns(handle->noupgrade, path);
}

int SYMEXPORT xlinpm_option_add_noextract(xlinpm_handle_t *handle, const char *path)
{
	return _xlinpm_option_strlist_add(handle, &(handle->noextract), path);
}

int SYMEXPORT xlinpm_option_set_noextracts(xlinpm_handle_t *handle, xlinpm_list_t *noextract)
{
	return _xlinpm_option_strlist_set(handle, &(handle->noextract), noextract);
}

int SYMEXPORT xlinpm_option_remove_noextract(xlinpm_handle_t *handle, const char *path)
{
	return _xlinpm_option_strlist_rem(handle, &(handle->noextract), path);
}

int SYMEXPORT xlinpm_option_match_noextract(xlinpm_handle_t *handle, const char *path)
{
	return _xlinpm_fnmatch_patterns(handle->noextract, path);
}

int SYMEXPORT xlinpm_option_add_ignorepkg(xlinpm_handle_t *handle, const char *pkg)
{
	return _xlinpm_option_strlist_add(handle, &(handle->ignorepkg), pkg);
}

int SYMEXPORT xlinpm_option_set_ignorepkgs(xlinpm_handle_t *handle, xlinpm_list_t *ignorepkgs)
{
	return _xlinpm_option_strlist_set(handle, &(handle->ignorepkg), ignorepkgs);
}

int SYMEXPORT xlinpm_option_remove_ignorepkg(xlinpm_handle_t *handle, const char *pkg)
{
	return _xlinpm_option_strlist_rem(handle, &(handle->ignorepkg), pkg);
}

int SYMEXPORT xlinpm_option_add_ignoregroup(xlinpm_handle_t *handle, const char *grp)
{
	return _xlinpm_option_strlist_add(handle, &(handle->ignoregroup), grp);
}

int SYMEXPORT xlinpm_option_set_ignoregroups(xlinpm_handle_t *handle, xlinpm_list_t *ignoregrps)
{
	return _xlinpm_option_strlist_set(handle, &(handle->ignoregroup), ignoregrps);
}

int SYMEXPORT xlinpm_option_remove_ignoregroup(xlinpm_handle_t *handle, const char *grp)
{
	return _xlinpm_option_strlist_rem(handle, &(handle->ignoregroup), grp);
}

int SYMEXPORT xlinpm_option_add_overwrite_file(xlinpm_handle_t *handle, const char *glob)
{
	return _xlinpm_option_strlist_add(handle, &(handle->overwrite_files), glob);
}

int SYMEXPORT xlinpm_option_set_overwrite_files(xlinpm_handle_t *handle, xlinpm_list_t *globs)
{
	return _xlinpm_option_strlist_set(handle, &(handle->overwrite_files), globs);
}

int SYMEXPORT xlinpm_option_remove_overwrite_file(xlinpm_handle_t *handle, const char *glob)
{
	return _xlinpm_option_strlist_rem(handle, &(handle->overwrite_files), glob);
}

int SYMEXPORT xlinpm_option_add_assumeinstalled(xlinpm_handle_t *handle, const xlinpm_depend_t *dep)
{
	xlinpm_depend_t *depcpy;
	CHECK_HANDLE(handle, return -1);
	ASSERT(dep->mod == XLINPM_DEP_MOD_EQ || dep->mod == XLINPM_DEP_MOD_ANY,
			RET_ERR(handle, XLINPM_ERR_WRONG_ARGS, -1));
	ASSERT((depcpy = _xlinpm_dep_dup(dep)), RET_ERR(handle, XLINPM_ERR_MEMORY, -1));

	/* fill in name_hash in case dep was built by hand */
	depcpy->name_hash = _xlinpm_hash_sdbm(dep->name);
	handle->assumeinstalled = xlinpm_list_add(handle->assumeinstalled, depcpy);
	return 0;
}

int SYMEXPORT xlinpm_option_set_assumeinstalled(xlinpm_handle_t *handle, xlinpm_list_t *deps)
{
	CHECK_HANDLE(handle, return -1);
	if(handle->assumeinstalled) {
		xlinpm_list_free_inner(handle->assumeinstalled, (xlinpm_list_fn_free)xlinpm_dep_free);
		xlinpm_list_free(handle->assumeinstalled);
		handle->assumeinstalled = NULL;
	}
	while(deps) {
		if(xlinpm_option_add_assumeinstalled(handle, deps->data) != 0) {
			return -1;
		}
		deps = deps->next;
	}
	return 0;
}

static int assumeinstalled_cmp(const void *d1, const void *d2)
{
	const xlinpm_depend_t *dep1 = d1;
	const xlinpm_depend_t *dep2 = d2;

	if(dep1->name_hash != dep2->name_hash
			|| strcmp(dep1->name, dep2->name) != 0) {
		return -1;
	}

	if(dep1->version && dep2->version
			&& strcmp(dep1->version, dep2->version) == 0) {
		return 0;
	}

	if(dep1->version == NULL && dep2->version == NULL) {
		return 0;
	}


	return -1;
}

int SYMEXPORT xlinpm_option_remove_assumeinstalled(xlinpm_handle_t *handle, const xlinpm_depend_t *dep)
{
	xlinpm_depend_t *vdata = NULL;
	CHECK_HANDLE(handle, return -1);

	handle->assumeinstalled = xlinpm_list_remove(handle->assumeinstalled, dep, &assumeinstalled_cmp, (void **)&vdata);
	if(vdata != NULL) {
		xlinpm_dep_free(vdata);
		return 1;
	}

	return 0;
}

int SYMEXPORT xlinpm_option_add_architecture(xlinpm_handle_t *handle, const char *arch)
{
	handle->architectures = xlinpm_list_add(handle->architectures, strdup(arch));
	return 0;
}

int SYMEXPORT xlinpm_option_set_architectures(xlinpm_handle_t *handle, xlinpm_list_t *arches)
{
	CHECK_HANDLE(handle, return -1);
	if(handle->architectures) FREELIST(handle->architectures);
	handle->architectures = xlinpm_list_strdup(arches);
	return 0;
}

int SYMEXPORT xlinpm_option_remove_architecture(xlinpm_handle_t *handle, const char *arch)
{
	char *vdata = NULL;
	CHECK_HANDLE(handle, return -1);
	handle->architectures = xlinpm_list_remove_str(handle->architectures, arch, &vdata);
	if(vdata != NULL) {
		FREE(vdata);
		return 1;
	}
	return 0;
}

xlinpm_db_t SYMEXPORT *xlinpm_get_localdb(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->db_local;
}

xlinpm_list_t SYMEXPORT *xlinpm_get_syncdbs(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return NULL);
	return handle->dbs_sync;
}

int SYMEXPORT xlinpm_option_set_checkspace(xlinpm_handle_t *handle, int checkspace)
{
	CHECK_HANDLE(handle, return -1);
	handle->checkspace = checkspace;
	return 0;
}

int SYMEXPORT xlinpm_option_set_dbext(xlinpm_handle_t *handle, const char *dbext)
{
	CHECK_HANDLE(handle, return -1);
	ASSERT(dbext, RET_ERR(handle, XLINPM_ERR_WRONG_ARGS, -1));

	if(handle->dbext) {
		FREE(handle->dbext);
	}

	STRDUP(handle->dbext, dbext, RET_ERR(handle, XLINPM_ERR_MEMORY, -1));

	_xlinpm_log(handle, XLINPM_LOG_DEBUG, "option 'dbext' = %s\n", handle->dbext);
	return 0;
}

int SYMEXPORT xlinpm_option_set_default_siglevel(xlinpm_handle_t *handle,
		int level)
{
	CHECK_HANDLE(handle, return -1);
	if(level == XLINPM_SIG_USE_DEFAULT) {
		RET_ERR(handle, XLINPM_ERR_WRONG_ARGS, -1);
	}
#ifdef HAVE_LIBGPGME
	handle->siglevel = level;
#else
	if(level != 0) {
		RET_ERR(handle, XLINPM_ERR_MISSING_CAPABILITY_SIGNATURES, -1);
	}
#endif
	return 0;
}

int SYMEXPORT xlinpm_option_get_default_siglevel(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	return handle->siglevel;
}

int SYMEXPORT xlinpm_option_set_local_file_siglevel(xlinpm_handle_t *handle,
		int level)
{
	CHECK_HANDLE(handle, return -1);
#ifdef HAVE_LIBGPGME
	handle->localfilesiglevel = level;
#else
	if(level != 0 && level != XLINPM_SIG_USE_DEFAULT) {
		RET_ERR(handle, XLINPM_ERR_MISSING_CAPABILITY_SIGNATURES, -1);
	}
#endif
	return 0;
}

int SYMEXPORT xlinpm_option_get_local_file_siglevel(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	if(handle->localfilesiglevel & XLINPM_SIG_USE_DEFAULT) {
		return handle->siglevel;
	} else {
		return handle->localfilesiglevel;
	}
}

int SYMEXPORT xlinpm_option_set_remote_file_siglevel(xlinpm_handle_t *handle,
		int level)
{
	CHECK_HANDLE(handle, return -1);
#ifdef HAVE_LIBGPGME
	handle->remotefilesiglevel = level;
#else
	if(level != 0 && level != XLINPM_SIG_USE_DEFAULT) {
		RET_ERR(handle, XLINPM_ERR_MISSING_CAPABILITY_SIGNATURES, -1);
	}
#endif
	return 0;
}

int SYMEXPORT xlinpm_option_get_remote_file_siglevel(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	if(handle->remotefilesiglevel & XLINPM_SIG_USE_DEFAULT) {
		return handle->siglevel;
	} else {
		return handle->remotefilesiglevel;
	}
}

int SYMEXPORT xlinpm_option_get_disable_dl_timeout(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	return handle->disable_dl_timeout;
}

int SYMEXPORT xlinpm_option_set_disable_dl_timeout(xlinpm_handle_t *handle,
		unsigned short disable_dl_timeout)
{
	CHECK_HANDLE(handle, return -1);
	handle->disable_dl_timeout = disable_dl_timeout;
	return 0;
}

int SYMEXPORT xlinpm_option_set_parallel_downloads(xlinpm_handle_t *handle,
		unsigned int num_streams)
{
	CHECK_HANDLE(handle, return -1);
	ASSERT(num_streams >= 1, RET_ERR(handle, XLINPM_ERR_WRONG_ARGS, -1));
	handle->parallel_downloads = num_streams;
	return 0;
}

int SYMEXPORT xlinpm_option_get_disable_sandbox_filesystem(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	return handle->disable_sandbox_filesystem;
}

int SYMEXPORT xlinpm_option_set_disable_sandbox_filesystem(xlinpm_handle_t *handle,
		unsigned short disable_sandbox_filesystem)
{
	CHECK_HANDLE(handle, return -1);
	handle->disable_sandbox_filesystem = disable_sandbox_filesystem;
	return 0;
}

int SYMEXPORT xlinpm_option_get_disable_sandbox_syscalls(xlinpm_handle_t *handle)
{
	CHECK_HANDLE(handle, return -1);
	return handle->disable_sandbox_syscalls;
}

int SYMEXPORT xlinpm_option_set_disable_sandbox_syscalls(xlinpm_handle_t *handle,
		unsigned short disable_sandbox_syscalls)
{
	CHECK_HANDLE(handle, return -1);
	handle->disable_sandbox_syscalls = disable_sandbox_syscalls;
	return 0;
}
