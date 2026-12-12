/*
 *  be_sync.c : backend for sync databases
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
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
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>

/* libarchive */
#include <archive.h>
#include <archive_entry.h>

/* libxlinpm */
#include "util.h"
#include "log.h"
#include "libarchive-compat.h"
#include "xlinpm.h"
#include "xlinpm_list.h"
#include "package.h"
#include "handle.h"
#include "deps.h"
#include "dload.h"
#include "filelist.h"

static char *get_sync_dir(xlinpm_handle_t *handle)
{
	size_t len = strlen(handle->dbpath) + 6;
	char *syncpath;
	struct stat buf;

	MALLOC(syncpath, len, RET_ERR(handle, XLINPM_ERR_MEMORY, NULL));
	snprintf(syncpath, len, "%s%s", handle->dbpath, "sync/");

	if(stat(syncpath, &buf) != 0) {
		_xlinpm_log(handle, XLINPM_LOG_DEBUG, "database dir '%s' does not exist, creating it\n",
				syncpath);
		if(_xlinpm_makepath(syncpath) != 0) {
			free(syncpath);
			RET_ERR(handle, XLINPM_ERR_SYSTEM, NULL);
		}
	} else if(!S_ISDIR(buf.st_mode)) {
		_xlinpm_log(handle, XLINPM_LOG_WARNING, _("removing invalid file: %s\n"), syncpath);
		if(unlink(syncpath) != 0 || _xlinpm_makepath(syncpath) != 0) {
			free(syncpath);
			RET_ERR(handle, XLINPM_ERR_SYSTEM, NULL);
		}
	}

	return syncpath;
}

static int sync_db_validate(xlinpm_db_t *db)
{
	int siglevel;
	const char *dbpath;

	if(db->status & DB_STATUS_VALID || db->status & DB_STATUS_MISSING) {
		return 0;
	}
	if(db->status & DB_STATUS_INVALID) {
		db->handle->pm_errno = XLINPM_ERR_DB_INVALID_SIG;
		return -1;
	}

	dbpath = _xlinpm_db_path(db);
	if(!dbpath) {
		/* pm_errno set in _xlinpm_db_path() */
		return -1;
	}

	/* we can skip any validation if the database doesn't exist */
	if(_xlinpm_access(db->handle, NULL, dbpath, R_OK) != 0 && errno == ENOENT) {
		xlinpm_event_database_missing_t event = {
			.type = XLINPM_EVENT_DATABASE_MISSING,
			.dbname = db->treename
		};
		db->status &= ~DB_STATUS_EXISTS;
		db->status |= DB_STATUS_MISSING;
		EVENT(db->handle, &event);
		goto valid;
	}
	db->status |= DB_STATUS_EXISTS;
	db->status &= ~DB_STATUS_MISSING;

	/* this takes into account the default verification level if UNKNOWN
	 * was assigned to this db */
	siglevel = xlinpm_db_get_siglevel(db);

	if(siglevel & XLINPM_SIG_DATABASE) {
		int retry, ret;
		do {
			retry = 0;
			xlinpm_siglist_t *siglist;
			ret = _xlinpm_check_pgp_helper(db->handle, dbpath, NULL,
					siglevel & XLINPM_SIG_DATABASE_OPTIONAL, siglevel & XLINPM_SIG_DATABASE_MARGINAL_OK,
					siglevel & XLINPM_SIG_DATABASE_UNKNOWN_OK, &siglist);
			if(ret) {
				retry = _xlinpm_process_siglist(db->handle, db->treename, siglist,
						siglevel & XLINPM_SIG_DATABASE_OPTIONAL, siglevel & XLINPM_SIG_DATABASE_MARGINAL_OK,
						siglevel & XLINPM_SIG_DATABASE_UNKNOWN_OK);
			}
			xlinpm_siglist_cleanup(siglist);
			free(siglist);
		} while(retry);

		if(ret) {
			db->status &= ~DB_STATUS_VALID;
			db->status |= DB_STATUS_INVALID;
			db->handle->pm_errno = XLINPM_ERR_DB_INVALID_SIG;
			return 1;
		}
	}

valid:
	db->status |= DB_STATUS_VALID;
	db->status &= ~DB_STATUS_INVALID;
	return 0;
}

