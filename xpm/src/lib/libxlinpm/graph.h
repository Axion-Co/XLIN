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
#ifndef XLINPM_GRAPH_H
#define XLINPM_GRAPH_H

#include <sys/types.h> /* off_t */

#include "xlinpm_list.h"

enum _xlinpm_graph_vertex_state {
	XLINPM_GRAPH_STATE_UNPROCESSED,
	XLINPM_GRAPH_STATE_PROCESSING,
	XLINPM_GRAPH_STATE_PROCESSED
};

typedef struct _xlinpm_graph_t {
	void *data;
	struct _xlinpm_graph_t *parent; /* where did we come from? */
	xlinpm_list_t *children;
	xlinpm_list_t *iterator; /* used for DFS without recursion */
	off_t weight; /* weight of the node */
	enum _xlinpm_graph_vertex_state state;
} xlinpm_graph_t;

xlinpm_graph_t *_xlinpm_graph_new(void);
void _xlinpm_graph_free(void *data);

#endif /* XLINPM_GRAPH_H */
