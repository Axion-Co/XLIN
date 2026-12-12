/*
 *  sync.c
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

#include <sys/types.h> /* off_t */
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h> /* intmax_t */
#include <unistd.h>
#include <limits.h>

/* libxpm */
#include "sync.h"
#include "xpm_list.h"
#include "log.h"
#include "package.h"
#include "db.h"
#include "deps.h"
#include "conflict.h"
#include "trans.h"
#include "add.h"
#include "util.h"
#include "handle.h"
#include "xpm.h"
#include "dload.h"
#include "remove.h"
#include "diskspace.h"
#include "signing.h"

struct keyinfo_t {
       char* uid;
       char* keyid;
};

xpm_pkg_t SYMEXPORT *xpm_sync_get_new_version(xpm_pkg_t *pkg, xpm_list_t *dbs_sync)
{
	xpm_list_t *i;
	xpm_pkg_t *spkg = NULL;

	ASSERT(pkg != NULL, return NULL);
	pkg->handle->pm_errno = XPM_ERR_OK;

	for(i = dbs_sync; !spkg && i; i = i->next) {
		xpm_db_t *db = i->data;
		spkg = _xpm_db_get_pkgfromcache(db, pkg->name);
	}

	if(spkg == NULL) {
		_xpm_log(pkg->handle, XPM_LOG_DEBUG, "'%s' not found in sync db => no upgrade\n",
				pkg->name);
		return NULL;
	}

	/* compare versions and see if spkg is an upgrade */
	if(_xpm_pkg_compare_versions(spkg, pkg) > 0) {
		_xpm_log(pkg->handle, XPM_LOG_DEBUG, "new version of '%s' found (%s => %s)\n",
					pkg->name, pkg->version, spkg->version);
		return spkg;
	}
	/* spkg is not an upgrade */
	return NULL;
}

static int check_literal(xpm_handle_t *handle, xpm_pkg_t *lpkg,
		xpm_pkg_t *spkg, int enable_downgrade)
{
	/* 1. literal was found in sdb */
	int cmp = _xpm_pkg_compare_versions(spkg, lpkg);
	if(cmp > 0) {
		_xpm_log(handle, XPM_LOG_DEBUG, "new version of '%s' found (%s => %s)\n",
				lpkg->name, lpkg->version, spkg->version);
		/* check IgnorePkg/IgnoreGroup */
		if(xpm_pkg_should_ignore(handle, spkg)
				|| xpm_pkg_should_ignore(handle, lpkg)) {
			_xpm_log(handle, XPM_LOG_WARNING, _("%s: ignoring package upgrade (%s => %s)\n"),
					lpkg->name, lpkg->version, spkg->version);
		} else {
			_xpm_log(handle, XPM_LOG_DEBUG, "adding package %s-%s to the transaction targets\n",
					spkg->name, spkg->version);
			return 1;
		}
	} else if(cmp < 0) {
		if(enable_downgrade) {
			/* check IgnorePkg/IgnoreGroup */
			if(xpm_pkg_should_ignore(handle, spkg)
					|| xpm_pkg_should_ignore(handle, lpkg)) {
				_xpm_log(handle, XPM_LOG_WARNING, _("%s: ignoring package downgrade (%s => %s)\n"),
						lpkg->name, lpkg->version, spkg->version);
			} else {
				_xpm_log(handle, XPM_LOG_WARNING, _("%s: downgrading from version %s to version %s\n"),
						lpkg->name, lpkg->version, spkg->version);
				return 1;
			}
		} else {
			xpm_db_t *sdb = xpm_pkg_get_db(spkg);
			_xpm_log(handle, XPM_LOG_WARNING, _("%s: local (%s) is newer than %s (%s)\n"),
					lpkg->name, lpkg->version, sdb->treename, spkg->version);
		}
	}
	return 0;
}

static xpm_list_t *check_replacers(xpm_handle_t *handle, xpm_pkg_t *lpkg,
		xpm_db_t *sdb)
{
	/* 2. search for replacers in sdb */
	xpm_list_t *replacers = NULL;
	xpm_list_t *k;
	_xpm_log(handle, XPM_LOG_DEBUG,
			"searching for replacements for %s in %s\n",
			lpkg->name, sdb->treename);
	for(k = _xpm_db_get_pkgcache(sdb); k; k = k->next) {
		int found = 0;
		xpm_pkg_t *spkg = k->data;
		xpm_list_t *l;
		for(l = xpm_pkg_get_replaces(spkg); l; l = l->next) {
			xpm_depend_t *replace = l->data;
			/* we only want to consider literal matches at this point. */
			if(_xpm_depcmp_literal(lpkg, replace)) {
				found = 1;
				break;
			}
		}
		if(found) {
			xpm_question_replace_t question = {
				.type = XPM_QUESTION_REPLACE_PKG,
				.replace = 0,
				.oldpkg = lpkg,
				.newpkg = spkg,
				.newdb = sdb
			};
			xpm_pkg_t *tpkg;
			/* check IgnorePkg/IgnoreGroup */
			if(xpm_pkg_should_ignore(handle, spkg)
					|| xpm_pkg_should_ignore(handle, lpkg)) {
				_xpm_log(handle, XPM_LOG_WARNING,
						_("ignoring package replacement (%s-%s => %s-%s)\n"),
						lpkg->name, lpkg->version, spkg->name, spkg->version);
				continue;
			}

			QUESTION(handle, &question);
			if(!question.replace) {
				continue;
			}

			/* If spkg is already in the target list, we append lpkg to spkg's
			 * removes list */
			tpkg = xpm_pkg_find(handle->trans->add, spkg->name);
			if(tpkg) {
				/* sanity check, multiple repos can contain spkg->name */
				if(tpkg->origin_data.db != sdb) {
					_xpm_log(handle, XPM_LOG_WARNING, _("cannot replace %s by %s\n"),
							lpkg->name, spkg->name);
					continue;
				}
				_xpm_log(handle, XPM_LOG_DEBUG, "appending %s to the removes list of %s\n",
						lpkg->name, tpkg->name);
				tpkg->removes = xpm_list_add(tpkg->removes, lpkg);
				/* check the to-be-replaced package's reason field */
				if(xpm_pkg_get_reason(lpkg) == XPM_PKG_REASON_EXPLICIT) {
					tpkg->reason = XPM_PKG_REASON_EXPLICIT;
				}
			} else {
				/* add spkg to the target list */
				/* copy over reason */
				spkg->reason = xpm_pkg_get_reason(lpkg);
				spkg->removes = xpm_list_add(NULL, lpkg);
				_xpm_log(handle, XPM_LOG_DEBUG,
						"adding package %s-%s to the transaction targets\n",
						spkg->name, spkg->version);
				replacers = xpm_list_add(replacers, spkg);
			}
		}
	}
	return replacers;
}