int SYMEXPORT xlinpm_db_update(xlinpm_handle_t *handle, xlinpm_list_t *dbs, int force) {
	char *syncpath;
	char *temporary_syncpath;
	const char *dbext = handle->dbext;
	xlinpm_list_t *i;
	int ret = -1;
	mode_t oldmask;
	xlinpm_list_t *payloads = NULL;
	xlinpm_event_t event;

	/* Sanity checks */
	CHECK_HANDLE(handle, return -1);
	ASSERT(dbs != NULL, return -1);
	handle->pm_errno = XLINPM_ERR_OK;

	syncpath = get_sync_dir(handle);
	ASSERT(syncpath != NULL, return -1);
	temporary_syncpath = _xlinpm_download_dir_setup(handle, syncpath);
	ASSERT(temporary_syncpath != NULL, FREE(syncpath); return -1);

	/* make sure we have a sane umask */
	oldmask = umask(0022);

	/* attempt to grab a lock */
	if(_xlinpm_handle_lock(handle)) {
		GOTO_ERR(handle, XLINPM_ERR_HANDLE_LOCK, cleanup);
	}

	for(i = dbs; i; i = i->next) {
		xlinpm_db_t *db = i->data;
		int dbforce = force;
		struct dload_payload *payload = NULL;
		size_t len;
		int siglevel;

		if(!(db->usage & XLINPM_DB_USAGE_SYNC)) {
			continue;
		}

		ASSERT(db != handle->db_local, GOTO_ERR(handle, XLINPM_ERR_WRONG_ARGS, cleanup));
		ASSERT(db->servers != NULL, GOTO_ERR(handle, XLINPM_ERR_SERVER_NONE, cleanup));

		/* force update of invalid databases to fix potential mismatched database/signature */
		if(db->status & DB_STATUS_INVALID) {
			dbforce = 1;
		}

		siglevel = xlinpm_db_get_siglevel(db);

		CALLOC(payload, 1, sizeof(*payload), GOTO_ERR(handle, XLINPM_ERR_MEMORY, cleanup));
		payload->servers = db->servers;
		/* print server + filename into a buffer */
		len = strlen(db->treename) + strlen(dbext) + 1;
		MALLOC(payload->filepath, len,
			FREE(payload); GOTO_ERR(handle, XLINPM_ERR_MEMORY, cleanup));
		snprintf(payload->filepath, len, "%s%s", db->treename, dbext);

		STRDUP(payload->remote_name, payload->filepath,
			_xlinpm_dload_payload_reset(payload); FREE(payload);
			GOTO_ERR(handle, XLINPM_ERR_MEMORY, cleanup));
		payload->destfile_name = _xlinpm_get_fullpath(temporary_syncpath, payload->remote_name, "");
		payload->tempfile_name = _xlinpm_get_fullpath(temporary_syncpath, payload->remote_name, ".part");
		if(!payload->destfile_name || !payload->tempfile_name) {
			_xlinpm_dload_payload_reset(payload);
			FREE(payload);
			GOTO_ERR(handle, XLINPM_ERR_MEMORY, cleanup);
		}

		payload->handle = handle;
		payload->force = dbforce;
		payload->unlink_on_fail = 1;
		payload->download_signature = (siglevel & XLINPM_SIG_DATABASE);
		payload->signature_optional = (siglevel & XLINPM_SIG_DATABASE_OPTIONAL);
		/* set hard upper limit of 128 MiB */
		payload->max_size = 128 * 1024 * 1024;
		payloads = xlinpm_list_add(payloads, payload);
	}
	if(payloads == NULL) {
		ret = 0;
		goto cleanup;
	}

	event.type = XLINPM_EVENT_DB_RETRIEVE_START;
	EVENT(handle, &event);
	ret = _xlinpm_download(handle, payloads, syncpath, temporary_syncpath);
	if(ret < 0) {
		event.type = XLINPM_EVENT_DB_RETRIEVE_FAILED;
		EVENT(handle, &event);
		goto cleanup;
	}
	event.type = XLINPM_EVENT_DB_RETRIEVE_DONE;
	EVENT(handle, &event);

	for(i = dbs; i; i = i->next) {
		xlinpm_db_t *db = i->data;
		if(!(db->usage & XLINPM_DB_USAGE_SYNC)) {
			continue;
		}

		/* Cache needs to be rebuilt */
		_xlinpm_db_free_pkgcache(db);

		/* clear all status flags regarding validity/existence */
		db->status &= ~DB_STATUS_VALID;
		db->status &= ~DB_STATUS_INVALID;
		db->status &= ~DB_STATUS_EXISTS;
		db->status &= ~DB_STATUS_MISSING;

		/* if the download failed skip validation to preserve the download error */
		if(sync_db_validate(db) != 0) {
			_xlinpm_log(handle, XLINPM_LOG_DEBUG, "failed to validate db: %s\n",
					db->treename);
			/* pm_errno should be set */
			ret = -1;
		}
	}

cleanup:
	_xlinpm_handle_unlock(handle);

	if(ret == -1) {
		/* pm_errno was set by the download code */
		_xlinpm_log(handle, XLINPM_LOG_DEBUG, "failed to sync dbs: %s\n",
				xlinpm_strerror(handle->pm_errno));
	} else {
		handle->pm_errno = XLINPM_ERR_OK;
	}

	if(payloads) {
		xlinpm_list_free_inner(payloads, (xlinpm_list_fn_free)_xlinpm_dload_payload_reset);
		FREELIST(payloads);
	}
	FREE(temporary_syncpath);
	FREE(syncpath);
	umask(oldmask);
	return ret;
}

