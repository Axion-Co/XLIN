/*
 *  sandbox.h
 *
 *  Copyright (c) 2021-2022 Pacman Development Team <pacman-dev@lists.archlinux.org>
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

#ifndef XLINPM_SANDBOX_H
#define XLINPM_SANDBOX_H

#include <stdbool.h>

/* utility function to test if sandboxing should be used */
bool _xlinpm_use_sandbox(xlinpm_handle_t *handle);

/* The type of callbacks that can happen during a sandboxed operation */
typedef enum {
	XLINPM_SANDBOX_CB_LOG,
	XLINPM_SANDBOX_CB_DOWNLOAD
} _xlinpm_sandbox_callback_t;

typedef struct {
	int callback_pipe;
} _xlinpm_sandbox_callback_context;


/* Sandbox callbacks */

__attribute__((format(printf, 3, 0)))
void _xlinpm_sandbox_cb_log(void *ctx, xlinpm_loglevel_t level, const char *fmt, va_list args);

void _xlinpm_sandbox_cb_dl(void *ctx, const char *filename, xlinpm_download_event_type_t event, void *data);


/* Functions to capture sandbox callbacks and convert them to xlinpm callbacks */

bool _xlinpm_sandbox_process_cb_log(xlinpm_handle_t *handle, int callback_pipe);
bool _xlinpm_sandbox_process_cb_download(xlinpm_handle_t *handle, int callback_pipe);


#endif /* XLINPM_SANDBOX_H */
