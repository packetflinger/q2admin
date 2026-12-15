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

baninfo_t *banhead;
chatbaninfo_t *chatbanhead;
bool ChatBanning_Enable = true;
bool IPBanning_Enable = true;
bool NickBanning_Enable = true;
bool VersionBanning_Enable = true;
bool kickOnNameChange = false;
char defaultBanMsg[256];
char *currentBanMsg;
long banNumUpto = 0;
long chatBanNumUpto = 0;
char defaultChatBanMsg[256];

/**
 * Download an http(s) text file containing ban definitions and apply them.
 *
 * Reads the remove file in to a blob of bytes, parse the entire blob.
 */
bool readRemoteBanFile(char *bfname) {
    generic_file_t file;

    file.size = 0xffff;
    file.data = G_Malloc(file.size);
    file.index = 0;

    httpGetFile(&file, bfname);
    parseBanFileContents(file.data);

    G_Free(file.data);
    return true;
}

/**
 * Read a local text file containing ban definitions and apply them.
 *
 * Process each ban file line by line
 */
bool readBanFile(char *bfname) {
    FILE *banfile;
    unsigned int uptoLine = 0;

    banfile = fopen(bfname, "rt");
    if (!banfile) {
        return false;
    }

    // read line by line
    while (fgets(buffer, 256, banfile)) {
        char *data = buffer;

        SKIPBLANK(data);
        uptoLine++;

        if (!(data[0] == ';' || data[0] == '\n' || isBlank(data))) {
            if (startContains(data, "BAN:")) {
                data = parseBanLine(data);
            } else if (startContains(data, "CHATBAN:")) {
                data = parseChatbanLine(data);
            } else if (startContains(data, "INCLUDE:")) {
                data = parseBanIncludeLine(data);
            } else {
                Q_printf("invalid ban at line %d, ignoring\n", uptoLine);
                continue;
            }
        }
    }
    fclose(banfile);
    return true;
}

/**
 * Remove all player and chat bans, freeing any memory.
 *
 * Every entry goes, so every slot pointing at one has to let go first. A
 * player who matched a rule with a MAX clause holds that entry in
 * proxyinfo[].baninfo until their next connect, and neither the map change
 * reset nor ClientDisconnect() clears it - so without this, checkIfBanned()
 * decrements numberofconnects through a pointer into freed heap, and the
 * crash lands later in whatever the engine's allocator touches next. The
 * two paths that drop a single entry already do the same sweep.
 */
void freeBanLists(void) {
    if (proxyinfo && maxclients) {
        for (int clienti = 0; clienti < (int) maxclients->value; clienti++) {
            proxyinfo[clienti].baninfo = NULL;
        }
    }

    while (banhead) {
        baninfo_t *freeentry = banhead;
        banhead = banhead->next;

        if (freeentry->msg) {
            G_Free(freeentry->msg);
        }

        G_Free(freeentry);
    }

    while (chatbanhead) {
        chatbaninfo_t *freeentry = chatbanhead;
        chatbanhead = chatbanhead->next;

        if (freeentry->msg) {
            G_Free(freeentry->msg);
        }

        G_Free(freeentry);
    }

    banNumUpto = 0;
    chatBanNumUpto = 0;
}

/**
 * Load bans from the various ban files configured. These include:
 *
 * 1. q2-folder ban file
 * 2. mod-folder ban file
 * 3. a remote ban file on http server
 * 4. any ban files that are included in any of the above files
 *
 * Ban parsing is recursive, it will parse files included from other files
 */
void readBanLists(void) {
    char cfgRemoteFileEnabled[100];
    bool ret;

    freeBanLists();

    ret = readBanFile(configfile_ban->string);  // q2-folder first
    Q_snprintf(buffer, sizeof(buffer), "%s/%s", moddir, configfile_ban->string);
    if (readBanFile(buffer)) {  // mod-folder next
        ret = true;
    }

    if (!ret) {
        Q_printf("WARNING: %s could not be found\n", configfile_ban->string);
        logEvent(LT_INTERNALWARN, 0, NULL, va("%s could not be found", configfile_ban->string), IW_BANSETUPLOAD, 0.0, true);
    }

    q2a_strncpy(cfgRemoteFileEnabled, q2adminbanremotetxt_enable->string, sizeof(cfgRemoteFileEnabled)-1);

    if (cfgRemoteFileEnabled[0] == '1') {
        char cfgRemoteFile[100];

        if (!q2adminbanremotetxt || isBlank(q2adminbanremotetxt->string)) {
            q2a_strncpy(cfgRemoteFile, BANLISTREMOTEFILE, sizeof(cfgRemoteFile)-1);
        } else {
            q2a_strncpy(cfgRemoteFile, q2adminbanremotetxt->string, sizeof(cfgRemoteFile)-1);
        }

        ret = readRemoteBanFile(cfgRemoteFile);

        Q_snprintf(buffer, sizeof(buffer), "%s/%s", moddir, cfgRemoteFile);
        if (readBanFile(buffer)) {
            ret = true;
        }

        if (!ret) {
            Q_printf("WARNING: " BANLISTREMOTEFILE " could not be found\n");
            logEvent(LT_INTERNALWARN, 0, NULL, BANLISTREMOTEFILE " could not be found", IW_BANSETUPLOAD, 0.0, true);
        }
    }
}

/**
 * Called when a server admin uses the "sv !ban..." command
 */