int SYMEXPORT xpm_sync_sysupgrade(xpm_handle_t *handle, int enable_downgrade)
{
	xpm_list_t *i, *j;
	xpm_trans_t *trans;

	CHECK_HANDLE(handle, return -1);
	trans = handle->trans;
	ASSERT(trans != NULL, RET_ERR(handle, XPM_ERR_TRANS_NULL, -1));
	ASSERT(trans->state == STATE_INITIALIZED, RET_ERR(handle, XPM_ERR_TRANS_NOT_INITIALIZED, -1));

	_xpm_log(handle, XPM_LOG_DEBUG, "checking for package upgrades\n");
	for(i = _xpm_db_get_pkgcache(handle->db_local); i; i = i->next) {
		xpm_pkg_t *lpkg = i->data;

		if(xpm_pkg_find(trans->remove, lpkg->name)) {
			_xpm_log(handle, XPM_LOG_DEBUG, "%s is marked for removal -- skipping\n", lpkg->name);
			continue;
		}

		if(xpm_pkg_find(trans->add, lpkg->name)) {
			_xpm_log(handle, XPM_LOG_DEBUG, "%s is already in the target list -- skipping\n", lpkg->name);
			continue;
		}

		/* Search for replacers then literal (if no replacer) in each sync database. */
		for(j = handle->dbs_sync; j; j = j->next) {
			xpm_db_t *sdb = j->data;
			xpm_list_t *replacers;

			if(!(sdb->usage & XPM_DB_USAGE_UPGRADE)) {
				continue;
			}

			/* Check sdb */
			replacers = check_replacers(handle, lpkg, sdb);
			if(replacers) {
				trans->add = xpm_list_join(trans->add, replacers);
				/* jump to next local package */
				break;
			} else {
				xpm_pkg_t *spkg = _xpm_db_get_pkgfromcache(sdb, lpkg->name);
				if(spkg) {
					if(check_literal(handle, lpkg, spkg, enable_downgrade)) {
						trans->add = xpm_list_add(trans->add, spkg);
					}
					/* jump to next local package */
					break;
				}
			}
		}
	}

	return 0;
}

xpm_list_t SYMEXPORT *xpm_find_group_pkgs(xpm_list_t *dbs,
		const char *name)
{
	xpm_list_t *i, *j, *pkgs = NULL, *ignorelist = NULL;

	for(i = dbs; i; i = i->next) {
		xpm_db_t *db = i->data;
		xpm_group_t *grp = xpm_db_get_group(db, name);

		if(!grp) {
			continue;
		}

		for(j = grp->packages; j; j = j->next) {
			xpm_pkg_t *pkg = j->data;
			xpm_trans_t *trans = db->handle->trans;

			if(xpm_pkg_find(ignorelist, pkg->name)) {
				continue;
			}
			if(trans != NULL && trans->flags & XPM_TRANS_FLAG_NEEDED) {
				xpm_pkg_t *local = _xpm_db_get_pkgfromcache(db->handle->db_local, pkg->name);
				if(local && _xpm_pkg_compare_versions(pkg, local) == 0) {
					/* with the NEEDED flag, packages up to date are not reinstalled */
					_xpm_log(db->handle, XPM_LOG_WARNING, _("%s-%s is up to date -- skipping\n"),
							local->name, local->version);
					ignorelist = xpm_list_add(ignorelist, pkg);
					continue;
				}
			}
			if(xpm_pkg_should_ignore(db->handle, pkg)) {
				xpm_question_install_ignorepkg_t question = {
					.type = XPM_QUESTION_INSTALL_IGNOREPKG,
					.install = 0,
					.pkg = pkg
				};
				ignorelist = xpm_list_add(ignorelist, pkg);
				QUESTION(db->handle, &question);
				if(!question.install) {
					continue;
				}
			}
			if(!xpm_pkg_find(pkgs, pkg->name)) {
				pkgs = xpm_list_add(pkgs, pkg);
			}
		}
	}
	xpm_list_free(ignorelist);
	return pkgs;
}

/** Compute the size of the files that will be downloaded to install a
 * package.
 * @param newpkg the new package to upgrade to
 */
static int compute_download_size(xpm_pkg_t *newpkg)
{
	const char *fname;
	char *fpath, *fnamepart = NULL;
	off_t size = 0;
	xpm_handle_t *handle = newpkg->handle;
	int ret = 0;
	size_t fnamepartlen = 0;

	if(newpkg->origin != XPM_PKG_FROM_SYNCDB) {
		newpkg->infolevel |= INFRQ_DSIZE;
		newpkg->download_size = 0;
		return 0;
	}

	ASSERT(newpkg->filename != NULL, RET_ERR(handle, XPM_ERR_PKG_INVALID_NAME, -1));
	fname = newpkg->filename;
	fpath = _xpm_filecache_find(handle, fname);

	/* downloaded file exists, so there's nothing to grab */
	if(fpath) {
		size = 0;
		goto finish;
	}

	fnamepartlen = strlen(fname) + 6;
	CALLOC(fnamepart, fnamepartlen, sizeof(char), return -1);
	snprintf(fnamepart, fnamepartlen, "%s.part", fname);
	fpath = _xpm_filecache_find(handle, fnamepart);
	if(fpath) {
		struct stat st;
		if(stat(fpath, &st) == 0) {
			/* subtract the size of the .part file */
			_xpm_log(handle, XPM_LOG_DEBUG, "using (package - .part) size\n");
			size = newpkg->size - st.st_size;
			size = size < 0 ? 0 : size;
		}

		/* tell the caller that we have a partial */
		ret = 1;
	} else {
		size = newpkg->size;
	}

finish:
	_xpm_log(handle, XPM_LOG_DEBUG, "setting download size %jd for pkg %s\n",
			(intmax_t)size, newpkg->name);

	newpkg->infolevel |= INFRQ_DSIZE;
	newpkg->download_size = size;

	FREE(fpath);
	FREE(fnamepart);

	return ret;
}

