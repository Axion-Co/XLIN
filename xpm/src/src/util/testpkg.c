/*
 *  testpkg.c : Test a xpm package for validity
 *
 *  Copyright (c) 2007-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2007 by Aaron Griffin <aaronmgriffin@gmail.com>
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

#include <stdio.h> /* printf */
#include <stdarg.h> /* va_list */

#include <xlinpm.h>
#include "util.h" /* For Localization */

__attribute__((format(printf, 3, 0)))
static void output_cb(void *ctx, xlinpm_loglevel_t level, const char *fmt, va_list args)
{
	(void)ctx;
	if(fmt[0] == '\0') {
		return;
	}
	switch(level) {
		case XLINPM_LOG_ERROR: printf(_("error: ")); break;
		case XLINPM_LOG_WARNING: printf(_("warning: ")); break;
		default: return; /* skip other messages */
	}
	vprintf(fmt, args);
}

int main(int argc, char *argv[])
{
	int retval = 1; /* default = false */
	xlinpm_handle_t *handle;
	xlinpm_errno_t err;
	xlinpm_pkg_t *pkg = NULL;
	const int siglevel = XLINPM_SIG_PACKAGE | XLINPM_SIG_PACKAGE_OPTIONAL;

#if defined(ENABLE_NLS)
	bindtextdomain(PACKAGE, LOCALEDIR);
#endif

	if(argc != 2) {
		fprintf(stderr, "testpkg (xpm) v" PACKAGE_VERSION "\n\n");
		fprintf(stderr,	_("Test a xpm package for validity.\n\n"));
		fprintf(stderr,	_("Usage: testpkg <package file>\n"));
		return 1;
	}

	handle = xlinpm_initialize(ROOTDIR, DBPATH, &err);
	if(!handle) {
		fprintf(stderr, _("cannot initialize xlinpm: %s\n"), xlinpm_strerror(err));
		return 1;
	}

	/* let us get log messages from libxlinpm */
	xlinpm_option_set_logcb(handle, output_cb, NULL);

	/* set gpgdir to default */
	xlinpm_option_set_gpgdir(handle, GPGDIR);

	if(xlinpm_pkg_load(handle, argv[1], 1, siglevel, &pkg) == -1
			|| pkg == NULL) {
		err = xlinpm_errno(handle);
		switch(err) {
			case XLINPM_ERR_PKG_NOT_FOUND:
				printf(_("Cannot find the given file.\n"));
				break;
			case XLINPM_ERR_PKG_OPEN:
				printf(_("Cannot open the given file.\n"));
				break;
			case XLINPM_ERR_LIBARCHIVE:
			case XLINPM_ERR_PKG_INVALID:
				printf(_("Package is invalid.\n"));
				break;
			default:
				printf(_("libxlinpm error: %s\n"), xlinpm_strerror(err));
				break;
		}
		retval = 1;
	} else {
		xlinpm_pkg_free(pkg);
		printf(_("Package is valid.\n"));
		retval = 0;
	}

	if(xlinpm_release(handle) == -1) {
		fprintf(stderr, _("error releasing xlinpm\n"));
	}

	return retval;
}