/* Forward decl so I don't reorganize the whole file right now */
static int sync_db_read(xlinpm_db_t *db, struct archive *archive,
		struct archive_entry *entry, xlinpm_pkg_t **likely_pkg);

static int _sync_get_validation(xlinpm_pkg_t *pkg)
{
	if(pkg->validation) {
		return pkg->validation;
	}

	if(pkg->md5sum) {
		pkg->validation |= XLINPM_PKG_VALIDATION_MD5SUM;
	}
	if(pkg->sha256sum) {
		pkg->validation |= XLINPM_PKG_VALIDATION_SHA256SUM;
	}
	if(pkg->base64_sig) {
		pkg->validation |= XLINPM_PKG_VALIDATION_SIGNATURE;
	}

	if(!pkg->validation) {
		pkg->validation |= XLINPM_PKG_VALIDATION_NONE;
	}

	return pkg->validation;
}

/** Package sync operations struct accessor. We implement this as a method
 * because we want to reuse the majority of the default_pkg_ops struct and
 * add only a few operations of our own on top.
 */
static const struct pkg_operations *get_sync_pkg_ops(void)
{
	static struct pkg_operations sync_pkg_ops;
	static int sync_pkg_ops_initialized = 0;
	if(!sync_pkg_ops_initialized) {
		sync_pkg_ops = default_pkg_ops;
		sync_pkg_ops.get_validation = _sync_get_validation;
		sync_pkg_ops_initialized = 1;
	}
	return &sync_pkg_ops;
}

static xlinpm_pkg_t *load_pkg_for_entry(xlinpm_db_t *db, const char *entryname,
		const char **entry_filename, xlinpm_pkg_t *likely_pkg)
{
	char *pkgname = NULL, *pkgver = NULL;
	unsigned long pkgname_hash;
	xlinpm_pkg_t *pkg;

	/* get package and db file names */
	if(entry_filename) {
		char *fname = strrchr(entryname, '/');
		if(fname) {
			*entry_filename = fname + 1;
		} else {
			*entry_filename = NULL;
		}
	}
	if(_xlinpm_splitname(entryname, &pkgname, &pkgver, &pkgname_hash) != 0) {
		_xlinpm_log(db->handle, XLINPM_LOG_ERROR,
				_("invalid name for database entry '%s'\n"), entryname);
		return NULL;
	}

	if(likely_pkg && pkgname_hash == likely_pkg->name_hash
			&& strcmp(likely_pkg->name, pkgname) == 0) {
		pkg = likely_pkg;
	} else {
		pkg = _xlinpm_pkghash_find(db->pkgcache, pkgname);
	}
	if(pkg == NULL) {
		pkg = _xlinpm_pkg_new();
		if(pkg == NULL) {
			RET_ERR(db->handle, XLINPM_ERR_MEMORY, NULL);
		}

		pkg->name = pkgname;
		pkg->version = pkgver;
		pkg->name_hash = pkgname_hash;

		pkg->origin = XLINPM_PKG_FROM_SYNCDB;
		pkg->origin_data.db = db;
		pkg->ops = get_sync_pkg_ops();
		pkg->handle = db->handle;

		if(_xlinpm_pkg_check_meta(pkg) != 0) {
			_xlinpm_pkg_free(pkg);
			RET_ERR(db->handle, XLINPM_ERR_PKG_INVALID, NULL);
		}

		/* add to the collection */
		_xlinpm_log(db->handle, XLINPM_LOG_FUNCTION, "adding '%s' to package cache for db '%s'\n",
				pkg->name, db->treename);
		if(_xlinpm_pkghash_add(&db->pkgcache, pkg) == NULL) {
			_xlinpm_pkg_free(pkg);
			RET_ERR(db->handle, XLINPM_ERR_MEMORY, NULL);
		}
	} else {
		free(pkgname);
		free(pkgver);
	}

	return pkg;
}

