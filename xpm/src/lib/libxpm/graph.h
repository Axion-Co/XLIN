/*
 *  graph.h - helpful graph structure and setup/teardown methods
 *
 *  Copyright (c) 2007-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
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
#ifndef XPM_GRAPH_H
#define XPM_GRAPH_H

#include <sys/types.h> /* off_t */

#include "xpm_list.h"

enum _xpm_graph_vertex_state {
	XPM_GRAPH_STATE_UNPROCESSED,
	XPM_GRAPH_STATE_PROCESSING,
	XPM_GRAPH_STATE_PROCESSED
};

typedef struct _xpm_graph_t {
	void *data;
	struct _xpm_graph_t *parent; /* where did we come from? */
	xpm_list_t *children;
	xpm_list_t *iterator; /* used for DFS without recursion */
	off_t weight; /* weight of the node */
	enum _xpm_graph_vertex_state state;
} xpm_graph_t;

xpm_graph_t *_xpm_graph_new(void);
void _xpm_graph_free(void *data);

#endif /* XPM_GRAPH_H */
