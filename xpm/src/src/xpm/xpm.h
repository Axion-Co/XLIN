/*
 *  xpm.h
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
#ifndef PM_XPM_H
#define PM_XPM_H

#include <xlinpm_list.h>

#define XPM_CALLER_PREFIX "XPM"

/* database.c */
int xpm_database(xlinpm_list_t *targets);
/* deptest.c */
int xpm_deptest(xlinpm_list_t *targets);
/* files.c */
int xpm_files(xlinpm_list_t *files);
/* query.c */
int xpm_query(xlinpm_list_t *targets);
/* remove.c */
int xpm_remove(xlinpm_list_t *targets);
/* sync.c */
int xpm_sync(xlinpm_list_t *targets);
int sync_prepare_execute(void);
/* upgrade.c */
int xpm_upgrade(xlinpm_list_t *targets);

#endif /* PM_XPM_H */