int _xpm_sync_prepare(xpm_handle_t *handle, xpm_list_t **data)
{
	xpm_list_t *i, *j;
	xpm_list_t *deps = NULL;
	xpm_list_t *unresolvable = NULL;
	int from_sync = 0;
	int ret = 0;
	xpm_trans_t *trans = handle->trans;
	xpm_event_t event;

	if(data) {
		*data = NULL;
	}

	for(i = trans->add; i; i = i->next) {
		xpm_pkg_t *spkg = i->data;
		if (spkg->origin == XPM_PKG_FROM_SYNCDB){
			from_sync = 1;
			break;
		}
	}

	/* ensure all sync database are valid if we will be using them */
	for(i = handle->dbs_sync; i; i = i->next) {
		const xpm_db_t *db = i->data;
		if(db->status & DB_STATUS_INVALID) {
			RET_ERR(handle, XPM_ERR_DB_INVALID, -1);
		}
		/* missing databases are not allowed if we have sync targets */
		if(from_sync && db->status & DB_STATUS_MISSING) {
			RET_ERR(handle, XPM_ERR_DB_NOT_FOUND, -1);
		}
	}

	if(!(trans->flags & XPM_TRANS_FLAG_NODEPS)) {
		xpm_list_t *resolved = NULL;
		xpm_list_t *remove = xpm_list_copy(trans->remove);
		xpm_list_t *localpkgs;

		/* Build up list by repeatedly resolving each transaction package */
		/* Resolve targets dependencies */
		event.type = XPM_EVENT_RESOLVEDEPS_START;
		EVENT(handle, &event);
		_xpm_log(handle, XPM_LOG_DEBUG, "resolving target's dependencies\n");

		/* build remove list for resolvedeps */
		for(i = trans->add; i; i = i->next) {
			xpm_pkg_t *spkg = i->data;
			for(j = spkg->removes; j; j = j->next) {
				remove = xpm_list_add(remove, j->data);
			}
		}

		/* Compute the fake local database for resolvedeps (partial fix for the
		 * phonon/qt issue) */
		localpkgs = xpm_list_diff(_xpm_db_get_pkgcache(handle->db_local),
				trans->add, _xpm_pkg_cmp);

		/* Resolve packages in the transaction one at a time, in addition
		   building up a list of packages which could not be resolved. */
		for(i = trans->add; i; i = i->next) {
			xpm_pkg_t *pkg = i->data;
			if(_xpm_resolvedeps(handle, localpkgs, pkg, trans->add,
						&resolved, remove, data) == -1) {
				unresolvable = xpm_list_add(unresolvable, pkg);
			}
			/* Else, [resolved] now additionally contains [pkg] and all of its
			   dependencies not already on the list */
		}
		xpm_list_free(localpkgs);
		xpm_list_free(remove);

		/* If there were unresolvable top-level packages, prompt the user to
		   see if they'd like to ignore them rather than failing the sync */
		if(unresolvable != NULL) {
			xpm_question_remove_pkgs_t question = {
				.type = XPM_QUESTION_REMOVE_PKGS,
				.skip = 0,
				.packages = unresolvable
			};
			QUESTION(handle, &question);
			if(question.skip) {
				/* User wants to remove the unresolvable packages from the
				   transaction. The packages will be removed from the actual
				   transaction when the transaction packages are replaced with a
				   dependency-reordered list below */
				handle->pm_errno = XPM_ERR_OK;
				if(data) {
					xpm_list_free_inner(*data,
							(xpm_list_fn_free)xpm_depmissing_free);
					xpm_list_free(*data);
					*data = NULL;
				}
			} else {
				/* pm_errno was set by resolvedeps, callback may have overwrote it */
				xpm_list_free(resolved);
				xpm_list_free(unresolvable);
				ret = -1;
				GOTO_ERR(handle, XPM_ERR_UNSATISFIED_DEPS, cleanup);
			}
		}

		/* Ensure two packages don't have the same filename */
		for(i = resolved; i; i = i->next) {
			xpm_pkg_t *pkg1 = i->data;
			for(j = i->next; j; j = j->next) {
				xpm_pkg_t *pkg2 = j->data;
				if(strcmp(pkg1->filename, pkg2->filename) == 0) {
					ret = -1;
					handle->pm_errno = XPM_ERR_TRANS_DUP_FILENAME;
					_xpm_log(handle, XPM_LOG_ERROR, _("packages %s and %s have the same filename: %s\n"),
						pkg1->name, pkg2->name, pkg1->filename);
				}
			}
		}

		if(ret != 0) {
			xpm_list_free(resolved);
			goto cleanup;
		}

		/* Set DEPEND reason for pulled packages */
		for(i = resolved; i; i = i->next) {
			xpm_pkg_t *pkg = i->data;
			if(!xpm_pkg_find(trans->add, pkg->name)) {
				pkg->reason = XPM_PKG_REASON_DEPEND;
			}
		}

		/* Unresolvable packages will be removed from the target list; set these
		 * aside in the transaction as a list we won't operate on. If we free them
		 * before the end of the transaction, we may kill pointers the frontend
		 * holds to package objects. */
		trans->unresolvable = unresolvable;

		xpm_list_free(trans->add);
		trans->add = resolved;

		event.type = XPM_EVENT_RESOLVEDEPS_DONE;
		EVENT(handle, &event);
	}

	if(!(trans->flags & XPM_TRANS_FLAG_NOCONFLICTS)) {
		/* check for inter-conflicts and whatnot */
		event.type = XPM_EVENT_INTERCONFLICTS_START;
		EVENT(handle, &event);

		_xpm_log(handle, XPM_LOG_DEBUG, "looking for conflicts\n");

		/* 1. check for conflicts in the target list */
		_xpm_log(handle, XPM_LOG_DEBUG, "check targets vs targets\n");
		deps = _xpm_innerconflicts(handle, trans->add);

		for(i = deps; i; i = i->next) {
			xpm_conflict_t *conflict = i->data;
			const char *name1 = conflict->package1->name;
			const char *name2 = conflict->package2->name;
			xpm_pkg_t *rsync, *sync, *sync1, *sync2;

			/* have we already removed one of the conflicting targets? */
			sync1 = xpm_pkg_find(trans->add, name1);
			sync2 = xpm_pkg_find(trans->add, name2);
			if(!sync1 || !sync2) {
				continue;
			}

			_xpm_log(handle, XPM_LOG_DEBUG, "conflicting packages in the sync list: '%s' <-> '%s'\n",
					name1, name2);

			/* if sync1 provides sync2, we remove sync2 from the targets, and vice versa */
			xpm_depend_t *dep1 = xpm_dep_from_string(name1);
			xpm_depend_t *dep2 = xpm_dep_from_string(name2);
			if(_xpm_depcmp(sync1, dep2)) {
				rsync = sync2;
				sync = sync1;
			} else if(_xpm_depcmp(sync2, dep1)) {
				rsync = sync1;
				sync = sync2;
			} else {
				_xpm_log(handle, XPM_LOG_ERROR, _("unresolvable package conflicts detected\n"));
				handle->pm_errno = XPM_ERR_CONFLICTING_DEPS;
				ret = -1;
				if(data) {
					xpm_conflict_t *newconflict = _xpm_conflict_dup(conflict);
					if(newconflict) {
						*data = xpm_list_add(*data, newconflict);
					}
				}
				xpm_list_free_inner(deps, (xpm_list_fn_free)xpm_conflict_free);
				xpm_list_free(deps);
				xpm_dep_free(dep1);
				xpm_dep_free(dep2);
				goto cleanup;
			}
			xpm_dep_free(dep1);
			xpm_dep_free(dep2);

			/* Prints warning */
			_xpm_log(handle, XPM_LOG_WARNING,
					_("removing '%s-%s' from target list because it conflicts with '%s-%s'\n"),
					rsync->name, rsync->version, sync->name, sync->version);
			trans->add = xpm_list_remove(trans->add, rsync, _xpm_pkg_cmp, NULL);
			/* rsync is not a transaction target anymore */
			trans->unresolvable = xpm_list_add(trans->unresolvable, rsync);
		}

		xpm_list_free_inner(deps, (xpm_list_fn_free)xpm_conflict_free);
		xpm_list_free(deps);
		deps = NULL;

		/* 2. we check for target vs db conflicts (and resolve)*/
		_xpm_log(handle, XPM_LOG_DEBUG, "check targets vs db and db vs targets\n");
		deps = _xpm_outerconflicts(handle->db_local, trans->add);

		for(i = deps; i; i = i->next) {
			xpm_question_conflict_t question = {
				.type = XPM_QUESTION_CONFLICT_PKG,
				.remove = 0,
				.conflict = i->data
			};
			xpm_conflict_t *conflict = i->data;
			const char *name1 = conflict->package1->name;
			const char *name2 = conflict->package2->name;
			int found = 0;

			/* if name2 (the local package) is not elected for removal,
			   we ask the user */
			if(xpm_pkg_find(trans->remove, name2)) {
				found = 1;
			}
			for(j = trans->add; j && !found; j = j->next) {
				xpm_pkg_t *spkg = j->data;
				if(xpm_pkg_find(spkg->removes, name2)) {
					found = 1;
				}
			}
			if(found) {
				continue;
			}

			_xpm_log(handle, XPM_LOG_DEBUG, "package '%s-%s' conflicts with '%s-%s'\n",
					name1, conflict->package1->version, name2,conflict->package2->version);

			QUESTION(handle, &question);
			if(question.remove) {
				/* append to the removes list */
				xpm_pkg_t *sync = xpm_pkg_find(trans->add, name1);
				xpm_pkg_t *local = _xpm_db_get_pkgfromcache(handle->db_local, name2);
				_xpm_log(handle, XPM_LOG_DEBUG, "electing '%s' for removal\n", name2);
				sync->removes = xpm_list_add(sync->removes, local);
			} else { /* abort */
				_xpm_log(handle, XPM_LOG_ERROR, _("unresolvable package conflicts detected\n"));
				handle->pm_errno = XPM_ERR_CONFLICTING_DEPS;
				ret = -1;
				if(data) {
					xpm_conflict_t *newconflict = _xpm_conflict_dup(conflict);
					if(newconflict) {
						*data = xpm_list_add(*data, newconflict);
					}
				}
				xpm_list_free_inner(deps, (xpm_list_fn_free)xpm_conflict_free);
				xpm_list_free(deps);
				goto cleanup;
			}
		}
		event.type = XPM_EVENT_INTERCONFLICTS_DONE;
		EVENT(handle, &event);
		xpm_list_free_inner(deps, (xpm_list_fn_free)xpm_conflict_free);
		xpm_list_free(deps);
	}

	/* Build trans->remove list */
	for(i = trans->add; i; i = i->next) {
		xpm_pkg_t *spkg = i->data;
		for(j = spkg->removes; j; j = j->next) {
			xpm_pkg_t *rpkg = j->data;
			if(!xpm_pkg_find(trans->remove, rpkg->name)) {
				xpm_pkg_t *copy;
				_xpm_log(handle, XPM_LOG_DEBUG, "adding '%s' to remove list\n", rpkg->name);
				if(_xpm_pkg_dup(rpkg, &copy) == -1) {
					return -1;
				}
				trans->remove = xpm_list_add(trans->remove, copy);
			}
		}
	}

	if(!(trans->flags & XPM_TRANS_FLAG_NODEPS)) {
		_xpm_log(handle, XPM_LOG_DEBUG, "checking dependencies\n");
		deps = xpm_checkdeps(handle, _xpm_db_get_pkgcache(handle->db_local),
				trans->remove, trans->add, 1);
		if(deps) {
			handle->pm_errno = XPM_ERR_UNSATISFIED_DEPS;
			ret = -1;
			if(data) {
				*data = deps;
			} else {
				xpm_list_free_inner(deps,
						(xpm_list_fn_free)xpm_depmissing_free);
				xpm_list_free(deps);
			}
			goto cleanup;
		}
	}
	for(i = trans->add; i; i = i->next) {
		/* update download size field */
		xpm_pkg_t *spkg = i->data;
		xpm_pkg_t *lpkg = xpm_db_get_pkg(handle->db_local, spkg->name);
		if(compute_download_size(spkg) < 0) {
			ret = -1;
			goto cleanup;
		}
		if(lpkg && _xpm_pkg_dup(lpkg, &spkg->oldpkg) != 0) {
			ret = -1;
			goto cleanup;
		}
	}

cleanup:
	return ret;
}