void banRun(int startarg, edict_t *ent, int client) {
    char *cp;
    int clienti, num;
    unsigned int save;
    bool like = false;
    bool all = false;
    bool re = false;
    baninfo_t *newentry;
    char savecmd[384];
    char strbuffer[384];
    bool nocheck = false;
    char *ipstr;
    bool allver = false;

    if (gi.argc() <= startarg) {
        cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
        return;
    }

    cp = gi.argv(startarg);
    startarg++;

    // allocate memory for ban record
    newentry = G_Malloc(sizeof(baninfo_t));
    q2a_memset(newentry, 0, sizeof(baninfo_t));

    q2a_strncpy(savecmd, "BAN: ", sizeof(savecmd)-1);


    // get +/-
    if (*cp == '-') {
        newentry->exclude = true;

        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            G_Free(newentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "- ");
    } else if (*cp == '+') {
        newentry->exclude = false;

        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            G_Free(newentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "+ ");
    } else {
        newentry->exclude = true;
        q2a_strcat(savecmd, "- ");
    }

    if (startContains(cp, "ALL")) {
        newentry->type = NICKALL;
        newentry->maxnumberofconnects = 0;
        newentry->numberofconnects = 0;
        newentry->msg = NULL;
        newentry->floodinfo.chatFloodProtect = false;
        q2a_memset(&newentry->addr, 0, sizeof(netadr_t));
        all = true;


        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }
    } else {
        all = false;

        // Name:
        if (startContains(cp, "NAME")) {
            if (gi.argc() <= startarg) {
                cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                G_Free(newentry);
                return;
            }

            cp = gi.argv(startarg);
            startarg++;

            q2a_strcat(savecmd, "NAME ");

            // Like?
            if (startContains(cp, "LIKE")) {
                like = true;

                if (gi.argc() <= startarg) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }

                cp = gi.argv(startarg);
                startarg++;

                q2a_strcat(savecmd, "LIKE ");

            }//re?
            else if (startContains(cp, "RE")) {
                like = false;
                re = true;

                if (gi.argc() <= startarg) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }

                cp = gi.argv(startarg);
                startarg++;

                q2a_strcat(savecmd, "RE ");
            } else {
                like = false;
                re = false;
            }

            // BLANK or ALL or name
            if (startContains(cp, "BLANK")) {
                newentry->type = NICKBLANK;
                q2a_strcat(savecmd, "BLANK ");
            } else if (startContains(cp, "ALL")) {
                newentry->type = NICKALL;
                q2a_strcat(savecmd, "ALL ");
            } else if (startContains(cp, "%P")) {
                if (gi.argc() <= startarg) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }

                cp = gi.argv(startarg);
                startarg++;

                if (!isdigit(*cp)) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }

                if (like) {
                    newentry->type = NICKLIKE;
                } else if (re) {
                    // This is NICKLIKE instead of NICKRE on purpose. Since
                    // you're limited to the player's name when using %P
                    // making the rule a regex is a waste of resources. A LIKE
                    // rule will be an identical match without the overhead.
                    newentry->type = NICKLIKE;
                } else {
                    newentry->type = NICKEQ;
                }

                clienti = q2a_atoi(cp);

                if (clienti < 0 || clienti > maxclients->value || !proxyinfo[clienti].inuse) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }

                q2a_strncpy(newentry->nick, NAME(clienti), sizeof(newentry->nick)-1);
                q2a_strcat(savecmd, "\"");
                q2a_strcat(savecmd, NAME(clienti));
                q2a_strcat(savecmd, "\" ");

                if (newentry->type == NICKRE) { // compile RE
                    q2a_strncpy(strbuffer, newentry->nick, sizeof(strbuffer)-1);
                    upperCase(strbuffer);

                    newentry->r = re_compile(strbuffer);
                    if (!newentry->r) {
                        cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                        cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                        G_Free(newentry);
                        return;
                    }
                }
            } else {
                if (like) {
                    newentry->type = NICKLIKE;
                } else if (re) {
                    newentry->type = NICKRE;
                } else {
                    newentry->type = NICKEQ;
                }

                q2a_strcat(savecmd, "\"");
                q2a_strcat(savecmd, cp);
                q2a_strcat(savecmd, "\" ");

                // copy name
                processString(newentry->nick, cp, sizeof(newentry->nick) - 1, 0);
            }

            if (newentry->type == NICKRE) { // compile RE
                q2a_strncpy(strbuffer, newentry->nick, sizeof(strbuffer)-1);
                upperCase(strbuffer);

                newentry->r = re_compile(strbuffer);
                if (!newentry->r) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }
            }

            if (gi.argc() <= startarg) {
                cp = "";
            } else {
                cp = gi.argv(startarg);
                startarg++;
            }
        } else {
            newentry->type = NICKALL;
        }

        // get ip address
        q2a_memset(&newentry->addr, 0, sizeof(netadr_t));
        if (startContains(cp, "IP")) {
            if (gi.argc() <= startarg) {
                cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                G_Free(newentry);
                return;
            }

            cp = gi.argv(startarg);
            startarg++;

            q2a_strcat(savecmd, "IP ");
            if (startContains(cp, "VPN")) {
                newentry->vpn = true;
                q2a_strcat(savecmd, "VPN ");
            } else {
                if (startContains(cp, "%P")) {
                    if (gi.argc() <= startarg) {
                        cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                        cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                        G_Free(newentry);
                        return;
                    }

                    cp = gi.argv(startarg);
                    startarg++;

                    if (!isdigit(*cp)) {
                        cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                        cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                        G_Free(newentry);
                        return;
                    }

                    // check the slot before reading it, not after
                    clienti = q2a_atoi(cp);
                    if (clienti < 0 || clienti >= maxclients->value || !proxyinfo[clienti].inuse) {
                        cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                        cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                        G_Free(newentry);
                        return;
                    }
                    newentry->addr = proxyinfo[clienti].address;

                    while (isdigit(*cp)) {
                        cp++;
                    }

                    // catch use of a mask (eg: %p #/##)
                    if (startContains(cp, "/")) {
                        cp++;
                        int masklen = q2a_atoi(cp);
                        if (masklen >= 0 && masklen <= 128) {
                            newentry->addr.mask_bits = masklen;
                        }
                        while (isdigit(*cp)) {
                            cp++;
                        }
                        SKIPBLANK(cp);
                    }

                    ipstr = IPSTRMASK(&newentry->addr);
                    Q_snprintf(
                        savecmd + q2a_strlen(savecmd),
                        sizeof(savecmd) - q2a_strlen(savecmd),
                        "%s ",
                        ipstr
                    );

                    while (isdigit(*cp)) {
                        cp++;
                    }

                    if (*cp != 0) {
                        cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                        cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                        G_Free(newentry);
                        return;
                    }
                } else {
                    q2a_strcat(savecmd, cp);
                    q2a_strcat(savecmd, " ");

                    if (!ipTokenParse(&newentry->addr, cp, q2a_strlen(cp))) {
                        cprintf_internal(ent, PRINT_HIGH, "Not an IP address: %s\n", cp);
                        G_Free(newentry);
                        return;
                    }
                }
            }

            if (gi.argc() <= startarg) {
                cp = "";
            } else {
                cp = gi.argv(startarg);
                startarg++;
            }
        }

        if (startContains(cp, "ASN")) {
            if (gi.argc() <= startarg) {
                cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                G_Free(newentry);
                return;
            }
            cp = gi.argv(startarg);
            startarg++;

            if (!asnParse(newentry->asn, sizeof(newentry->asn), cp, q2a_strlen(cp))) {
                cprintf_internal(ent, PRINT_HIGH, "Not an ASN: %s (expected AS followed by a number, e.g. AS7843)\n", cp);
                G_Free(newentry);
                return;
            }
            // saved unquoted, the way parseBanLine() reads it back
            q2a_strcat(savecmd, "ASN ");
            q2a_strcat(savecmd, newentry->asn);
            q2a_strcat(savecmd, " ");
            if (gi.argc() <= startarg) {
                cp = "";
            } else {
                cp = gi.argv(startarg);
                startarg++;
            }
        }

        if (startContains(cp, "VERSION")) {
            if (gi.argc() <= startarg) {
                cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                G_Free(newentry);
                return;
            }

            cp = gi.argv(startarg);
            startarg++;

            q2a_strcat(savecmd, "VERSION ");
            if (startContains(cp, "LIKE")) {
                newentry->vtype = VERSION_LIKE;

                if (gi.argc() <= startarg) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }

                cp = gi.argv(startarg);
                startarg++;
                q2a_strcat(savecmd, "LIKE ");
            } else if (startContains(cp, "RE")) {
                newentry->vtype = VERSION_REGEX;
                if (gi.argc() <= startarg) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }
                cp = gi.argv(startarg);
                startarg++;
                q2a_strcat(savecmd, "RE ");
            } else {
                newentry->vtype = VERSION_EQUALS;
            }

            q2a_strcat(savecmd, "\"");
            q2a_strcat(savecmd, cp);
            q2a_strcat(savecmd, "\" ");

            q2a_memset(newentry->version, 0, sizeof(newentry->version));
            processString(newentry->version, cp, sizeof(newentry->version)-1, '\"');
            if (gi.argc() <= startarg) {
                cp = "";
            } else {
                cp = gi.argv(startarg);
                startarg++;
            }
            allver = false;
            if (newentry->vtype == VERSION_REGEX) {
                q2a_strncpy(strbuffer, newentry->version, sizeof(strbuffer)-1);
                upperCase(strbuffer);
                newentry->vr = re_compile(strbuffer);
                if (!newentry->vr) {
                    cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
                    cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
                    G_Free(newentry);
                    return;
                }
            }
        } else {
            allver = true;
        }
    }

    // get PASSWORD
    if (!newentry->exclude && startContains(cp, "PASSWORD")) {
        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            G_Free(newentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "PASSWORD ");
        q2a_strcat(savecmd, "\"");
        q2a_strcat(savecmd, cp);
        q2a_strcat(savecmd, "\" ");

        // copy password
        processString(newentry->password, cp, sizeof (newentry->password) - 1, 0);

        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }
    } else {
        newentry->password[0] = 0;
    }


    // get MAX
    if (!newentry->exclude && startContains(cp, "MAX")) {
        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            G_Free(newentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "MAX ");
        q2a_strcat(savecmd, cp);
        q2a_strcat(savecmd, " ");

        newentry->maxnumberofconnects = q2a_atoi(cp);

        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }
    } else {
        newentry->maxnumberofconnects = 0;
    }

    newentry->numberofconnects = 0;

    // get SCORE
    if (!newentry->exclude && startContains(cp, "SCORE")) {
        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            G_Free(newentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "SCORE ");
        q2a_strcat(savecmd, cp);
        q2a_strcat(savecmd, " ");

        newentry->signalscore = q2a_atoi(cp);

        if (gi.argc() <= startarg){
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }
    } else {
        newentry->signalscore = 0;
    }

    // get FLOOD
    if (!newentry->exclude && startContains(cp, "FLOOD")) {
        if (gi.argc() <= startarg + 2) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            G_Free(newentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        newentry->floodinfo.chatFloodProtectNum = q2a_atoi(cp);

        cp = gi.argv(startarg);
        startarg++;

        newentry->floodinfo.chatFloodProtectSec = q2a_atoi(cp);

        cp = gi.argv(startarg);
        startarg++;

        newentry->floodinfo.chatFloodProtectSilence = q2a_atoi(cp);

        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }

        if (newentry->floodinfo.chatFloodProtectNum && newentry->floodinfo.chatFloodProtectSec) {
            Q_snprintf(
                    savecmd + q2a_strlen(savecmd),
                    sizeof(savecmd) - q2a_strlen(savecmd),
                    "FLOOD %d %d %d ",
                    newentry->floodinfo.chatFloodProtectNum,
                    newentry->floodinfo.chatFloodProtectSec,
                    newentry->floodinfo.chatFloodProtectSilence
            );
            newentry->floodinfo.chatFloodProtect = true;
        } else {
            newentry->floodinfo.chatFloodProtect = false;
        }
    } else {
        newentry->floodinfo.chatFloodProtect = false;
    }


    // get MSG
    if (startContains(cp, "MSG")) {
        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            G_Free(newentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "MSG ");
        q2a_strcat(savecmd, "\"");
        q2a_strcat(savecmd, cp);
        q2a_strcat(savecmd, "\" ");

        // copy MSG
        processString(buffer2, cp, sizeof (buffer2) - 1, '\"');

        num = q2a_strlen(buffer2);

        if (num) {
            newentry->msg = G_Malloc(num + 1);
            q2a_strncpy(newentry->msg, buffer2, num + 1);
        } else {
            newentry->msg = NULL;
        }

        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }
    } else {
        newentry->msg = NULL;
    }

    // get Timeout
    if (startContains(cp, "TIME")) {
        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            if (newentry->msg) {
                G_Free(newentry->msg);
            }
            G_Free(newentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        newentry->timeout = q2a_atof(cp);
        if (newentry->timeout < 1.0) {
            newentry->timeout = 1.0;
        }

        newentry->timeout *= 60.0;
        newentry->timeout += ltime;

        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }
    } else {
        newentry->timeout = 0.0;
    }

    // get Save?
    if (startContains(cp, "SAVE")) {
        if (newentry->timeout >= 1.0) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
            if (newentry->msg) {
                G_Free(newentry->msg);
            }
            G_Free(newentry);
            return;
        }

        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }

        newentry->loadType = LT_PERM;

        if (startContains(cp, "MOD")) {
            if (gi.argc() <= startarg) {
                cp = "";
            } else {
                cp = gi.argv(startarg);
                startarg++;
            }

            save = 2;
        } else {
            save = 1;
        }
    } else {
        newentry->loadType = LT_TEMP;
        save = 0;
    }


    // get nocheck
    if (startContains(cp, "NOCHECK")) {
        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }

        nocheck = true;
    }

    if (*cp != 0) {
        // something is wrong...
        if (newentry->msg) {
            G_Free(newentry->msg);
        }
        G_Free(newentry);
        cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
        cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
        return;
    }

    // do you have a valid ban record?
    if (!all && newentry->type == NICKALL && newentry->addr.mask_bits == 0 && newentry->maxnumberofconnects == 0 && (!allver && !newentry->version[0])) {
        // no, abort
        if (newentry->msg) {
            G_Free(newentry->msg);
        }
        G_Free(newentry);
        cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
        cprintf_internal(ent, PRINT_HIGH, BANCMD_LAYOUT);
        return;
    } else {
        // we have the ban record...
        // insert at the head of the correct list.
        newentry->bannum = banNumUpto;
        banNumUpto++;

        newentry->next = banhead;
        banhead = newentry;

        cprintf_internal(ent, PRINT_HIGH, "Ban Added!!\n");

        if (save) {
            FILE *banlistfptr;

            if (save == 1) {
                q2a_strncpy(buffer, configfile_ban->string, sizeof(buffer)-1);
            } else {
                Q_snprintf(buffer, sizeof(buffer), "%s/%s", moddir, configfile_ban->string);
            }

            banlistfptr = fopen(buffer, "at");
            if (!banlistfptr) {
                cprintf_internal(ent, PRINT_HIGH, "Error opening banfile!\n");
            } else {
                fprintf(banlistfptr, "%s\n", savecmd);
                fclose(banlistfptr);

                cprintf_internal(ent, PRINT_HIGH, "Ban stored.\n");
            }
        }

        if (!nocheck) {
            for (clienti = 0; clienti < maxclients->value; clienti++) {
                if (proxyinfo[clienti].inuse) {
                    edict_t *enti = getEnt((clienti + 1));
                    if (checkIfBanned(enti, clienti)) {
                        logEvent(LT_BAN, clienti, enti, currentBanMsg, 0, 0.0, true);
                        // cprintf_internal(NULL, PRINT_HIGH, "%s: %s (IP = %s)\n", NAME(clienti), currentBanMsg, IP(clienti));
                        cprintf_internal(enti, PRINT_HIGH, "%s: %s\n", NAME(clienti), currentBanMsg);
                        logEvent(LT_INTERNALWARN, clienti, enti, "matched a ban added while they were connected", 0, 0.0, true);
                        addCmdQueue(clienti, QCMD_DISCONNECT, 1, 0, currentBanMsg);
                    }
                }
            }
        }
    }
}