/* This function doesn't work as well as one might think, as size of database
 * entries varies considerably. Adding signatures nearly doubles the size of a
 * single entry. These  current values are heavily influenced by the upstream defaults;
 * databases with a single signature per package. */
static size_t estimate_package_count(struct stat *st, struct archive *archive)
{
	int per_package;

	switch(_xlinpm_archive_filter_code(archive)) {
		case ARCHIVE_COMPRESSION_NONE:
			per_package = 3015;
			break;
		case ARCHIVE_COMPRESSION_GZIP:
		case ARCHIVE_COMPRESSION_COMPRESS:
			per_package = 464;
			break;
		case ARCHIVE_COMPRESSION_BZIP2:
			per_package = 394;
			break;
		case ARCHIVE_COMPRESSION_LZMA:
		case ARCHIVE_COMPRESSION_XZ:
			per_package = 400;
			break;
#ifdef ARCHIVE_COMPRESSION_UU
		case ARCHIVE_COMPRESSION_UU:
			per_package = 3015 * 4 / 3;
			break;
#endif
		default:
			/* assume it is at least somewhat compressed */
			per_package = 500;
	}

	return (size_t)((st->st_size / per_package) + 1);
}

static int sync_db_populate(xlinpm_db_t *db)
{
	const char *dbpath;
	size_t est_count, count;
	int fd;
	int ret = 0;
	int archive_ret;
	struct stat buf;
	struct archive *archive;
	struct archive_entry *entry;
	xlinpm_pkg_t *pkg = NULL;

	if(db->status & DB_STATUS_INVALID) {
		RET_ERR(db->handle, XLINPM_ERR_DB_INVALID, -1);
	}
	if(db->status & DB_STATUS_MISSING) {
		RET_ERR(db->handle, XLINPM_ERR_DB_NOT_FOUND, -1);
	}
	dbpath = _xlinpm_db_path(db);
	if(!dbpath) {
		/* pm_errno set in _xlinpm_db_path() */
		return -1;
	}

	fd = _xlinpm_open_archive(db->handle, dbpath, &buf,
			&archive, XLINPM_ERR_DB_OPEN);
	if(fd < 0) {
		db->status &= ~DB_STATUS_VALID;
		db->status |= DB_STATUS_INVALID;
		return -1;
	}
	est_count = estimate_package_count(&buf, archive);

	/* currently only .files dbs contain file lists - make flexible when required*/
	if(strcmp(db->handle->dbext, ".files") == 0) {
		/* files databases are about four times larger on average */
		est_count /= 4;
	}

	db->pkgcache = _xlinpm_pkghash_create(est_count);
	if(db->pkgcache == NULL) {
		ret = -1;
		GOTO_ERR(db->handle, XLINPM_ERR_MEMORY, cleanup);
	}

	while((archive_ret = archive_read_next_header(archive, &entry)) == ARCHIVE_OK) {
		mode_t mode = archive_entry_mode(entry);
		if(!S_ISDIR(mode)) {
			/* we have desc or depends - parse it */
			if(sync_db_read(db, archive, entry, &pkg) != 0) {
				_xlinpm_log(db->handle, XLINPM_LOG_ERROR,
						_("could not parse package description file '%s' from db '%s'\n"),
						archive_entry_pathname(entry), db->treename);
				ret = -1;
			}
		}
	}
	/* the db file was successfully read, but contained errors */
	if(ret == -1) {
		db->status &= ~DB_STATUS_VALID;
		db->status |= DB_STATUS_INVALID;
		_xlinpm_db_free_pkgcache(db);
		GOTO_ERR(db->handle, XLINPM_ERR_DB_INVALID, cleanup);
	}
	/* reading the db file failed */
	if(archive_ret != ARCHIVE_EOF) {
		_xlinpm_log(db->handle, XLINPM_LOG_ERROR, _("could not read db '%s' (%s)\n"),
				db->treename, archive_error_string(archive));
		_xlinpm_db_free_pkgcache(db);
		ret = -1;
		GOTO_ERR(db->handle, XLINPM_ERR_LIBARCHIVE, cleanup);
	}

	count = xlinpm_list_count(db->pkgcache->list);
	if(count > 0) {
		db->pkgcache->list = xlinpm_list_msort(db->pkgcache->list,
				count, _xlinpm_pkg_cmp);
	}
	_xlinpm_log(db->handle, XLINPM_LOG_DEBUG,
			"added %zu packages to package cache for db '%s'\n",
			count, db->treename);

cleanup:
	_xlinpm_archive_read_free(archive);
	if(fd >= 0) {
		close(fd);
	}
	return ret;
}