off_t SYMEXPORT xpm_pkg_download_size(xpm_pkg_t *newpkg)
{
	if(!(newpkg->infolevel & INFRQ_DSIZE)) {
		compute_download_size(newpkg);
	}
	return newpkg->download_size;
}

/**
 * Prompts to delete the file now that we know it is invalid.
 * @param handle the context handle
 * @param filename the absolute path of the file to test
 * @param reason an error code indicating the reason for package invalidity
 *
 * @return 1 if file was removed, 0 otherwise
 */
static int prompt_to_delete(xpm_handle_t *handle, const char *filepath,
		xpm_errno_t reason)
{
	xpm_question_corrupted_t question = {
		.type = XPM_QUESTION_CORRUPTED_PKG,
		.remove = 0,
		.filepath = filepath,
		.reason = reason
	};
	QUESTION(handle, &question);
	if(question.remove) {
		char *sig_filepath;

		unlink(filepath);

		sig_filepath = _xpm_sigpath(handle, filepath);
		unlink(sig_filepath);
		FREE(sig_filepath);
	}
	return question.remove;
}

static int find_dl_candidates(xpm_handle_t *handle, xpm_list_t **files)
{
	for(xpm_list_t *i = handle->trans->add; i; i = i->next) {
		xpm_pkg_t *spkg = i->data;

		if(spkg->origin != XPM_PKG_FROM_FILE) {
			xpm_db_t *repo = spkg->origin_data.db;
			bool need_download;
			int siglevel = xpm_db_get_siglevel(xpm_pkg_get_db(spkg));

			if(!repo->servers) {
				handle->pm_errno = XPM_ERR_SERVER_NONE;
				_xpm_log(handle, XPM_LOG_ERROR, "%s: %s\n",
						xpm_strerror(handle->pm_errno), repo->treename);
				return -1;
			}

			ASSERT(spkg->filename != NULL, RET_ERR(handle, XPM_ERR_PKG_INVALID_NAME, -1));

			need_download = spkg->download_size != 0 || !_xpm_filecache_exists(handle, spkg->filename);
			/* even if the package file in the cache we need to check for
			 * accompanion *.sig file as well.
			 * If *.sig is not cached then force download the package + its signature file.
			 */
			if(!need_download && (siglevel & XPM_SIG_PACKAGE)) {
				char *sig_filename = NULL;
				int len = strlen(spkg->filename) + 5;

				MALLOC(sig_filename, len, RET_ERR(handle, XPM_ERR_MEMORY, -1));
				snprintf(sig_filename, len, "%s.sig", spkg->filename);

				need_download = !_xpm_filecache_exists(handle, sig_filename);

				FREE(sig_filename);
			}

			if(need_download) {
				*files = xpm_list_add(*files, spkg);
			}
		}
	}

	return 0;
}