/**
 * Reread the bans written to disk and replace the banlist in memory.
 */
void reloadbanfileRun(int startarg, edict_t *ent, int client) {
    readBanLists();
    cprintf_internal(ent, PRINT_HIGH, "Bans reloaded.\n");
}

/**
 * Describes what a ban rule matches on, for the log line that records an
 * allow or a deny.
 *
 * Knowing that someone was denylisted is not much use on its own - the
 * question an admin has afterwards is on what grounds, because the same
 * player can be caught by their name, their address, their client version
 * or an ASN, and the fix differs in each case.
 *
 * A rule's criteria are ANDed, not ORed: every field the rule sets has to
 * match for the rule to fire. So this lists all of them rather than
 * singling one out, which is what makes a rule that is broader than its
 * author intended easy to spot.
 *
 * Only the criteria, so the caller supplies whatever framing its own
 * message needs - it already knows whether the rule allowed or denied, and
 * it has the entry for entry->bannum.
 *
 * entry: the rule to describe. May be NULL.
 *
 * Returns a list such as
 *
 *     name contains "idiot", ip in 192.0.2.0/24
 *
 * or "no criteria" for a rule that tests nothing, in a static buffer, so
 * copy it if it has to outlive the next call. Never NULL.
 */
char *banMatchReason(const baninfo_t *entry) {
    static char reason[512];

    reason[0] = 0;
    if (!entry) {
        Q_strlcpy(reason, "no criteria", sizeof(reason));
        return reason;
    }

// Append one criterion, with a comma once there is something to separate.
#define REASON_ADD(...)                                                     \
    do {                                                                    \
        if (reason[0]) {                                                    \
            Q_strlcat(reason, ", ", sizeof(reason));                        \
        }                                                                   \
        Q_strlcat(reason, va(__VA_ARGS__), sizeof(reason));                 \
    } while (0)

    switch (entry->type) {
    case NICKALL:
        REASON_ADD("%s", "any name");
        break;
    case NICKEQ:
        REASON_ADD("name is \"%s\"", entry->nick);
        break;
    case NICKLIKE:
        REASON_ADD("name contains \"%s\"", entry->nick);
        break;
    case NICKRE:
        REASON_ADD("name matches /%s/", entry->nick);
        break;
    case NICKBLANK:
        REASON_ADD("%s", "blank name");
        break;
    }

    // Mirrors checkBanList(): a zero mask means the rule sets no address.
    // The cast is only to drop const - net_addressToString() does not
    // modify the address but is not declared that way.
    if (entry->addr.mask_bits > 0) {
        REASON_ADD("ip in %s", net_addressToString((netadr_t *)&entry->addr,
                                                   false, false, true));
    }
    if (entry->vpn) {
        REASON_ADD("%s", "on a VPN");
    }
    if (entry->asn[0]) {
        REASON_ADD("ASN %s", entry->asn);
    }

    if (entry->version[0]) {
        switch (entry->vtype) {
        case VERSION_EQUALS:
            REASON_ADD("version is \"%s\"", entry->version);
            break;
        case VERSION_LIKE:
            REASON_ADD("version contains \"%s\"", entry->version);
            break;
        case VERSION_REGEX:
            REASON_ADD("version matches /%s/", entry->version);
            break;
        default:
            break;
        }
    }

    if (entry->password[0]) {
        REASON_ADD("password \"%s\"", entry->password);
    }
    if (entry->maxnumberofconnects) {
        REASON_ADD("at most %ld connections", entry->maxnumberofconnects);
    }

#undef REASON_ADD

    // A rule with nothing set should have been rejected at load.
    if (!reason[0]) {
        Q_strlcpy(reason, "no criteria", sizeof(reason));
    }
    return reason;
}

/**
 * Parses the address from a ban rule's IP clause: an IPv4 or IPv6 address
 * with an optional /mask.
 *
 * out:   the parsed address and mask. Zeroed (NA_UNSPECIFIED) on failure.
 * token: the address as written in the rule; doesn't need to be terminated.
 * len:   length of token.
 *
 * Returns true if token was a valid address. A token too long to be one is
 * rejected rather than cut short, since a shortened address could still
 * parse as a different, valid one.
 *
 * Called from banRun() (the console !ban command) and parseBanLine().
 */
