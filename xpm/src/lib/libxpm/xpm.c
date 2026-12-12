/*
 *  xpm.c
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
 *  Copyright (c) 2005 by Aurelien Foret <orelien@chez.com>
 *  Copyright (c) 2005 by Christian Hamar <krics@linuxforum.hu>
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

#include <unistd.h>

#ifdef HAVE_LIBCURL
#include <curl/curl.h>
#endif

/* libxpm */
#include "xpm.h"
#include "xpm_list.h"
#include "handle.h"
#include "log.h"
#include "util.h"

xpm_handle_t SYMEXPORT *xpm_initialize(const char *root, const char *dbpath,
		xpm_errno_t *err)
{
	xpm_errno_t myerr;
	const char *lf = "db.lck";
	char *hookdir;
	size_t hookdirlen, lockfilelen;
	xpm_handle_t *myhandle = _xpm_handle_new();

	if(myhandle == NULL) {
		goto nomem;
	}
	if((myerr = _xpm_set_directory_option(root, &(myhandle->root), 1))) {
		goto cleanup;
	}
	if((myerr = _xpm_set_directory_option(dbpath, &(myhandle->dbpath), 1))) {
		goto cleanup;
	}

	/* to concatenate myhandle->root (ends with a slash) with SYSHOOKDIR (starts
	 * with a slash) correctly, we skip SYSHOOKDIR[0]; the regular +1 therefore
	 * disappears from the allocation */
	hookdirlen = strlen(myhandle->root) + strlen(SYSHOOKDIR);
	MALLOC(hookdir, hookdirlen, goto nomem);
	snprintf(hookdir, hookdirlen, "%s%s", myhandle->root, &SYSHOOKDIR[1]);
	myhandle->hookdirs = xpm_list_add(NULL, hookdir);

	/* set default database extension */
	STRDUP(myhandle->dbext, ".db", goto nomem);

	lockfilelen = strlen(myhandle->dbpath) + strlen(lf) + 1;
	MALLOC(myhandle->lockfile, lockfilelen, goto nomem);
	snprintf(myhandle->lockfile, lockfilelen, "%s%s", myhandle->dbpath, lf);

	if(_xpm_db_register_local(myhandle) == NULL) {
		myerr = myhandle->pm_errno;
		goto cleanup;
	}

	/* used for testing whether to enable features requiring root access */
	myhandle->user = getuid();

#ifdef HAVE_LIBCURL
	curl_global_init(CURL_GLOBAL_ALL);
	myhandle->curlm = curl_multi_init();
#endif

	myhandle->parallel_downloads = 1;

#ifdef ENABLE_NLS
	bindtextdomain("libxpm", LOCALEDIR);
#endif

	return myhandle;

nomem:
	myerr = XPM_ERR_MEMORY;
cleanup:
	_xpm_handle_free(myhandle);
	if(err) {
		*err = myerr;
	}
	return NULL;
}

/* check current state and free all resources including storage locks */
int SYMEXPORT xpm_release(xpm_handle_t *myhandle)
{
	CHECK_HANDLE(myhandle, return -1);
	ASSERT(myhandle->trans == NULL, RET_ERR(myhandle, XPM_ERR_TRANS_NOT_NULL, -1));

	_xpm_handle_unlock(myhandle);
	_xpm_handle_free(myhandle);

	return 0;
}

const char SYMEXPORT *xpm_version(void)
{
	return LIB_VERSION;
}

int SYMEXPORT xpm_capabilities(void)
{
	return 0
#ifdef ENABLE_NLS
		| XPM_CAPABILITY_NLS
#endif
#ifdef HAVE_LIBCURL
		| XPM_CAPABILITY_DOWNLOADER
#endif
#ifdef HAVE_LIBGPGME
		| XPM_CAPABILITY_SIGNATURES
#endif
		| 0;
}