static int download_files(xpm_handle_t *handle)
{
	const char *cachedir;
	char * temporary_cachedir = NULL;
	xpm_list_t *i, *files = NULL;
	int ret = 0;
	xpm_event_t event;
	xpm_list_t *payloads = NULL;

	cachedir = _xpm_filecache_setup(handle);
	temporary_cachedir = _xpm_download_dir_setup(handle, cachedir);
	if(temporary_cachedir == NULL) {
		ret = -1;
		goto finish;
	}
	handle->trans->state = STATE_DOWNLOADING;

	ret = find_dl_candidates(handle, &files);
	if(ret != 0) {
		goto finish;
	}

	if(files) {
		/* check for necessary disk space for download */
		if(handle->checkspace) {
			off_t *file_sizes;
			size_t idx, num_files;

			_xpm_log(handle, XPM_LOG_DEBUG, "checking available disk space for download\n");

			num_files = xpm_list_count(files);
			CALLOC(file_sizes, num_files, sizeof(off_t), goto finish);

			for(i = files, idx = 0; i; i = i->next, idx++) {
				const xpm_pkg_t *pkg = i->data;
				file_sizes[idx] = pkg->download_size;
			}

			ret = _xpm_check_downloadspace(handle, temporary_cachedir, num_files, file_sizes);
			free(file_sizes);

			if(ret != 0) {
				goto finish;
			}
		}

		event.type = XPM_EVENT_PKG_RETRIEVE_START;
		event.pkg_retrieve.total_size = 0;
		event.pkg_retrieve.num = 0;

		/* sum up the number of packages to download and its total size */
		for(i = files; i; i = i->next) {
			xpm_pkg_t *spkg = i->data;
			event.pkg_retrieve.total_size += spkg->download_size;
			event.pkg_retrieve.num++;
		}

		EVENT(handle, &event);
		for(i = files; i; i = i->next) {
			xpm_pkg_t *pkg = i->data;
			int siglevel = xpm_db_get_siglevel(xpm_pkg_get_db(pkg));
			struct dload_payload *payload = NULL;

			CALLOC(payload, 1, sizeof(*payload), GOTO_ERR(handle, XPM_ERR_MEMORY, finish));
			STRDUP(payload->remote_name, pkg->filename, FREE(payload); GOTO_ERR(handle, XPM_ERR_MEMORY, finish));
			STRDUP(payload->filepath, pkg->filename,
				_xpm_dload_payload_reset(payload); FREE(payload);
				GOTO_ERR(handle, XPM_ERR_MEMORY, finish));
			payload->destfile_name = _xpm_get_fullpath(temporary_cachedir, payload->remote_name, "");
			payload->tempfile_name = _xpm_get_fullpath(temporary_cachedir, payload->remote_name, ".part");
			if(!payload->destfile_name || !payload->tempfile_name) {
				_xpm_dload_payload_reset(payload);
				FREE(payload);
				GOTO_ERR(handle, XPM_ERR_MEMORY, finish);
			}
			payload->max_size = pkg->size;
			payload->cache_servers = pkg->origin_data.db->cache_servers;
			payload->servers = pkg->origin_data.db->servers;
			payload->handle = handle;
			payload->allow_resume = 1;
			payload->download_signature = (siglevel & XPM_SIG_PACKAGE);
			payload->signature_optional = (siglevel & XPM_SIG_PACKAGE_OPTIONAL);

			payloads = xpm_list_add(payloads, payload);
		}

		ret = _xpm_download(handle, payloads, cachedir, temporary_cachedir);
		if(ret == -1) {
			event.type = XPM_EVENT_PKG_RETRIEVE_FAILED;
			EVENT(handle, &event);
			_xpm_log(handle, XPM_LOG_WARNING, _("failed to retrieve some files\n"));
			goto finish;
		}
		event.type = XPM_EVENT_PKG_RETRIEVE_DONE;
		EVENT(handle, &event);
	}

finish:
	if(payloads) {
		xpm_list_free_inner(payloads, (xpm_list_fn_free)_xpm_dload_payload_reset);
		FREELIST(payloads);
	}

	if(files) {
		xpm_list_free(files);
	}

	for(i = handle->trans->add; i; i = i->next) {
		xpm_pkg_t *pkg = i->data;
		pkg->infolevel &= ~INFRQ_DSIZE;
		pkg->download_size = 0;
	}
	FREE(temporary_cachedir);

	return ret;
}