bool ipTokenParse(netadr_t *out, const char *token, size_t len) {
    char ipstr[INET6_ADDRSTRLEN + 4];   // room for "/128"

    q2a_memset(out, 0, sizeof(*out));
    if (len == 0 || len >= sizeof(ipstr)) {
        return false;
    }
    q2a_memcpy(ipstr, token, len);
    ipstr[len] = '\0';
    *out = net_parseIPAddressMask(ipstr);
    return out->type != NA_UNSPECIFIED;
}

/**
 * Validates and copies the ASN from a ban rule: "AS" (any case) followed
 * by 1 to 10 digits, the most a 32-bit AS number needs. Surrounding double
 * quotes are allowed and dropped, because the console !ban command used to
 * save the ASN quoted and those lines are still in ban files.
 *
 * out:   where to copy the ASN, without quotes. Left empty on failure.
 * size:  size of out, which must fit 13 characters ("AS" + 10 digits + NUL).
 * token: the ASN as written in the rule; doesn't need to be terminated.
 * len:   length of token.
 *
 * Returns true if token was a valid ASN and was copied.
 *
 * Called from banRun() (the console !ban command) and parseBanLine().
 */
bool asnParse(char *out, size_t size, const char *token, size_t len) {
    size_t digits;

    if (size) {
        out[0] = '\0';
    }
    if (len >= 2 && token[0] == '"' && token[len - 1] == '"') {
        token++;
        len -= 2;
    }
    if (len < 3 || toupper((unsigned char)token[0]) != 'A' || toupper((unsigned char)token[1]) != 'S') {
        return false;
    }
    digits = len - 2;
    if (digits > 10) {
        return false;
    }
    for (size_t i = 2; i < len; i++) {
        if (!isdigit((unsigned char)token[i])) {
            return false;
        }
    }
    if (len >= size) {
        return false;
    }
    q2a_memcpy(out, token, len);
    out[len] = '\0';
    return true;
}

/**
 * Whether a ban rule's ASN matches a player's. The VPN check stores the
 * player's ASN as just the number ("7843"), while ban rules are written
 * with an "AS" prefix ("as7843"), so the prefix is skipped on both sides
 * before comparing.
 *
 * rule:   the ASN from the ban rule.
 * player: the player's ASN from the VPN check, empty if not known.
 *
 * Returns true if both name the same ASN. An unknown player ASN never
 * matches.
 *
 * Called from checkBanList() below.
 */
bool asnMatches(const char *rule, const char *player) {
    if (!player[0]) {
        return false;
    }
    if (startContains((char *)rule, "AS")) {
        rule += 2;
    }
    if (startContains((char *)player, "AS")) {
        player += 2;
    }
    return Q_stricmp((char *)rule, (char *)player) == 0;
}

/**
 * Check if a particular player is allowlisted or denylisted.
 *
 * Returns `true` to deny or `false` to allow, only looking at either all the
 * deny rules or all the allow rules. The idea is to call this function TWICE
 * for each client, first with the allowlist entries and then again with the
 * denylist entries. This allows for specific exceptions to larger denies.
 *
 * Bans are loaded from disk top down, however the most recently read ban (at
 * the bottom of the file) is the head of the linked-list of bans. This means
 * when checking a player against the banlist, effectively the rules will be
 * checked from bottom-up.
 *
 * Called from checkIfBanned()
 */
bantype_t checkBanList(edict_t *ent, int client, bool denylisted) {
    baninfo_t *checkentry = banhead;
    baninfo_t *prevcheckentry = NULL;
    char strbuffer[256];

    while (checkentry) {
        if (checkentry->exclude != denylisted) {
            prevcheckentry = checkentry;
            checkentry = checkentry->next;
            continue;
        }
        if (checkentry->type != NOTUSED) {
            if (checkentry->timeout && checkentry->timeout < ltime) {
                unsigned int clienti;

                // found dead ban, delete...
                for (clienti = 0; clienti < maxclients->value; clienti++) {
                    if (proxyinfo[clienti].baninfo == checkentry) {
                        proxyinfo[clienti].baninfo = NULL;
                    }
                }

                if (prevcheckentry) {
                    prevcheckentry->next = checkentry->next;
                } else {
                    banhead = checkentry->next;
                }

                if (checkentry->msg) {
                    G_Free(checkentry->msg);
                }

                G_Free(checkentry);

                if (prevcheckentry) {
                    checkentry = prevcheckentry->next;
                } else {
                    checkentry = banhead;
                }
                continue;
            }

            // check name...
            if (checkentry->type != NICKALL) {
                if (!NickBanning_Enable) {
                    prevcheckentry = checkentry;
                    checkentry = checkentry->next;
                    continue;
                }

                switch (checkentry->type) {
                    case NICKEQ:
                        if (Q_stricmp(NAME(client), checkentry->nick)) {
                            prevcheckentry = checkentry;
                            checkentry = checkentry->next;
                            continue;
                        }
                        break;

                    case NICKLIKE:
                        if (!stringContains(NAME(client), checkentry->nick)) {
                            prevcheckentry = checkentry;
                            checkentry = checkentry->next;
                            continue;
                        }
                        break;

                    case NICKRE:
                        q2a_strncpy(strbuffer, NAME(client), sizeof(strbuffer)-1);
                        upperCase(strbuffer);

                        int len;
                        if (re_matchp(checkentry->r, strbuffer, &len) != 0) {
                            prevcheckentry = checkentry;
                            checkentry = checkentry->next;
                            continue;
                        }
                        break;

                    case NICKBLANK:
                        if (!isBlank(NAME(client))) {
                            prevcheckentry = checkentry;
                            checkentry = checkentry->next;
                            continue;
                        }
                        break;
                }
            }

            // check IP/VPN
            if (IPBanning_Enable) {
                if (checkentry->addr.mask_bits > 0) {
                    if (!net_contains(&checkentry->addr, &proxyinfo[client].address)) {
                        prevcheckentry = checkentry;
                        checkentry = checkentry->next;
                        continue;
                    }
                }
                if (checkentry->vpn && !isVPN(client)) {
                    prevcheckentry = checkentry;
                    checkentry = checkentry->next;
                    continue;
                }
                if (checkentry->asn[0] != 0) {
                    if (!asnMatches(checkentry->asn, proxyinfo[client].vpn.asn)) {
                        prevcheckentry = checkentry;
                        checkentry = checkentry->next;
                        continue;
                    }
                }
            }

            // check version
            if (VersionBanning_Enable && checkentry->version[0] != 0) {
                if (checkentry->vtype == VERSION_EQUALS) {
                    if (Q_stricmp(checkentry->version, proxyinfo[client].client_version) != 0) {
                        prevcheckentry = checkentry;
                        checkentry = checkentry->next;
                        continue;
                    }
                } else if (checkentry->vtype == VERSION_LIKE) {
                    if (!stringContains(proxyinfo[client].client_version, checkentry->version)) {
                        prevcheckentry = checkentry;
                        checkentry = checkentry->next;
                        continue;
                    }
                } else if (checkentry->vtype == VERSION_REGEX) {
                    q2a_strncpy(strbuffer, proxyinfo[client].client_version, sizeof(strbuffer)-1);
                    upperCase(strbuffer);
                    int len;
                    if (re_matchp(checkentry->vr, strbuffer, &len) != 0) {
                        prevcheckentry = checkentry;
                        checkentry = checkentry->next;
                        continue;
                    }
                }
            }

            if (checkentry->exclude) {  // ban situation
                if (checkentry->msg) {
                    currentBanMsg = checkentry->msg;
                }
                return BT_DENYLISTED;
            }

            if (checkentry->password[0]) {
                char *s = Info_ValueForKey(proxyinfo[client].userinfo.raw, "pw");
                Q_snprintf(
                        strbuffer,
                        sizeof(strbuffer),
                        "%s allowed using password (ban id:%d)",
                        NAME(client), checkentry->bannum
                );
                if (q2a_strcmp(checkentry->password, s)) {
                    logEvent(LT_ADMINLOG, client, ent, strbuffer, 0, 0.0, true);
                    if (checkentry->msg) {
                        currentBanMsg = checkentry->msg;
                    }
                    return BT_DENYLISTED;
                }
            }

            // check for signal score
            if (checkentry->signalscore != 0) {
                proxyinfo[client].ban_signal_score = checkentry->signalscore;
                raiseSignal(client, SIGNAL_BAN_ADJUSTMENT);
            }

            // check max connections..
            if (checkentry->maxnumberofconnects) {
                if (checkentry->numberofconnects >= checkentry->maxnumberofconnects) {
                    if (checkentry->msg) {
                        currentBanMsg = checkentry->msg;
                    }
                    return BT_DENYLISTED;
                }
                proxyinfo[client].baninfo = checkentry;
                checkentry->numberofconnects++;
            }

            if (checkentry->floodinfo.chatFloodProtect) {
                proxyinfo[client].floodinfo = checkentry->floodinfo;
            }
            return BT_ALLOWLISTED; // rule matched but is an allow
        }
        prevcheckentry = checkentry;
        checkentry = checkentry->next;
    }
    return BT_NOTFOUND; // no entries matched, allow player in
}

