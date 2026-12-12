/*
 *  graph.c - helpful graph structure and setup/teardown methods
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

#include "graph.h"
#include "util.h"
#include "log.h"

xlinpm_graph_t *_xlinpm_graph_new(void)
{
	xlinpm_graph_t *graph = NULL;

	CALLOC(graph, 1, sizeof(xlinpm_graph_t), return NULL);
	return graph;
}

void _xlinpm_graph_free(void *data)
{
	ASSERT(data != NULL, return);
	xlinpm_graph_t *graph = data;
	xlinpm_list_free(graph->children);
	free(graph);
}