#ifdef HAVE_LIBGPGME

static int key_cmp(const void *k1, const void *k2) {
	const struct keyinfo_t *key1 = k1;
	const char *key2 = k2;

	return strcmp(key1->keyid, key2);
}

static int check_keyring(xpm_handle_t *handle)
{
	size_t current = 0, numtargs;
	xpm_list_t *i, *errors = NULL;
	xpm_event_t event;
	struct keyinfo_t *keyinfo;

	event.type = XPM_EVENT_KEYRING_START;
	EVENT(handle, &event);

	numtargs = xpm_list_count(handle->trans->add);

	for(i = handle->trans->add; i; i = i->next, current++) {
		xpm_pkg_t *pkg = i->data;
		int level;

		int percent = (current * 100) / numtargs;
		PROGRESS(handle, XPM_PROGRESS_KEYRING_START, "", percent,
				numtargs, current);

		if(pkg->origin == XPM_PKG_FROM_FILE) {
			continue; /* pkg_load() has been already called, this package is valid */
		}

		level = xpm_db_get_siglevel(xpm_pkg_get_db(pkg));
		if((level & XPM_SIG_PACKAGE)) {
			unsigned char *sig = NULL;
			size_t sig_len;
			int ret = xpm_pkg_get_sig(pkg, &sig, &sig_len);
			if(ret == 0) {
				xpm_list_t *keys = NULL;
				if(xpm_extract_keyid(handle, pkg->name, sig,
							sig_len, &keys) == 0) {
					xpm_list_t *k;
					for(k = keys; k; k = k->next) {
						char *key = k->data;
						_xpm_log(handle, XPM_LOG_DEBUG, "found signature key: %s\n", key);
						if(!xpm_list_find(errors, key, key_cmp) &&
								_xpm_key_in_keychain(handle, key) == 0) {
							keyinfo = malloc(sizeof(struct keyinfo_t));
							if(!keyinfo) {
								break;
							}
							keyinfo->uid = strdup(pkg->packager);
							keyinfo->keyid = strdup(key);
							errors = xpm_list_add(errors, keyinfo);
						}
					}
					FREELIST(keys);
				}
			}
			free(sig);
		}
	}

	PROGRESS(handle, XPM_PROGRESS_KEYRING_START, "", 100,
			numtargs, current);
	event.type = XPM_EVENT_KEYRING_DONE;
	EVENT(handle, &event);

	if(errors) {
		event.type = XPM_EVENT_KEY_DOWNLOAD_START;
		EVENT(handle, &event);
		int fail = 0;
		xpm_list_t *k;
		for(k = errors; k; k = k->next) {
			keyinfo = k->data;
			if(_xpm_key_import(handle, keyinfo->uid, keyinfo->keyid) == -1) {
				fail = 1;
			}
			free(keyinfo->uid);
			free(keyinfo->keyid);
			free(keyinfo);
		}
		xpm_list_free(errors);
		event.type = XPM_EVENT_KEY_DOWNLOAD_DONE;
		EVENT(handle, &event);
		if(fail) {
			_xpm_log(handle, XPM_LOG_ERROR, _("required key missing from keyring\n"));
			return -1;
		}
	}

	return 0;
}
#endif /* HAVE_LIBGPGME */