/**
 * Return 1 if client should be banned, 0 if not. This checks the ban list
 * twice, first for allow entries, then denies. This makes the list much
 * less sensitive to placement and order for exceptions.
 *
 * Called from ClientConnect() and checkForNameChange()
 */
int checkIfBanned(edict_t *ent, int client) {
    bantype_t res;
    if (proxyinfo[client].baninfo) {
        if (proxyinfo[client].baninfo->numberofconnects) {
            proxyinfo[client].baninfo->numberofconnects--;
        }
        proxyinfo[client].baninfo = NULL;
    }
    if (!IPBanning_Enable && !NickBanning_Enable && !VersionBanning_Enable) {
        return 0;
    }
    currentBanMsg = defaultBanMsg;
    res = checkBanList(ent, client, false);  // check allowlists first
    if (res == BT_ALLOWLISTED) {
        logEvent(LT_BAN, client, ent, va("%s[%s] allowlisted: %s", NAME(client), IP(client), banMatchReason(proxyinfo[client].baninfo)), 0, 0.0, true);
        return 0;
    }
    res = checkBanList(ent, client, true);   // check denylists second
    if (res == BT_DENYLISTED) {
        logEvent(LT_BAN, client, ent, va("%s[%s] denylisted: %s", NAME(client), IP(client), banMatchReason(proxyinfo[client].baninfo)), 0, 0.0, true);
        return 1;
    }
    return 0;
}

void listbansRun(int startarg, edict_t *ent, int client) {
    addCmdQueue(client, QCMD_DISPBANS, 0, 0, 0);
}

/**
 * Prints one entry from the banhead list (the bannum'th still-live one,
 * 0-based from the head - expired temporary bans are walked past rather
 * than shown), reconstructed back into the same "BAN: ..." textual
 * format parseBanLine() parses, so what's printed is both readable and
 * could be pasted straight into a ban file. If there's another entry
 * after it, re-queues itself (QCMD_DISPBANS) with bannum+1 to show the
 * next one on a later frame; otherwise prints "End of ban list." and
 * stops.
 *
 * This exists because a ban list can be long, and printing the whole
 * thing in one burst would flood the requesting client - like
 * displayNextLRCon() (a sibling doing the same thing for LRCON entries),
 * pacing it one entry per queued-command tick avoids that.
 *
 * ent:    who to print to.
 * client: their client index, used to requeue the next tick for them.
 * bannum: 0-based index (from banhead) of which live entry to show this
 *         call.
 *
 * Called from G_RunFrame()'s QCMD_DISPBANS handling (g_main.c), first
 * queued by listbansRun() ("!listbans", starting at bannum 0) and then
 * kept going by this function re-queuing itself until the list runs out.
 */
void displayNextBan(edict_t *ent, int client, long bannum) {
    long upto = bannum;
    baninfo_t *findentry = banhead;

    bannum++;

    if (bannum == 1) {
        cprintf_internal(ent, PRINT_HIGH, "Current ban list:\n");
    }

    while (findentry && upto) {
        findentry = findentry->next;

        if (findentry && findentry->type != NOTUSED) {
            if (!findentry->timeout || findentry->timeout > ltime) {
                upto--;
            }
        }
    }

    if (findentry) {
        if (findentry->loadType == LT_TEMP) {
            Q_snprintf(buffer, sizeof(buffer), " (%ld, Temporary) BAN:", findentry->bannum);
        } else {
            Q_snprintf(buffer, sizeof(buffer), " (%ld, Permanent) BAN:", findentry->bannum);
        }

        if (!findentry->exclude) {
            q2a_strcat(buffer, " +");
        } else {
            q2a_strcat(buffer, " -");
        }

        if (findentry->type == NICKALL && findentry->addr.mask_bits == 0 && !findentry->version[0]) {
            q2a_strcat(buffer, " ALL");
        } else {
            if (findentry->type != NICKALL) {
                q2a_strcat(buffer, " NAME");

                if (findentry->type == NICKBLANK) {
                    q2a_strcat(buffer, " BLANK");
                } else {
                    if (findentry->type == NICKLIKE) {
                        q2a_strcat(buffer, " LIKE");
                    } else if (findentry->type == NICKRE) {
                        q2a_strcat(buffer, " RE");
                    }

                    q2a_strcat(buffer, " \"");
                    q2a_strcat(buffer, findentry->nick);
                    q2a_strcat(buffer, "\"");
                }
            }

            if (findentry->addr.mask_bits != 0) {
                Q_snprintf(
                        buffer + q2a_strlen(buffer),
                        sizeof(buffer) - q2a_strlen(buffer),
                        " IP %s",
                        net_addressToString(&findentry->addr, false, false, true)
                );
            }

            if (findentry->vpn) {
                Q_snprintf(
                        buffer + q2a_strlen(buffer),
                        sizeof(buffer) - q2a_strlen(buffer),
                        " IP VPN"
                );
            }

            if (findentry->asn[0] != 0) {
                Q_snprintf(
                        buffer + q2a_strlen(buffer),
                        sizeof(buffer) - q2a_strlen(buffer),
                        " ASN %s", findentry->asn
                );
            }
        }

        if (findentry->version[0] != 0) {
            Q_snprintf(
                    buffer + q2a_strlen(buffer),
                    sizeof(buffer) - q2a_strlen(buffer),
                    " VERSION %s\"%s\"",
                    (findentry->vtype == VERSION_REGEX) ? "RE " : (findentry->vtype == VERSION_LIKE) ? "LIKE " : "", findentry->version
            );
        }

        if (!findentry->exclude && findentry->password[0]) {
            q2a_strcat(buffer, " PASSWORD \"");
            q2a_strcat(buffer, findentry->password);
            q2a_strcat(buffer, "\"");
        }

        if (!findentry->exclude && findentry->maxnumberofconnects) {
            Q_snprintf(
                    buffer + q2a_strlen(buffer),
                    sizeof(buffer) - q2a_strlen(buffer),
                    " MAX %d",
                    findentry->maxnumberofconnects
            );
        }

        if (!findentry->exclude && findentry->signalscore) {
            Q_snprintf(
                buffer + q2a_strlen(buffer),
                sizeof(buffer) - q2a_strlen(buffer),
                " SCORE %d",
                findentry->signalscore
            );
        }

        if (!findentry->exclude && findentry->floodinfo.chatFloodProtect) {
            Q_snprintf(
                    buffer + q2a_strlen(buffer),
                    sizeof(buffer) - q2a_strlen(buffer),
                    " FLOOD %d %d %d",
                    findentry->floodinfo.chatFloodProtectNum,
                    findentry->floodinfo.chatFloodProtectSec,
                    findentry->floodinfo.chatFloodProtectSilence
            );
        }

        if (findentry->msg) {
            q2a_strcat(buffer, " MSG \"");
            q2a_strcat(buffer, findentry->msg);
            q2a_strcat(buffer, "\"");
        }

        if (findentry->timeout) {
            Q_snprintf(
                    buffer + q2a_strlen(buffer),
                    sizeof(buffer) - q2a_strlen(buffer),
                    " TIME %g",
                    (findentry->timeout - ltime) / 60.0
            );
        }

        cprintf_internal(ent, PRINT_HIGH, "%s\n", buffer);
        addCmdQueue(client, QCMD_DISPBANS, 0, bannum, 0);
    } else {
        cprintf_internal(ent, PRINT_HIGH, "End of ban list.\n");
    }
}

void delbanRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        int banToDelete = q2a_atoi(gi.argv(startarg));
        baninfo_t *findentry = banhead, *prevban = NULL;

        while (findentry) {
            if (findentry->bannum == banToDelete) {
                break;
            }

            prevban = findentry;
            findentry = findentry->next;
        }

        if (findentry) {
            unsigned int clienti;

            for (clienti = 0; clienti < maxclients->value; clienti++) {
                if (proxyinfo[clienti].baninfo == findentry) {
                    proxyinfo[clienti].baninfo = NULL;
                }
            }
            if (prevban) {
                prevban->next = findentry->next;
            } else {
                banhead = findentry->next;
            }
            if (findentry->msg) {
                G_Free(findentry->msg);
            }
            G_Free(findentry);
            cprintf_internal(ent, PRINT_HIGH, "Ban deleted.\n");
        } else {
            cprintf_internal(ent, PRINT_HIGH, "Ban not found.\n");
        }
    } else {
        cprintf_internal(ent, PRINT_HIGH, "No ban number supplied to delete.\n");
    }
}

