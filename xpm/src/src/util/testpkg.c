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

#include <xpm.h>
#include "util.h" /* For Localization */

__attribute__((format(printf, 3, 0)))
static void output_cb(void *ctx, xpm_loglevel_t level, const char *fmt, va_list args)
{
	(void)ctx;
	if(fmt[0] == '\0') {
		return;
	}
	switch(level) {
		case XPM_LOG_ERROR: printf(_("error: ")); break;
		case XPM_LOG_WARNING: printf(_("warning: ")); break;
		default: return; /* skip other messages */
	}
	vprintf(fmt, args);
}

int main(int argc, char *argv[])
{
	int retval = 1; /* default = false */
	xpm_handle_t *handle;
	xpm_errno_t err;
	xpm_pkg_t *pkg = NULL;
	const int siglevel = XPM_SIG_PACKAGE | XPM_SIG_PACKAGE_OPTIONAL;

#if defined(ENABLE_NLS)
	bindtextdomain(PACKAGE, LOCALEDIR);
#endif

	if(argc != 2) {
		fprintf(stderr, "testpkg (xpm) v" PACKAGE_VERSION "\n\n");
		fprintf(stderr,	_("Test a xpm package for validity.\n\n"));
		fprintf(stderr,	_("Usage: testpkg <package file>\n"));
		return 1;
	}

	handle = xpm_initialize(ROOTDIR, DBPATH, &err);
	if(!handle) {
		fprintf(stderr, _("cannot initialize xpm: %s\n"), xpm_strerror(err));
		return 1;
	}

	/* let us get log messages from libxpm */
	xpm_option_set_logcb(handle, output_cb, NULL);

	/* set gpgdir to default */
	xpm_option_set_gpgdir(handle, GPGDIR);

	if(xpm_pkg_load(handle, argv[1], 1, siglevel, &pkg) == -1
			|| pkg == NULL) {
		err = xpm_errno(handle);
		switch(err) {
			case XPM_ERR_PKG_NOT_FOUND:
				printf(_("Cannot find the given file.\n"));
				break;
			case XPM_ERR_PKG_OPEN:
				printf(_("Cannot open the given file.\n"));
				break;
			case XPM_ERR_LIBARCHIVE:
			case XPM_ERR_PKG_INVALID:
				printf(_("Package is invalid.\n"));
				break;
			default:
				printf(_("libxpm error: %s\n"), xpm_strerror(err));
				break;
		}
		retval = 1;
	} else {
		xpm_pkg_free(pkg);
		printf(_("Package is valid.\n"));
		retval = 0;
	}

	if(xpm_release(handle) == -1) {
		fprintf(stderr, _("error releasing xpm\n"));
	}

	return retval;
}