/* This function validates %FILENAME%. filename must be between 3 and
 * PATH_MAX characters and cannot be contain a path */
static int _xlinpm_validate_filename(xlinpm_db_t *db, const char *pkgname,
		const char *filename)
{
	size_t len = strlen(filename);

	if(filename[0] == '.') {
		errno = EINVAL;
		_xlinpm_log(db->handle, XLINPM_LOG_ERROR, _("%s database is inconsistent: filename "
					"of package %s is illegal\n"), db->treename, pkgname);
		return -1;
	} else if(memchr(filename, '/', len) != NULL) {
		errno = EINVAL;
		_xlinpm_log(db->handle, XLINPM_LOG_ERROR, _("%s database is inconsistent: filename "
					"of package %s is illegal\n"), db->treename, pkgname);
		return -1;
	} else if(len > PATH_MAX) {
		errno = EINVAL;
		_xlinpm_log(db->handle, XLINPM_LOG_ERROR, _("%s database is inconsistent: filename "
					"of package %s is too long\n"), db->treename, pkgname);
		return -1;
	}

	return 0;
}

#define READ_NEXT() do { \
	if(_xlinpm_archive_fgets(archive, &buf) != ARCHIVE_OK) goto error; \
	line = buf.line; \
	_xlinpm_strip_newline(line, buf.real_line_size); \
} while(0)

#define READ_AND_STORE(f) do { \
	READ_NEXT(); \
	STRDUP(f, line, goto error); \
} while(0)

#define READ_AND_STORE_ALL(f) do { \
	char *linedup; \
	if(_xlinpm_archive_fgets(archive, &buf) != ARCHIVE_OK) goto error; \
	if(_xlinpm_strip_newline(buf.line, buf.real_line_size) == 0) break; \
	STRDUP(linedup, buf.line, goto error); \
	f = xlinpm_list_add(f, linedup); \
} while(1) /* note the while(1) and not (0) */

#define READ_AND_SPLITDEP(f) do { \
	if(_xlinpm_archive_fgets(archive, &buf) != ARCHIVE_OK) goto error; \
	if(_xlinpm_strip_newline(buf.line, buf.real_line_size) == 0) break; \
	f = xlinpm_list_add(f, xlinpm_dep_from_string(line)); \
} while(1) /* note the while(1) and not (0) */

static int sync_db_read(xlinpm_db_t *db, struct archive *archive,
		struct archive_entry *entry, xlinpm_pkg_t **likely_pkg)
{
	const char *entryname, *filename;
	xlinpm_pkg_t *pkg;
	struct archive_read_buffer buf = {0};