void chatbanRun(int startarg, edict_t *ent, int client) {
    char *cp;
    unsigned int num, save;
    chatbaninfo_t *cnewentry;
    char savecmd[256];
    char strbuffer[256];

    if (gi.argc() <= startarg) {
        cprintf_internal(ent, PRINT_HIGH, CHATBANCMD_LAYOUT);
        return;
    }

    cp = gi.argv(startarg);
    startarg++;

    // allocate memory for ban record
    cnewentry = G_Malloc(sizeof(chatbaninfo_t));
    cnewentry->r = 0;

    q2a_strncpy(savecmd, "CHATBAN: ", sizeof(savecmd)-1);

    if (startContains(cp, "LIKE")) {
        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, CHATBANCMD_LAYOUT);
            G_Free(cnewentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "LIKE ");

        cnewentry->type = CHATLIKE;

    }//re?
    else if (startContains(cp, "RE")) {
        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, CHATBANCMD_LAYOUT);
            G_Free(cnewentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "RE ");

        cnewentry->type = CHATRE;
    } else {
        cnewentry->type = CHATLIKE;
        q2a_strcat(savecmd, "LIKE ");
    }

    q2a_strcat(savecmd, "\"");
    q2a_strcat(savecmd, cp);
    q2a_strcat(savecmd, "\" ");

    // copy chat
    cp = processString(cnewentry->chat, cp, sizeof (cnewentry->chat) - 1, 0);

    if (cnewentry->type == CHATRE) { // compile RE
        Q_strlcpy(strbuffer, cnewentry->chat, sizeof(strbuffer));
        upperCase(strbuffer);
        cnewentry->r = re_compile(strbuffer);
        if (!cnewentry->r) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, CHATBANCMD_LAYOUT);
            G_Free(cnewentry);
            return;
        }
    }

    if (gi.argc() <= startarg) {
        cp = "";
    } else {
        cp = gi.argv(startarg);
        startarg++;
    }

    // get MSG
    if (startContains(cp, "MSG")) {
        if (gi.argc() <= startarg) {
            cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
            cprintf_internal(ent, PRINT_HIGH, CHATBANCMD_LAYOUT);
            G_Free(cnewentry);
            return;
        }

        cp = gi.argv(startarg);
        startarg++;

        q2a_strcat(savecmd, "MSG ");
        q2a_strcat(savecmd, "\"");
        q2a_strcat(savecmd, cp);
        q2a_strcat(savecmd, "\" ");

        // copy MSG
        processString(buffer2, cp, sizeof (buffer2) - 1, '\"');

        num = q2a_strlen(buffer2);

        if (num) {
            cnewentry->msg = G_Malloc(num + 1);
            q2a_strncpy(cnewentry->msg, buffer2, num + 1);
        } else {
            cnewentry->msg = NULL;
        }

        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }
    } else {
        cnewentry->msg = NULL;
    }

    // get Save?
    if (startContains(cp, "SAVE")) {
        if (gi.argc() <= startarg) {
            cp = "";
        } else {
            cp = gi.argv(startarg);
            startarg++;
        }

        cnewentry->loadType = LT_PERM;

        if (startContains(cp, "MOD")) {
            if (gi.argc() <= startarg) {
                cp = "";
            } else {
                cp = gi.argv(startarg);
                startarg++;
            }
            save = 2;
        } else {
            save = 1;
        }
    } else {
        cnewentry->loadType = LT_TEMP;
        save = 0;
    }

    if (*cp != 0) {
        // something is wrong...
        if (cnewentry->msg) {
            G_Free(cnewentry->msg);
        }
        G_Free(cnewentry);
        cprintf_internal(ent, PRINT_HIGH, "UpTo: %s\n", savecmd);
        cprintf_internal(ent, PRINT_HIGH, CHATBANCMD_LAYOUT);
        return;
    }

    // we have the chat ban record...
    // insert at the head of the correct list.
    cnewentry->bannum = chatBanNumUpto;
    chatBanNumUpto++;

    cnewentry->next = chatbanhead;
    chatbanhead = cnewentry;

    cprintf_internal(ent, PRINT_HIGH, "Chatban added.\n");

    if (save) {
        FILE *banlistfptr;

        if (save == 1) {
            q2a_strncpy(buffer, configfile_ban->string, sizeof(buffer)-1);
        } else {
            Q_snprintf(buffer, sizeof(buffer), "%s/%s", moddir, configfile_ban->string);
        }

        banlistfptr = fopen(buffer, "at");
        if (!banlistfptr) {
            cprintf_internal(ent, PRINT_HIGH, "Error opening banfile!\n");
        } else {
            fprintf(banlistfptr, "%s\n", savecmd);
            fclose(banlistfptr);

            cprintf_internal(ent, PRINT_HIGH, "Chatban stored.\n");
        }
    }
}

int checkIfChatBanned(char *txt) {
    chatbaninfo_t *checkentry = chatbanhead;
    char strbuffer[4096];

    // filter out characters that are disallowed.
    if (filternonprintabletext) {
        char *cp = txt;

        while (*cp) {
            if (!isprint(*cp)) {
                *cp = ' ';
            }
            cp++;
        }
    }

    if (!ChatBanning_Enable) {
        return 0;
    }

    currentBanMsg = defaultChatBanMsg;

    while (checkentry) {
        switch (checkentry->type) {
            case CHATLIKE:
                if (!stringContains(txt, checkentry->chat)) {
                    checkentry = checkentry->next;
                    continue;
                }
                break;

            case CHATRE:
                q2a_strncpy(strbuffer, txt, sizeof(strbuffer)-1);
                upperCase(strbuffer);
                int len;
                if (re_matchp(checkentry->r, strbuffer, &len) != 0) {
                    checkentry = checkentry->next;
                    continue;
                }
                break;
        }

        // ok, a ban situation..
        if (checkentry->msg) {
            currentBanMsg = checkentry->msg;
        }
        return 1;
    }
    return 0;
}

void listchatbansRun(int startarg, edict_t *ent, int client) {
    addCmdQueue(client, QCMD_DISPCHATBANS, 0, 0, 0);

    cprintf_internal(ent, PRINT_HIGH, "Start Chat Ban List:\n");
}

void displayNextChatBan(edict_t *ent, int client, long chatbannum) {
    long upto = chatbannum;
    chatbaninfo_t *findentry = chatbanhead;

    chatbannum++;

    while (findentry && upto) {
        findentry = findentry->next;
        upto--;
    }

    if (findentry) {
        if (findentry->loadType == LT_TEMP) {
            Q_snprintf(buffer, sizeof(buffer), " (%ld, Temporary) CHATBAN:", findentry->bannum);
        } else {
            Q_snprintf(buffer, sizeof(buffer), " (%ld, Permanent) CHATBAN:", findentry->bannum);
        }

        if (findentry->type == CHATLIKE) {
            q2a_strcat(buffer, " LIKE");
        } else if (findentry->type == CHATRE) {
            q2a_strcat(buffer, " RE");
        }

        q2a_strcat(buffer, " \"");
        q2a_strcat(buffer, findentry->chat);
        q2a_strcat(buffer, "\"");

        if (findentry->msg) {
            q2a_strcat(buffer, " MSG \"");
            q2a_strcat(buffer, findentry->msg);
            q2a_strcat(buffer, "\"");
        }

        cprintf_internal(ent, PRINT_HIGH, "%s\n", buffer);
        addCmdQueue(client, QCMD_DISPCHATBANS, 0, chatbannum, 0);
    } else {
        cprintf_internal(ent, PRINT_HIGH, "End Chat Ban List\n");
    }
}

void delchatbanRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        int banToDelete = q2a_atoi(gi.argv(startarg));
        chatbaninfo_t *findentry = chatbanhead, *prevban = NULL;

        while (findentry) {
            if (findentry->bannum == banToDelete) {
                break;
            }

            prevban = findentry;
            findentry = findentry->next;
        }

        if (findentry) {
            if (prevban) {
                prevban->next = findentry->next;
            } else {
                chatbanhead = findentry->next;
            }
            if (findentry->msg) {
                G_Free(findentry->msg);
            }
            G_Free(findentry);
            cprintf_internal(ent, PRINT_HIGH, "Chat Ban deleted.\n");
        } else {
            cprintf_internal(ent, PRINT_HIGH, "Chat Ban not found.\n");
        }
    } else {
        cprintf_internal(ent, PRINT_HIGH, "No chat ban number supplied to delete.\n");
    }
}