static int check_validity(xpm_handle_t *handle,
		size_t total, uint64_t total_bytes)
{
	struct validity {
		xpm_pkg_t *pkg;
		char *path;
		xpm_siglist_t *siglist;
		int siglevel;
		int validation;
		xpm_errno_t error;
	};
	size_t current = 0;
	uint64_t current_bytes = 0;
	xpm_list_t *i, *errors = NULL;
	xpm_event_t event;

	/* Check integrity of packages */
	event.type = XPM_EVENT_INTEGRITY_START;
	EVENT(handle, &event);

	for(i = handle->trans->add; i; i = i->next, current++) {
		struct validity v = { i->data, NULL, NULL, 0, 0, 0 };
		int percent = (int)(((double)current_bytes / total_bytes) * 100);

		PROGRESS(handle, XPM_PROGRESS_INTEGRITY_START, "", percent,
				total, current);
		if(v.pkg->origin == XPM_PKG_FROM_FILE) {
			continue; /* pkg_load() has been already called, this package is valid */
		}

		current_bytes += v.pkg->size;
		v.path = _xpm_filecache_find(handle, v.pkg->filename);

		if(!v.path) {
			_xpm_log(handle, XPM_LOG_ERROR,
					_("%s: could not find package in cache\n"), v.pkg->name);
			RET_ERR(handle, XPM_ERR_PKG_NOT_FOUND, -1);
		}

		v.siglevel = xpm_db_get_siglevel(xpm_pkg_get_db(v.pkg));

		if(_xpm_pkg_validate_internal(handle, v.path, v.pkg,
					v.siglevel, &v.siglist, &v.validation) == -1) {
			struct validity *invalid;
			v.error = handle->pm_errno;
			MALLOC(invalid, sizeof(struct validity), return -1);
			memcpy(invalid, &v, sizeof(struct validity));
			errors = xpm_list_add(errors, invalid);
		} else {
			xpm_siglist_cleanup(v.siglist);
			free(v.siglist);
			free(v.path);
			v.pkg->validation = v.validation;
		}
	}

	PROGRESS(handle, XPM_PROGRESS_INTEGRITY_START, "", 100,
			total, current);
	event.type = XPM_EVENT_INTEGRITY_DONE;
	EVENT(handle, &event);

	if(errors) {
		for(i = errors; i; i = i->next) {
			struct validity *v = i->data;
			switch(v->error) {
				case XPM_ERR_PKG_MISSING_SIG:
					_xpm_log(handle, XPM_LOG_ERROR,
							_("%s: missing required signature\n"), v->pkg->name);
					break;
				case XPM_ERR_PKG_INVALID_SIG:
					_xpm_process_siglist(handle, v->pkg->name, v->siglist,
							v->siglevel & XPM_SIG_PACKAGE_OPTIONAL,
							v->siglevel & XPM_SIG_PACKAGE_MARGINAL_OK,
							v->siglevel & XPM_SIG_PACKAGE_UNKNOWN_OK);
					__attribute__((fallthrough));
				case XPM_ERR_PKG_INVALID_CHECKSUM:
					prompt_to_delete(handle, v->path, v->error);
					break;
				case XPM_ERR_PKG_NOT_FOUND:
				case XPM_ERR_BADPERMS:
				case XPM_ERR_PKG_OPEN:
					_xpm_log(handle, XPM_LOG_ERROR, _("failed to read file %s: %s\n"), v->path, xpm_strerror(v->error));
					break;
				default:
					/* ignore */
					break;
			}
			xpm_siglist_cleanup(v->siglist);
			free(v->siglist);
			free(v->path);
			free(v);
		}
		xpm_list_free(errors);

		if(handle->pm_errno == XPM_ERR_OK) {
			RET_ERR(handle, XPM_ERR_PKG_INVALID, -1);
		}
		return -1;
	}

	return 0;
}

static int dep_not_equal(const xpm_depend_t *left, const xpm_depend_t *right)
{
	return left->name_hash != right->name_hash
		|| strcmp(left->name, right->name) != 0
		|| left->mod != right->mod
		|| (left->version == NULL) != (right->version == NULL)
		|| ((left->version && right->version) && strcmp(left->version, right->version) != 0);
}

static int check_pkg_field_matches_db(xpm_handle_t *handle, const char *field,
		xpm_list_t *left, xpm_list_t *right, xpm_list_fn_cmp cmp)
{
	switch(xpm_list_cmp_unsorted(left, right, cmp)) {
		case 0:
			_xpm_log(handle, XPM_LOG_DEBUG,
					"internal package %s mismatch\n", field);
			return 1;
		case 1:
			return 0;
		default:
			RET_ERR(handle, XPM_ERR_MEMORY, -1);
	}
}

static int check_pkg_matches_db(xpm_pkg_t *spkg, xpm_pkg_t *pkgfile)
{
	xpm_handle_t *handle = spkg->handle;
	int error = 0;

#define CHECK_FIELD(STR, FIELD, CMP) do { \
	int ok = check_pkg_field_matches_db(handle, STR, spkg->FIELD, pkgfile->FIELD, (xpm_list_fn_cmp)CMP); \
	if(ok == -1) { \
		return 1; \
	} else if(ok != 0) { \
		error = 1; \
	} \
} while(0)

	if(strcmp(spkg->name, pkgfile->name) != 0) {
		_xpm_log(handle, XPM_LOG_DEBUG,
				"internal package name mismatch, expected: '%s', actual: '%s'\n",
				spkg->name, pkgfile->name);
		error = 1;
	}
	if(strcmp(spkg->version, pkgfile->version) != 0) {
		_xpm_log(handle, XPM_LOG_DEBUG,
				"internal package version mismatch, expected: '%s', actual: '%s'\n",
				spkg->version, pkgfile->version);
		error = 1;
	}
	if(spkg->isize != pkgfile->isize) {
		_xpm_log(handle, XPM_LOG_DEBUG,
				"internal package install size mismatch, expected: '%ld', actual: '%ld'\n",
				spkg->isize, pkgfile->isize);
		error = 1;
	}

	CHECK_FIELD("depends", depends, dep_not_equal);
	CHECK_FIELD("conflicts", conflicts, dep_not_equal);
	CHECK_FIELD("replaces", replaces, dep_not_equal);
	CHECK_FIELD("provides", provides, dep_not_equal);
	CHECK_FIELD("groups", groups, strcmp);

#undef CHECK_FIELD

	return error;
}


