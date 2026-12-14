/**
 * Copyright (C) The Q2Admin contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

// Room for the longest message anything actually queues; a kick reason
// longer than this is truncated rather than kept whole.
#define MAX_QCMD_STR    256

typedef struct {
    byte command;
    float timeout;      // more of a "delay", time to wait before processing
    unsigned long data;
    char str[MAX_QCMD_STR];     // a copy, not the caller's pointer - see addCmdQueue()
} cmd_queue_t;

void addCmdQueue(int client, byte command, float timeout, unsigned long data, char *str);
bool getCommandFromQueue(int client, byte *command, unsigned long *data, char *str, size_t size);
void removeClientCommand(int client, byte command);
void removeClientCommands(int client);