/**
 *
 */
bool parseBanFileContents(char *data) {
    unsigned int uptoLine = 0;
    size_t len;
    char *start = data;

    if (!data) {
        return false;
    }

    len = strlen(data);
    while ((data - start) < len) {
        SKIPBLANK(data);
        uptoLine++;

        if (!(data[0] == ';' || data[0] == '\n' || isBlank(data))) {
            if (startContains(data, "BAN:")) {
                data = parseBanLine(data);
            } else if (startContains(data, "CHATBAN:")) {
                data = parseChatbanLine(data);
            } else if (startContains(data, "INCLUDE:")) {
                data = parseBanIncludeLine(data);
            } else {
                Q_printf("invalid ban at line %d, ignoring\n", uptoLine);
                // just jump to the next line and try again
                while (*data != '\n' || !*data) {
                    data++;
                }
                continue;
            }
        }
        data++;
    }
    return true;
}

/**
 * Parses one ban definition starting at "BAN:" (see BANCMD_LAYOUT in
 * g_ban.h for the full grammar - exclude/include flag, ALL or
 * NAME [LIKE/RE]/BLANK matching, IP/VPN/CIDR, ASN, VERSION, PASSWORD,
 * MAX connects, FLOOD limits, MSG, TIME, SAVE/NOCHECK), builds a new
 * baninfo_t from those fields, and - if it's not a no-op/broken entry
 * (an unconstrained ban with nothing actually limiting it, or a regex
 * ban whose pattern failed to compile) - assigns it a sequential
 * bannum and prepends it to the global banhead list.
 *
 * This is the one parser behind every path that loads BAN: entries -
 * both the local ban list (readBanFile(), one fgets() line at a time)
 * and an entire HTTP-fetched remote ban list (parseBanFileContents(),
 * over one in-memory blob) - so the textual ban-file grammar only has
 * to be implemented once.
 *
 * cp: pointer into the buffer positioned at "BAN:", the start of this
 *     entry's fields.
 *
 * Returns a pointer to just past what this entry consumed, so the
 * caller can resume scanning the same buffer for the next entry. This
 * only actually matters for parseBanFileContents(), which parses a
 * whole blob in one pass; readBanFile() re-reads a fresh line via
 * fgets() every iteration regardless, so it doesn't use the returned
 * pointer for anything.
 *
 * Called from readBanFile() and parseBanFileContents() (both in this
 * file) whenever a line starts with "BAN:".
 */
char *parseBanLine(char *cp) {
    baninfo_t *newentry;
    bool all;
    bool like, re;
    char strbuffer[256];
    char *tempcp;
    bool allver = false;
    bool invalid = false;     // a clause failed to parse, drop the rule
    int num;

    q2a_memset(strbuffer, 0, sizeof(strbuffer));
    newentry = G_Malloc(sizeof(baninfo_t));
    newentry->loadType = LT_PERM;
    newentry->timeout = 0.0;
    newentry->r = 0;
    cp += 4;
    SKIPBLANK(cp);

    // get +/-
    if (*cp == '-') {
        cp++;
        SKIPBLANK(cp);
        newentry->exclude = true;
    } else if (*cp == '+') {
        cp++;
        SKIPBLANK(cp);
        newentry->exclude = false;
    } else {
        newentry->exclude = true;
    }

    if (startContains(cp, "ALL")) {
        newentry->type = NICKALL;
        newentry->maxnumberofconnects = 0;
        newentry->numberofconnects = 0;
        newentry->msg = NULL;
        q2a_memset(&newentry->addr, 0, sizeof(netadr_t));
        all = true;

        cp += 3;
        SKIPBLANK(cp);
    } else {
        all = false;

        // Name:
        if (startContains(cp, "NAME")) {
            cp += 4;
            SKIPBLANK(cp);

            // Like?
            if (startContains(cp, "LIKE")) {
                cp += 4;
                like = true;
                re = false;
                SKIPBLANK(cp);

            }//re?
            else if (startContains(cp, "RE")) {
                cp += 2;
                like = false;
                re = true;
                SKIPBLANK(cp);
            } else {
                like = false;
                re = false;
            }

            // BLANK or ALL or name
            if (startContains(cp, "BLANK")) {
                cp += 5;
                newentry->type = NICKBLANK;
            } else if (startContains(cp, "ALL")) {
                cp += 3;
                newentry->type = NICKALL;
            } else if (*cp == '\"') {
                if (like) {
                    newentry->type = NICKLIKE;
                } else if (re) {
                    newentry->type = NICKRE;
                } else {
                    newentry->type = NICKEQ;
                }

                cp++;
                cp = processString(newentry->nick, cp, sizeof (newentry->nick) - 1, '\"');

                // make sure you are at the end quote
                while (*cp && *cp != '\"') {
                    cp++;
                }
                cp++;
            } else {
                newentry->type = NOTUSED;
            }

            if (newentry->type == NICKRE) { // compile RE
                q2a_strncpy(strbuffer, newentry->nick, sizeof(strbuffer)-1);
                upperCase(strbuffer);
                newentry->r = re_compile(strbuffer);
                if (!newentry->r) {
                    newentry->type = NICKEQ;
                }
            }
            SKIPBLANK(cp);
        } else {
            newentry->type = NICKALL;
        }

        // get ip address
        q2a_memset(&newentry->addr, 0, sizeof(netadr_t));

        if (startContains(cp, "IP")) {
            cp += 2;
            SKIPBLANK(cp);

            if (startContains(cp, "VPN")) {
                newentry->vpn = true;
                cp += 3;
            } else {
                tempcp = cp;
                // find the end of the IP string
                while (*tempcp && !isspace((unsigned char)*tempcp)) {
                    tempcp++;
                }
                // A rule with a bad address is dropped rather than loaded
                // without it, which would widen it to every address.
                if (!ipTokenParse(&newentry->addr, cp, tempcp - cp)) {
                    cprintf_internal(NULL, PRINT_HIGH, "Ban parsing error near IP: not an IP address\n");
                    invalid = true;
                }
                cp = tempcp;
            }
            SKIPBLANK(cp);
        }

        if (startContains(cp, "ASN")) {
            cp += 3;
            SKIPBLANK(cp);
            tempcp = cp;
            // find the end of the ASN string
            while (*tempcp && !isspace((unsigned char)*tempcp)) {
                tempcp++;
            }
            // A rule with a bad ASN is dropped rather than loaded without
            // it, which would widen it to every network.
            if (!asnParse(newentry->asn, sizeof(newentry->asn), cp, tempcp - cp)) {
                cprintf_internal(NULL, PRINT_HIGH, "Ban parsing error near ASN: not an ASN\n");
                invalid = true;
            }
            cp = tempcp;
            SKIPBLANK(cp);
        }
        if (startContains(cp, "VERSION")) {
            cp += 7;
            SKIPBLANK(cp);
            if (startContains(cp, "LIKE")) {
                newentry->vtype = VERSION_LIKE;
                cp += 4;
                SKIPBLANK(cp);
            } else if (startContains(cp, "RE")) {
                newentry->vtype = VERSION_REGEX;
                cp += 2;
                SKIPBLANK(cp);
            } else {
                newentry->vtype = VERSION_EQUALS;
            }

            q2a_memset(newentry->version, 0, sizeof(newentry->version));
            cp++; // eat the opening quote
            processString(newentry->version, cp, sizeof(newentry->version)-1, '\"');
            cp += strlen(newentry->version) + 1;
            allver = false;
            if (newentry->vtype == VERSION_REGEX) {
                q2a_strncpy(strbuffer, newentry->version, sizeof(strbuffer)-1);
                upperCase(strbuffer);
                newentry->vr = re_compile(strbuffer);
                if (!newentry->vr) {
                    // dropped at the end like any other invalid rule; freeing
                    // it here left the rest of the parse writing to freed memory
                    cprintf_internal(NULL, PRINT_HIGH, "Ban parsing error near VERSION: bad regular expression\n");
                    invalid = true;
                }
            }
            SKIPBLANK(cp);
        } else {
            allver = true;
        }
    }

    // get PASSWORD
    if (!newentry->exclude && startContains(cp, "PASSWORD")) {
        cp += 8;
        SKIPBLANK(cp);
        if (*cp == '\"') {
            cp++;
            cp = processString(newentry->password, cp, sizeof (newentry->password) - 1, '\"');

            // make sure you are at the end quote
            while (*cp && *cp != '\"') {
                cp++;
            }
            cp++;
        } else {
            newentry->type = NOTUSED;
        }
        SKIPBLANK(cp);
    } else {
        newentry->password[0] = 0;
    }

    // get MAX
    if (!newentry->exclude && startContains(cp, "MAX")) {
        cp += 3;
        SKIPBLANK(cp);
        newentry->maxnumberofconnects = q2a_atoi(cp);
        while (isdigit(*cp)) {
            cp++;
        }
        SKIPBLANK(cp);
    } else {
        newentry->maxnumberofconnects = 0;
    }

    // get SCORE
    if (!newentry->exclude && startContains(cp, "SCORE")) {
        cp += 5;
        SKIPBLANK(cp);
        newentry->signalscore = q2a_atoi(cp);
        while (isdigit(*cp)) {
            cp++;
        }
        SKIPBLANK(cp);
    } else {
        newentry->signalscore = 0;
    }

    // get FLOOD
    if (!newentry->exclude && startContains(cp, "FLOOD")) {
        cp += 5;
        SKIPBLANK(cp);
        newentry->floodinfo.chatFloodProtectNum = q2a_atoi(cp);
        while (isdigit(*cp)) {
            cp++;
        }
        SKIPBLANK(cp);
        newentry->floodinfo.chatFloodProtectSec = q2a_atoi(cp);
        while (isdigit(*cp)) {
            cp++;
        }
        SKIPBLANK(cp);
        newentry->floodinfo.chatFloodProtectSilence = q2a_atoi(cp);
        if (*cp == '-') {
            cp++;
        }
        while (isdigit(*cp)) {
            cp++;
        }
        SKIPBLANK(cp);
        if (newentry->floodinfo.chatFloodProtectNum && newentry->floodinfo.chatFloodProtectSec) {
            newentry->floodinfo.chatFloodProtect = true;
        } else {
            newentry->floodinfo.chatFloodProtect = false;
        }
    } else {
        newentry->floodinfo.chatFloodProtect = false;
    }

    // get MSG
    if (startContains(cp, "MSG")) {
        cp += 3;
        SKIPBLANK(cp);
        cp++;
        cp = processString(buffer2, cp, sizeof (buffer2) - 1, '\"');

        // make sure you are at the end quote
        while (*cp && *cp != '\"') {
            cp++;
        }
        cp++;
        SKIPBLANK(cp);
        num = q2a_strlen(buffer2);
        if (num) {
            newentry->msg = G_Malloc(num + 1);
            q2a_strncpy(newentry->msg, buffer2, num + 1);
        } else {
            newentry->msg = NULL;
        }
    } else {
        newentry->msg = NULL;
    }

    // do you have a valid ban record?
    if (newentry->type == NOTUSED || invalid ||
            (!all && newentry->type == NICKALL && newentry->addr.mask_bits == 0 && !newentry->vpn && !newentry->asn[0] &&
             newentry->maxnumberofconnects == 0 && (!allver && !newentry->version[0])) ||
            (newentry->type == NICKRE && !newentry->r)) {
        // no, abort
        if (newentry->msg) {
            G_Free(newentry->msg);
        }
        G_Free(newentry);
        Q_printf("Error loading BAN\n");
    } else {
        // we have the ban record...
        // insert at the head of the correct list.
        newentry->bannum = banNumUpto;
        banNumUpto++;

        newentry->next = banhead;
        banhead = newentry;
    }
    return cp;
}

