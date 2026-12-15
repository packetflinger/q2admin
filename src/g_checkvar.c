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

checkvar_t checkvarList[CHECKVAR_MAX];
bool checkvarcmds_enable = true;
int checkvar_poll_time = 60;
int maxcheckvars = 0;

/**
 * Set the polling interval from the config file, refusing anything short
 * enough to stop the unanswered-probe check firing (see
 * CHECKVAR_MIN_POLL_TIME). Mirrors clientsidetimeoutInit().
 */
void checkvar_poll_timeInit(char *arg) {
    checkvar_poll_time = q2a_atoi(arg);
    if (checkvar_poll_time < CHECKVAR_MIN_POLL_TIME) {
        checkvar_poll_time = CHECKVAR_MIN_POLL_TIME;
    }
}

/**
 * The console half of the above, which also reports the value back so an
 * admin who asked for something below the floor can see what they got.
 */
void checkvar_poll_timeRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        checkvar_poll_time = q2a_atoi(gi.argv(startarg));
        if (checkvar_poll_time < CHECKVAR_MIN_POLL_TIME) {
            checkvar_poll_time = CHECKVAR_MIN_POLL_TIME;
        }
    }
    cprintf_internal(ent, PRINT_HIGH, "checkvar_poll_time = %d\n", checkvar_poll_time);
}

/**
 * Read in the checkvar config from disk.
 */
bool ReadCheckVarFile(char *checkvarname) {
    FILE *checkvarfile;
    unsigned int uptoLine = 0;

    if (maxcheckvars >= CHECKVAR_MAX) {
        return false;
    }

    checkvarfile = fopen(checkvarname, "rt");
    if (!checkvarfile) {
        return false;
    }

    while (fgets(buffer, 256, checkvarfile)) {
        char *cp = buffer;
        int len;

        // remove '\n'
        len = q2a_strlen(buffer);
        len -= 1;
        if (buffer[len] == '\n') {
            buffer[len] = 0x0;
        }

        SKIPBLANK(cp);
        uptoLine++;
        if (startContains(cp, "CT:") || startContains(cp, "RG:")) {
            if (*cp == 'C') {
                checkvarList[maxcheckvars].type = CV_CONSTANT;
            } else if (*cp == 'R') {
                checkvarList[maxcheckvars].type = CV_RANGE;
            }

            cp += 3;
            SKIPBLANK(cp);

            if (*cp != '\"') {
                gi.dprintf("Error loading CHECKVAR from line %d in file %s, \" not found\n", uptoLine, checkvarname);
                continue;
            }

            cp++;
            cp = processString(checkvarList[maxcheckvars].variablename, cp, sizeof (checkvarList[maxcheckvars].variablename) - 1, '\"');

            // make sure you are at the end quote
            while (*cp && *cp != '\"') {
                cp++;
            }

            if (*cp == 0) {
                gi.dprintf("Error loading CHECKVAR from line %d in file %s, unexcepted end of line\n", uptoLine, checkvarname);
                continue;
            }

            cp++;

            if (isBlank(checkvarList[maxcheckvars].variablename)) {
                gi.dprintf("Error loading CHECKVAR from line %d in file %s, blank variable name\n", uptoLine, checkvarname);
                continue;
            }

            SKIPBLANK(cp);

            if (checkvarList[maxcheckvars].type == CV_CONSTANT) {
                if (*cp != '\"') {
                    gi.dprintf("Error loading CHECKVAR from line %d in file %s, \" not found\n", uptoLine, checkvarname);
                    continue;
                }
                cp++;
                cp = processString(checkvarList[maxcheckvars].value, cp, sizeof (checkvarList[maxcheckvars].value) - 1, '\"');
                continue;
            }
            else if (checkvarList[maxcheckvars].type == CV_RANGE) {
                char rangevalue[50];

                if (*cp != '\"') {
                    gi.dprintf("Error loading CHECKVAR from line %d in file %s, \" not found\n", uptoLine, checkvarname);
                    continue;
                }

                cp++;
                cp = processString(rangevalue, cp, sizeof (rangevalue) - 1, '\"');

                checkvarList[maxcheckvars].lower = q2a_atof(rangevalue);

                while (*cp && *cp != '\"') {
                    cp++;
                }

                if (*cp == 0) {
                    gi.dprintf("Error loading CHECKVAR from line %d in file %s, unexcepted end of line\n", uptoLine, checkvarname);
                    continue;
                }

                cp++;
                SKIPBLANK(cp);

                if (*cp != '\"') {
                    gi.dprintf("Error loading CHECKVAR from line %d in file %s, \" not found\n", uptoLine, checkvarname);
                    continue;
                }

                cp++;
                cp = processString(rangevalue, cp, sizeof (rangevalue) - 1, '\"');
                checkvarList[maxcheckvars].upper = q2a_atof(rangevalue);
            }
            maxcheckvars++;
            if (maxcheckvars >= CHECKVAR_MAX) {
                break;
            }
        } else if (!(cp[0] == ';' || cp[0] == '\n' || isBlank(cp))) {
            gi.dprintf("Error loading CHECKVAR from line %d in file %s\n", uptoLine, checkvarname);
        }
    }
    fclose(checkvarfile);
    return true;
}

