/*
 *  backup.h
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
#ifndef XPM_BACKUP_H
#define XPM_BACKUP_H

#include "xpm_list.h"
#include "xpm.h"

int _xpm_split_backup(const char *string, xpm_backup_t **backup);
xpm_backup_t *_xpm_needbackup(const char *file, xpm_pkg_t *pkg);
void _xpm_backup_free(xpm_backup_t *backup);
xpm_backup_t *_xpm_backup_dup(const xpm_backup_t *backup);

#endif /* XPM_BACKUP_H */