/**
 * Parses one chat filter definition starting at "CHATBAN:" (see
 * CHATBANFILE_LAYOUT in g_ban.h for the grammar - a LIKE or RE match
 * type, the quoted pattern to match against, and an optional MSG).
 * Unlike parseBanLine() above, which decides whether a player is
 * allowed to connect at all, this is the sibling for chat filtering: a
 * player's chat message matching the compiled pattern gets muted/
 * blocked rather than the player being refused a connection. Builds a
 * new chatbaninfo_t from those fields and - if it's not a no-op/broken
 * entry (no pattern given, or a regex that failed to compile) - assigns
 * it a sequential bannum and prepends it to the global chatbanhead list.
 *
 * This is the one parser behind every path that loads CHATBAN: entries
 * - both the local ban list (readBanFile(), one fgets() line at a time)
 * and an entire HTTP-fetched remote ban list (parseBanFileContents(),
 * over one in-memory blob) - so the textual chatban grammar only has to
 * be implemented once.
 *
 * cp: pointer into the buffer positioned at "CHATBAN:", the start of
 *     this entry's fields.
 *
 * Returns a pointer to just past what this entry consumed, so the
 * caller can resume scanning the same buffer for the next entry. This
 * only actually matters for parseBanFileContents(), which parses a
 * whole blob in one pass; readBanFile() re-reads a fresh line via
 * fgets() every iteration regardless, so it doesn't use the returned
 * pointer for anything.
 *
 * Called from readBanFile() and parseBanFileContents() (both in this
 * file) whenever a line starts with "CHATBAN:".
 */
char *parseChatbanLine(char *cp) {
    chatbaninfo_t *cnewentry;
    char strbuffer[256];
    int num;

    q2a_memset(strbuffer, 0, sizeof(strbuffer));
    cnewentry = G_Malloc(sizeof(chatbaninfo_t));
    cnewentry->loadType = LT_PERM;
    cnewentry->r = 0;

    cp += 8;
    SKIPBLANK(cp);

    if (startContains(cp, "LIKE")) {
        cp += 4;
        SKIPBLANK(cp);
        cnewentry->type = CHATLIKE;
    } else if (startContains(cp, "RE")) {
        cp += 2;
        SKIPBLANK(cp);
        cnewentry->type = CHATRE;
    } else {
        cnewentry->type = CHATLIKE;
    }

    if (*cp == '\"') {
        cp++;
        cp = processString(cnewentry->chat, cp, sizeof (cnewentry->chat) - 1, '\"');

        // make sure you are at the end quote
        while (*cp && *cp != '\"') {
            cp++;
        }
        cp++;
        SKIPBLANK(cp);

        if (cnewentry->type == CHATRE) { // compile RE
            Q_strlcpy(strbuffer, cnewentry->chat, sizeof(strbuffer));
            upperCase(strbuffer);
            cnewentry->r = re_compile(strbuffer);
            if (!cnewentry->r) {
                cnewentry->type = CHATLIKE;
            }
        }
    } else {
        cnewentry->type = CNOTUSED;
    }

    // get MSG
    if (startContains(cp, "MSG")) {
        cp += 3;
        SKIPBLANK(cp);
        cp++; // swallow the "
        cp = processString(buffer2, cp, sizeof (buffer2) - 1, '\"');

        // make sure you are at the end quote
        while (*cp && *cp != '\"') {
            cp++;
        }
        cp++;
        SKIPBLANK(cp);
        num = q2a_strlen(buffer2);

        if (num) {
            cnewentry->msg = G_Malloc(num + 1);
            q2a_strncpy(cnewentry->msg, buffer2, num + 1);
        } else {
            cnewentry->msg = NULL;
        }
    } else {
        cnewentry->msg = NULL;
    }

    // do you have a valid ban record?
    if (cnewentry->type == CNOTUSED || (cnewentry->type == CHATRE && !cnewentry->r)) {
        // no, abort
        if (cnewentry->msg) {
            G_Free(cnewentry->msg);
        }
        G_Free(cnewentry);
        Q_printf("invalid chatban, syntax: %s\n", CHATBANFILE_LAYOUT);
    } else {
        // we have the ban record...
        // insert at the head of the correct list.
        cnewentry->bannum = chatBanNumUpto;
        chatBanNumUpto++;

        cnewentry->next = chatbanhead;
        chatbanhead = cnewentry;
    }
    return cp;
}

/**
 * Parse an INCLUDE: message in a ban file.
 */
char *parseBanIncludeLine(char *in) {
    char strbuffer[256];

    q2a_memset(strbuffer, 0, sizeof(strbuffer));
    in += 8;        // swallow "INCLUDE:"
    SKIPBLANK(in);
    if (*in == '\"') {
        in++;
        in = processString(strbuffer, in, sizeof(strbuffer) - 1, '\"');
        if (strbuffer[0]) {
            if (startContains(strbuffer, "http")) {
                Q_printf("reading remote ban file: %s\n", strbuffer);
                readRemoteBanFile(strbuffer);
            } else {
                if (validatePath(strbuffer) == PATH_INVALID) {
                    Q_printf("invalid path in ban config: %s\n", strbuffer);
                } else {
                    Q_printf("reading included ban file: %s\n", strbuffer);
                    readBanFile(strbuffer);
                }
            }
        } else {
            Q_printf("ban parse error, syntax: INCLUDE: \"<file|url>\"\n");
        }
    } else {
        Q_printf("ban parse error, syntax: INCLUDE: \"<file|url>\"\n");
    }
    return in;
}