/**
 * Parse the lists from the q2 directory first then the mod directory.
 */
void readCheckVarLists(void) {
    bool ret;

    maxcheckvars = 0;
    ret = ReadCheckVarFile(configfile_cvar->string);
    Q_snprintf(buffer, sizeof(buffer), "%s/%s", moddir, configfile_cvar->string);
    if (ReadCheckVarFile(buffer)) {
        ret = true;
    }
    if (!ret) {
        logEvent(LT_INTERNALWARN, 0, NULL, va("%s could not be found", configfile_cvar), IW_CHECKVARSETUPLOAD, 0.0, true);
    }
}

/**
 * Manually reload lists from disk
 */
void reloadCheckVarFileRun(int startarg, edict_t *ent, int client) {
    readCheckVarLists();
    cprintf_internal(ent, PRINT_HIGH, "Check-Variables reloaded.\n");
}

/**
 * Ask the client for the value of one of the variables in the list.
 */
void checkVariableTest(edict_t *ent, int client, int idx) {
    if (checkvarcmds_enable) {
        if (idx >= maxcheckvars) {
            idx = 0;
        }
        if (maxcheckvars) {
            proxyinfo[client].checkvar_idx = idx;
            proxyinfo[client].checkvar_deadline[idx] = ltime + PROBE_DEADLINE;
            randomString(proxyinfo[client].hack_checkvar, RANDOM_STRING_LENGTH);
            Q_snprintf(
                    buffer,
                    sizeof(buffer),
                    "%s $%s\n",
                    proxyinfo[client].hack_checkvar,
                    checkvarList[idx].variablename
            );
            stuffPlayer(ent, buffer);
            idx++;
        }
    } else {
        idx = 0;
    }
    addCmdQueue(client, QCMD_CHECKVARTESTS, (float) checkvar_poll_time, idx, 0);
}

/**
 * See if the value returned from the client matches the record and adjust it
 * if necessary.
 */
void checkVariableValid(edict_t *ent, int client, char *value) {
    switch (checkvarList[proxyinfo[client].checkvar_idx].type) {
        case CV_CONSTANT:
            if (q2a_strcmp(checkvarList[proxyinfo[client].checkvar_idx].value, value) != 0) {
                Q_snprintf(
                        buffer,
                        sizeof(buffer),
                        "%s %s\n",
                        checkvarList[proxyinfo[client].checkvar_idx].variablename,
                        checkvarList[proxyinfo[client].checkvar_idx].value
                );
                stuffPlayer(ent, buffer);
            }
            break;
        case CV_RANGE:
        {
            double fvalue = q2a_atof(value);

            if (fvalue < checkvarList[proxyinfo[client].checkvar_idx].lower) {
                Q_snprintf(
                        buffer,
                        sizeof(buffer),
                        "%s %g\n",
                        checkvarList[proxyinfo[client].checkvar_idx].variablename,
                        checkvarList[proxyinfo[client].checkvar_idx].lower
                );
                stuffPlayer(ent, buffer);
            } else if (fvalue > checkvarList[proxyinfo[client].checkvar_idx].upper) {
                Q_snprintf(
                        buffer,
                        sizeof(buffer),
                        "%s %g\n",
                        checkvarList[proxyinfo[client].checkvar_idx].variablename,
                        checkvarList[proxyinfo[client].checkvar_idx].upper
                );
                stuffPlayer(ent, buffer);
            }
            break;
        }
    }
}

/**
 * Manually start displaying all the checkvar rules
 */
void listcheckvarsRun(int startarg, edict_t *ent, int client) {
    addCmdQueue(client, QCMD_DISPCHECKVAR, 0, 0, 0);
    cprintf_internal(ent, PRINT_HIGH, "Start Check-Variables List:\n");
}

/**
 * Shows one checkvar entry per frame
 */