	entryname = archive_entry_pathname(entry);
	if(entryname == NULL) {
		_xlinpm_log(db->handle, XLINPM_LOG_DEBUG,
				"invalid archive entry provided to _xlinpm_sync_db_read, skipping\n");
		return -1;
	}

	_xlinpm_log(db->handle, XLINPM_LOG_FUNCTION, "loading package data from archive entry %s\n",
			entryname);

	/* 512K for a line length seems reasonable */
	buf.max_line_size = 512 * 1024;

	pkg = load_pkg_for_entry(db, entryname, &filename, *likely_pkg);

	if(pkg == NULL) {
		_xlinpm_log(db->handle, XLINPM_LOG_DEBUG,
				"entry %s could not be loaded into %s sync database\n",
				entryname, db->treename);
		return -1;
	}

	if(filename == NULL) {
		/* A file exists outside of a subdirectory. This isn't a read error, so return
		 * success and try to continue on. */
		_xlinpm_log(db->handle, XLINPM_LOG_WARNING, _("unknown database file: %s\n"),
				entryname);
		return 0;
	}

	if(strcmp(filename, "desc") == 0 || strcmp(filename, "depends") == 0
			|| strcmp(filename, "files") == 0) {
		int ret;
		while((ret = _xlinpm_archive_fgets(archive, &buf)) == ARCHIVE_OK) {
			char *line = buf.line;
			if(_xlinpm_strip_newline(line, buf.real_line_size) == 0) {
				/* length of stripped line was zero */
				continue;
			}

			if(strcmp(line, "%NAME%") == 0) {
				READ_NEXT();
				if(strcmp(line, pkg->name) != 0) {
					_xlinpm_log(db->handle, XLINPM_LOG_ERROR, _("%s database is inconsistent: name "
								"mismatch on package %s\n"), db->treename, pkg->name);
				}
			} else if(strcmp(line, "%VERSION%") == 0) {
				READ_NEXT();
				if(strcmp(line, pkg->version) != 0) {
					_xlinpm_log(db->handle, XLINPM_LOG_ERROR, _("%s database is inconsistent: version "
								"mismatch on package %s\n"), db->treename, pkg->name);
				}
			} else if(strcmp(line, "%FILENAME%") == 0) {
				READ_AND_STORE(pkg->filename);
				if(_xlinpm_validate_filename(db, pkg->name, pkg->filename) < 0) {
					return -1;
				}
			} else if(strcmp(line, "%BASE%") == 0) {
				READ_AND_STORE(pkg->base);
			} else if(strcmp(line, "%DESC%") == 0) {
				READ_AND_STORE(pkg->desc);
			} else if(strcmp(line, "%GROUPS%") == 0) {
				READ_AND_STORE_ALL(pkg->groups);
			} else if(strcmp(line, "%URL%") == 0) {
				READ_AND_STORE(pkg->url);
			} else if(strcmp(line, "%LICENSE%") == 0) {
				READ_AND_STORE_ALL(pkg->licenses);
			} else if(strcmp(line, "%ARCH%") == 0) {
				READ_AND_STORE(pkg->arch);
			} else if(strcmp(line, "%BUILDDATE%") == 0) {
				READ_NEXT();
				pkg->builddate = _xlinpm_parsedate(line);
			} else if(strcmp(line, "%PACKAGER%") == 0) {
				READ_AND_STORE(pkg->packager);
			} else if(strcmp(line, "%CSIZE%") == 0) {
				READ_NEXT();
				pkg->size = _xlinpm_strtoofft(line);
			} else if(strcmp(line, "%ISIZE%") == 0) {
				READ_NEXT();
				pkg->isize = _xlinpm_strtoofft(line);
			} else if(strcmp(line, "%MD5SUM%") == 0) {
				READ_AND_STORE(pkg->md5sum);
			} else if(strcmp(line, "%SHA256SUM%") == 0) {
				READ_AND_STORE(pkg->sha256sum);
			} else if(strcmp(line, "%PGPSIG%") == 0) {
				READ_AND_STORE(pkg->base64_sig);
			} else if(strcmp(line, "%REPLACES%") == 0) {
				READ_AND_SPLITDEP(pkg->replaces);
			} else if(strcmp(line, "%DEPENDS%") == 0) {
				READ_AND_SPLITDEP(pkg->depends);
			} else if(strcmp(line, "%OPTDEPENDS%") == 0) {
				READ_AND_SPLITDEP(pkg->optdepends);
			} else if(strcmp(line, "%MAKEDEPENDS%") == 0) {
				READ_AND_SPLITDEP(pkg->makedepends);
			} else if(strcmp(line, "%CHECKDEPENDS%") == 0) {
				READ_AND_SPLITDEP(pkg->checkdepends);
			} else if(strcmp(line, "%CONFLICTS%") == 0) {
				READ_AND_SPLITDEP(pkg->conflicts);
			} else if(strcmp(line, "%PROVIDES%") == 0) {
				READ_AND_SPLITDEP(pkg->provides);
			} else if(strcmp(line, "%FILES%") == 0) {
				/* TODO: this could lazy load if there is future demand */
				size_t files_count = 0, files_size = 0;
				xlinpm_file_t *files = NULL;

				while(1) {
					if(_xlinpm_archive_fgets(archive, &buf) != ARCHIVE_OK) {
						goto error;
					}
					line = buf.line;
					if(_xlinpm_strip_newline(line, buf.real_line_size) == 0) {
						break;
					}

					if(!_xlinpm_greedy_grow((void **)&files, &files_size,
								(files_count ? (files_count + 1) * sizeof(xlinpm_file_t) : 8 * sizeof(xlinpm_file_t)))) {
						goto error;
					}
					STRDUP(files[files_count].name, line, goto error);
					files_count++;
				}
				/* attempt to hand back any memory we don't need */
				if(files_count > 0) {
					REALLOC(files, sizeof(xlinpm_file_t) * files_count, (void)0);
				} else {
					FREE(files);
				}
				pkg->files.count = files_count;
				pkg->files.files = files;
				_xlinpm_filelist_sort(&pkg->files);
			} else if(strcmp(line, "%DATA%") == 0) {
				xlinpm_list_t *i, *lines = NULL;
				READ_AND_STORE_ALL(lines);
				for(i = lines; i; i = i->next) {
					xlinpm_pkg_xdata_t *pd = _xlinpm_pkg_parse_xdata(i->data);
					if(pd == NULL || !xlinpm_list_append(&pkg->xdata, pd)) {
						_xlinpm_pkg_xdata_free(pd);
						FREELIST(lines);
						goto error;
					}
				}
				FREELIST(lines);
			} else {
				_xlinpm_log(db->handle, XLINPM_LOG_WARNING, _("%s: unknown key '%s' in sync database\n"), pkg->name, line);
				xlinpm_list_t *lines = NULL;
				READ_AND_STORE_ALL(lines);
				FREELIST(lines);
			}
		}
		if(ret != ARCHIVE_EOF) {
			goto error;
		}
		*likely_pkg = pkg;
	} else {
		/* unknown database file */
		_xlinpm_log(db->handle, XLINPM_LOG_DEBUG, "unknown database file: %s\n", filename);
	}

	return 0;

error:
	_xlinpm_log(db->handle, XLINPM_LOG_DEBUG, "error parsing database file: %s\n", filename);
	return -1;
}

struct db_operations sync_db_ops = {
	.validate         = sync_db_validate,
	.populate         = sync_db_populate,
	.unregister       = _xlinpm_db_unregister,
};

xlinpm_db_t *_xlinpm_db_register_sync(xlinpm_handle_t *handle, const char *treename,
		int level)
{
	xlinpm_db_t *db;

	_xlinpm_log(handle, XLINPM_LOG_DEBUG, "registering sync database '%s'\n", treename);

#ifndef HAVE_LIBGPGME
	if(level != 0 && level != XLINPM_SIG_USE_DEFAULT) {
		RET_ERR(handle, XLINPM_ERR_MISSING_CAPABILITY_SIGNATURES, NULL);
	}
#endif

	db = _xlinpm_db_new(treename, 0);
	if(db == NULL) {
		RET_ERR(handle, XLINPM_ERR_DB_CREATE, NULL);
	}
	db->ops = &sync_db_ops;
	db->handle = handle;
	db->siglevel = level;

	sync_db_validate(db);

	handle->dbs_sync = xlinpm_list_add(handle->dbs_sync, db);
	return db;
}
