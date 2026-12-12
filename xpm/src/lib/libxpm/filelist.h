/*
 *  filelist.h
 *
 *  Copyright (c) 2012-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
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
#ifndef XPM_FILELIST_H
#define XPM_FILELIST_H

#include "xpm.h"

xpm_list_t *_xpm_filelist_difference(xpm_filelist_t *filesA,
		xpm_filelist_t *filesB);

xpm_list_t *_xpm_filelist_intersection(xpm_filelist_t *filesA,
		xpm_filelist_t *filesB);

void _xpm_filelist_sort(xpm_filelist_t *filelist);

#endif /* XPM_FILELIST_H */
