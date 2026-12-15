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

#include "g_local.h"

/**
 * Add an operation (command) to the queue for a particular client. The queue
 * is processed one item per frame run. The only exception is the QCMD_DISCONNECT
 * command, that is handled immediately, not waiting for the next runframe()
 * and regardless of how many items are in the queue ahead of it.
 *
 * Args:
 *   client -  The proxyinfo index of the client this applies to
 *   command - What operation should be done. These are the QCMD_* values
 *   delay -   Seconds from now when this operation should be handled. This
 *             is a float in seconds in the future relative to the q2admin's
 *             `ltime` var. The timeout decides when the command will be
 *             run, not how long it takes for the result.
 *   data -    A long usually an array index for something.
 *   str -     A string relevant to the operations. For example when kicking
 *             a client, this would be the message displayed regarding the
 *             kick. Copied into the entry, not kept as a pointer: commands
 *             are processed a frame or more later, and callers pass va()
 *             results (8 rotating static buffers), the shared global
 *             `buffer`, and ban messages that readBanLists() can free in
 *             the meantime. May be NULL, which stores an empty string.
 */
void addCmdQueue(int client, byte command, float delay, unsigned long data, char *str) {
    char tmptext[128];

    // Bounded before the store rather than after it. The safety check at the
    // bottom only flags the client and hands "kick" to the engine's command
    // buffer, which runs later, and nothing stops more commands arriving in
    // the meantime - so the five slots between ALLOWED_MAXCMDS_SAFETY and
    // ALLOWED_MAXCMDS are slack, not a guarantee. cmdQueue[ALLOWED_MAXCMDS]
    // begins exactly on maxCmds, so a single write past the end sets the
    // count to the command byte and the queue wraps back over the client's
    // own state: clientcommand, teststr, charindex, then logfilenum, which
    // indexes logFiles[] with no bound of its own.
    //
    // Dropping the command is safe here: the queue only gets this deep after
    // the check below has already set CCMD_KICKED and asked the engine to
    // kick, so the client is on their way out either way.
    if (proxyinfo[client].maxCmds >= ALLOWED_MAXCMDS) {
        return;
    }

    proxyinfo[client].cmdQueue[proxyinfo[client].maxCmds].command = command;
    proxyinfo[client].cmdQueue[proxyinfo[client].maxCmds].timeout = ltime + delay;
    proxyinfo[client].cmdQueue[proxyinfo[client].maxCmds].data = data;
    Q_strlcpy(proxyinfo[client].cmdQueue[proxyinfo[client].maxCmds].str,
            str ? str : "", MAX_QCMD_STR);
    proxyinfo[client].maxCmds++;

    if (command == QCMD_DISCONNECT) {
        cprintf_internal(NULL, PRINT_HIGH, "%s is being disconnected: %s.\n", NAME(client),
                proxyinfo[client].cmdQueue[proxyinfo[client].maxCmds - 1].str);
    }

    if (proxyinfo[client].maxCmds >= ALLOWED_MAXCMDS_SAFETY) {
        proxyinfo[client].clientcommand |= CCMD_KICKED;
        gi.bprintf(PRINT_HIGH, "%s tried to flood the server.\n", NAME(client));
        Q_snprintf(tmptext, sizeof(tmptext), "kick %d\n", client);
        gi.AddCommandString(tmptext);
    }
}

/**
 * Pop the next command off the client's queue. If the timeout is still in the
 * future, skip it.
 *
 * str/size: where to copy the entry's message, or NULL to ignore it. Copied
 *           out rather than pointed at, because the entry is removed and the
 *           ones behind it shift down over it before this returns.
 */
bool getCommandFromQueue(int client, byte *command, unsigned long *data, char *str, size_t size) {
    unsigned int i;

    for (i = 0; i < proxyinfo[client].maxCmds; i++) {
        if (proxyinfo[client].cmdQueue[i].timeout < ltime) {
            *command = proxyinfo[client].cmdQueue[i].command;
            *data = proxyinfo[client].cmdQueue[i].data;

            if (str && size) {
                Q_strlcpy(str, proxyinfo[client].cmdQueue[i].str, size);
            }

            // remove command
            proxyinfo[client].maxCmds--;

            // the queue has multiple commands, shift them over
            if (i < proxyinfo[client].maxCmds) {
                q2a_memmove(
                    proxyinfo[client].cmdQueue + i,
                    proxyinfo[client].cmdQueue + i + 1,
                    (proxyinfo[client].maxCmds - i) * sizeof(cmd_queue_t)
                );
            }
            return true;
        }
    }
    return false;
}

/**
 * Delete a command from the client's queue
 */
void removeClientCommand(int client, byte command) {
    unsigned int i = 0;

    while (i < proxyinfo[client].maxCmds) {
        if (proxyinfo[client].cmdQueue[i].command == command) {
            proxyinfo[client].maxCmds--;
            if (i < proxyinfo[client].maxCmds) {
                q2a_memmove(
                    proxyinfo[client].cmdQueue + i,
                    proxyinfo[client].cmdQueue + i + 1,
                    (proxyinfo[client].maxCmds - i) * sizeof(cmd_queue_t)
                );
            }
        } else {
            i++;
        }
    }
}

/**
 * Delete all commands from the queue.
 */
void removeClientCommands(int client) {
    proxyinfo[client].maxCmds = 0;
}