void displayNextCheckvar(edict_t *ent, int client, long checkvarcmd) {
    if (checkvarcmd < maxcheckvars) {
        switch (checkvarList[checkvarcmd].type) {
            case CV_CONSTANT:
                cprintf_internal(ent, PRINT_HIGH, "%4ld CT: %s = \"%s\"\n", checkvarcmd + 1, checkvarList[checkvarcmd].variablename, checkvarList[checkvarcmd].value);
                break;

            case CV_RANGE:
                cprintf_internal(ent, PRINT_HIGH, "%4ld RG: %s = %g to %g\n", checkvarcmd + 1, checkvarList[checkvarcmd].variablename, checkvarList[checkvarcmd].lower, checkvarList[checkvarcmd].upper);
                break;
        }
        checkvarcmd++;
        addCmdQueue(client, QCMD_DISPCHECKVAR, 0, checkvarcmd, 0);
    } else {
        cprintf_internal(ent, PRINT_HIGH, "End Check-Variables List\n");
    }
}

/**
 * Manually add a checkvar entry to the active list
 */
void checkvarcmdRun(int startarg, edict_t *ent, int client) {
    char *cmd;

    if (maxcheckvars >= CHECKVAR_MAX) {
        cprintf_internal(ent, PRINT_HIGH, "Sorry, maximum number of variables to check has been reached.\n");
        return;
    }

    if (gi.argc() <= startarg + 2) {
        cprintf_internal(ent, PRINT_HIGH, CHECKVARCMD);
        return;
    }

    cmd = gi.argv(startarg);
    startarg++;

    if (Q_stricmp(cmd, "CT") == 0) {
        checkvarList[maxcheckvars].type = CV_CONSTANT;
    } else if (Q_stricmp(cmd, "RG") == 0) {
        checkvarList[maxcheckvars].type = CV_RANGE;
    } else {
        cprintf_internal(ent, PRINT_HIGH, CHECKVARCMD);
        return;
    }

    cmd = gi.argv(startarg);
    startarg++;

    if (isBlank(cmd)) {
        cprintf_internal(ent, PRINT_HIGH, CHECKVARCMD);
        return;
    }

    processString(checkvarList[maxcheckvars].variablename, cmd, sizeof (checkvarList[maxcheckvars].variablename) - 1, 0);

    switch (checkvarList[maxcheckvars].type) {
        case CV_CONSTANT:
            cmd = gi.argv(startarg);
            processString(checkvarList[maxcheckvars].value, cmd, sizeof (checkvarList[maxcheckvars].value) - 1, 0);
            break;

        case CV_RANGE:
            cmd = gi.argv(startarg);
            startarg++;
            checkvarList[maxcheckvars].lower = q2a_atof(cmd);

            if (gi.argc() <= startarg) {
                cprintf_internal(ent, PRINT_HIGH, CHECKVARCMD);
                return;
            }

            cmd = gi.argv(startarg);
            checkvarList[maxcheckvars].upper = q2a_atof(cmd);
            break;
    }

    switch (checkvarList[maxcheckvars].type) {
        case CV_CONSTANT:
            cprintf_internal(ent, PRINT_HIGH, "%4d CT: %s = \"%s\"\n", maxcheckvars + 1, checkvarList[maxcheckvars].variablename, checkvarList[maxcheckvars].value);
            break;

        case CV_RANGE:
            cprintf_internal(ent, PRINT_HIGH, "%4d RG: %s = %g to %g\n", maxcheckvars + 1, checkvarList[maxcheckvars].variablename, checkvarList[maxcheckvars].lower, checkvarList[maxcheckvars].upper);
            break;
    }
    maxcheckvars++;
}

/**
 * Manually delete a checkvar entry from the list.
 */
void checkvarDelRun(int startarg, edict_t *ent, int client) {
    int checkvar;

    if (gi.argc() <= startarg) {
        cprintf_internal(ent, PRINT_HIGH, CHECKVARDELCMD);
        return;
    }
    checkvar = q2a_atoi(gi.argv(startarg));
    if (checkvar < 1 || checkvar > maxcheckvars) {
        cprintf_internal(ent, PRINT_HIGH, CHECKVARDELCMD);
        return;
    }
    checkvar--;
    if (checkvar + 1 < maxcheckvars) {
        q2a_memmove((checkvarList + checkvar), (checkvarList + checkvar + 1), sizeof (checkvar_t) * (maxcheckvars - checkvar));
    }
    maxcheckvars--;
    cprintf_internal(ent, PRINT_HIGH, "Check-Variable command deleted\n");
}