static int load_packages(xpm_handle_t *handle, xpm_list_t **data,
		size_t total, size_t total_bytes)
{
	size_t current = 0, current_bytes = 0;
	int errors = 0;
	xpm_list_t *i, *delete = NULL;
	xpm_event_t event;

	/* load packages from disk now that they are known-valid */
	event.type = XPM_EVENT_LOAD_START;
	EVENT(handle, &event);

	for(i = handle->trans->add; i; i = i->next, current++) {
		int error = 0;
		xpm_pkg_t *spkg = i->data;
		char *filepath;
		int percent = (int)(((double)current_bytes / total_bytes) * 100);

		PROGRESS(handle, XPM_PROGRESS_LOAD_START, "", percent,
				total, current);
		if(spkg->origin == XPM_PKG_FROM_FILE) {
			continue; /* pkg_load() has been already called, this package is valid */
		}

		current_bytes += spkg->size;
		filepath = _xpm_filecache_find(handle, spkg->filename);

		if(!filepath) {
			FREELIST(delete);
			_xpm_log(handle, XPM_LOG_ERROR,
					_("%s: could not find package in cache\n"), spkg->name);
			RET_ERR(handle, XPM_ERR_PKG_NOT_FOUND, -1);
		}

		/* load the package file and replace pkgcache entry with it in the target list */
		/* TODO: xpm_pkg_get_db() will not work on this target anymore */
		_xpm_log(handle, XPM_LOG_DEBUG,
				"replacing pkgcache entry with package file for target %s\n",
				spkg->name);
		xpm_pkg_t *pkgfile =_xpm_pkg_load_internal(handle, filepath, 1);
		if(!pkgfile) {
			_xpm_log(handle, XPM_LOG_DEBUG, "failed to load pkgfile internal\n");
			error = 1;
		} else {
			error |= check_pkg_matches_db(spkg, pkgfile);
		}
		if(error != 0) {
			errors++;
			*data = xpm_list_add(*data, strdup(spkg->filename));
			delete = xpm_list_add(delete, filepath);
			_xpm_pkg_free(pkgfile);
			continue;
		}
		free(filepath);
		/* copy over the install reason */
		pkgfile->reason = spkg->reason;
		/* copy over validation method */
		pkgfile->validation = spkg->validation;
		/* transfer oldpkg */
		pkgfile->oldpkg = spkg->oldpkg;
		spkg->oldpkg = NULL;
		i->data = pkgfile;
		/* spkg has been removed from the target list, so we can free the
		 * sync-specific fields */
		_xpm_pkg_free_trans(spkg);
	}

	PROGRESS(handle, XPM_PROGRESS_LOAD_START, "", 100,
			total, current);
	event.type = XPM_EVENT_LOAD_DONE;
	EVENT(handle, &event);

	if(errors) {
		for(i = delete; i; i = i->next) {
			prompt_to_delete(handle, i->data, XPM_ERR_PKG_INVALID);
		}
		FREELIST(delete);

		if(handle->pm_errno == XPM_ERR_OK) {
			RET_ERR(handle, XPM_ERR_PKG_INVALID, -1);
		}
		return -1;
	}

	return 0;
}

int _xpm_sync_load(xpm_handle_t *handle, xpm_list_t **data)
{
	xpm_list_t *i;
	size_t total = 0;
	uint64_t total_bytes = 0;
	xpm_trans_t *trans = handle->trans;

	if(download_files(handle) == -1) {
		return -1;
	}

#ifdef HAVE_LIBGPGME
	/* make sure all required signatures are in keyring */
	if(check_keyring(handle)) {
		return -1;
	}
#endif

	/* get the total size of all packages so we can adjust the progress bar more
	 * realistically if there are small and huge packages involved */
	for(i = trans->add; i; i = i->next) {
		xpm_pkg_t *spkg = i->data;
		if(spkg->origin != XPM_PKG_FROM_FILE) {
			total_bytes += spkg->size;
		}
		total++;
	}
	/* this can only happen maliciously */
	total_bytes = total_bytes ? total_bytes : 1;

	if(check_validity(handle, total, total_bytes) != 0) {
		return -1;
	}

	if(trans->flags & XPM_TRANS_FLAG_DOWNLOADONLY) {
		return 0;
	}

	if(load_packages(handle, data, total, total_bytes)) {
		return -1;
	}

	return 0;
}

int _xpm_sync_check(xpm_handle_t *handle, xpm_list_t **data)
{
	xpm_trans_t *trans = handle->trans;
	xpm_event_t event;

	/* fileconflict check */
	if(!(trans->flags & XPM_TRANS_FLAG_DBONLY)) {
		event.type = XPM_EVENT_FILECONFLICTS_START;
		EVENT(handle, &event);

		_xpm_log(handle, XPM_LOG_DEBUG, "looking for file conflicts\n");
		xpm_list_t *conflict = _xpm_db_find_fileconflicts(handle,
				trans->add, trans->remove);
		if(conflict) {
			if(data) {
				*data = conflict;
			} else {
				xpm_list_free_inner(conflict,
						(xpm_list_fn_free)xpm_fileconflict_free);
				xpm_list_free(conflict);
			}
			RET_ERR(handle, XPM_ERR_FILE_CONFLICTS, -1);
		}

		event.type = XPM_EVENT_FILECONFLICTS_DONE;
		EVENT(handle, &event);
	}

	/* check available disk space */
	if(handle->checkspace && !(trans->flags & XPM_TRANS_FLAG_DBONLY)) {
		event.type = XPM_EVENT_DISKSPACE_START;
		EVENT(handle, &event);

		_xpm_log(handle, XPM_LOG_DEBUG, "checking available disk space\n");
		if(_xpm_check_diskspace(handle) == -1) {
			_xpm_log(handle, XPM_LOG_ERROR, _("not enough free disk space\n"));
			return -1;
		}

		event.type = XPM_EVENT_DISKSPACE_DONE;
		EVENT(handle, &event);
	}

	return 0;
}

int _xpm_sync_commit(xpm_handle_t *handle)
{
	xpm_trans_t *trans = handle->trans;

	/* remove conflicting and to-be-replaced packages */
	if(trans->remove) {
		_xpm_log(handle, XPM_LOG_DEBUG,
				"removing conflicting and to-be-replaced packages\n");
		/* we want the frontend to be aware of commit details */
		if(_xpm_remove_packages(handle, 0) == -1) {
			_xpm_log(handle, XPM_LOG_ERROR,
					_("could not commit removal transaction\n"));
			return -1;
		}
	}

	/* install targets */
	_xpm_log(handle, XPM_LOG_DEBUG, "installing packages\n");
	if(_xpm_upgrade_packages(handle) == -1) {
		_xpm_log(handle, XPM_LOG_ERROR, _("could not commit transaction\n"));
		return -1;
	}

	return 0;
}
