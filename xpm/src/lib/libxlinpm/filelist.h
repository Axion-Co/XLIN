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
#ifndef XLINPM_FILELIST_H
#define XLINPM_FILELIST_H

#include "xlinpm.h"

xlinpm_list_t *_xlinpm_filelist_difference(xlinpm_filelist_t *filesA,
		xlinpm_filelist_t *filesB);

xlinpm_list_t *_xlinpm_filelist_intersection(xlinpm_filelist_t *filesA,
		xlinpm_filelist_t *filesB);

void _xlinpm_filelist_sort(xlinpm_filelist_t *filelist);

#endif /* XLINPM_FILELIST_H */
