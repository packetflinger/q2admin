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
 * Fetch an Anticheat exception file from an HTTP server
 */
bool acGetRemoteFile(char *bfname) {
    FILE *outf;
    char localfilename[MAX_QPATH];

    Q_snprintf(localfilename, sizeof(localfilename), "%s/%s", moddir, ANTICHEATEXCEPTIONLOCALFILE);
    outf = fopen(localfilename, "r");
    if (!outf) {
        cprintf_internal(NULL, PRINT_HIGH, "Error opening local anticheat exception file.\n");
        return false;
    }
    /*
    if (!GetURLContents(bfname)) {
        cprintf_internal(NULL, PRINT_HIGH, "Error fetching remote anticheat file: %s\n", bfname);
        fclose(outf);
        return false;
    }
    */
    fclose(outf);
    return true;
}

/**
 *
 */
void acUpdateList(void) {
    if ((int) q2adminanticheat_enable->value) {
        bool ret;
        char cfgAnticheatRemoteList[100];

        if (!q2adminanticheat_file || isBlank(q2adminanticheat_file->string)) {
            q2a_strncpy(cfgAnticheatRemoteList, ANTICHEATEXCEPTIONREMOTEFILE, sizeof(cfgAnticheatRemoteList)-1);
        } else {
            q2a_strncpy(cfgAnticheatRemoteList, q2adminanticheat_file->string, sizeof(cfgAnticheatRemoteList)-1);
        }
        ret = acGetRemoteFile(cfgAnticheatRemoteList);
        if (!ret) {
            //gi.dprintf("WARNING: " ANTICHEATEXCEPTIONREMOTEFILE " could not be found\n");
            logEvent(LT_INTERNALWARN, 0, NULL, ANTICHEATEXCEPTIONREMOTEFILE " could not be found", IW_BANSETUPLOAD, 0.0, true);
            return;
        }
        gi.dprintf("Remote anticheat config downloaded\n");
    }
}

/**
 * exec the exception config file
 *
 * Execute exception list even if the download was not succeeded, since there
 * is probably an old version available.
 */
void acLoadExceptions(void) {	
    if ((int) q2adminanticheat_enable->value) {
        acUpdateList();
        q2a_strncpy(buffer, "exec " ANTICHEATEXCEPTIONLOCALFILE "\n", sizeof(buffer)-1);
        gi.AddCommandString(buffer);
    }
}

/**
 * This seems redundant
 */
void acReloadExceptions(int startarg, edict_t *ent, int client) {
    acLoadExceptions();
    cprintf_internal(ent, PRINT_HIGH, "Exceptionlist loaded.\n");
}

/**
 *
 */
bool acReadRemoteHashListFile(char *bfname, char *blname) {
    FILE *outf;
    generic_file_t file;
    size_t len;

    Q_snprintf(buffer, sizeof(buffer), "%s/%s", moddir, blname);
    outf = fopen(buffer, "w");
    if (!outf) {
        gi.dprintf("Error opening local hash list file.\n");
        return false;
    }

    file.size = 0xffff;
    file.data = G_Malloc(file.size);
    file.index = 0;

    httpGetFile(&file, bfname);
    len = fwrite(file.data, file.index, 1, outf);
    fclose(outf);
    G_Free(file.data);
    if (!(len == 1 || len == file.index)) {
        return false;
    }
    return true;
}

/**
 * download up to date anticheat config file including all execptions for r1ch
 * ugly code.. ;x
 */
void getR1chHashList(char *hashname) {

    char cfgHashList_enabled[100];
    q2a_strncpy(cfgHashList_enabled, q2adminhashlist_enable->string, sizeof(cfgHashList_enabled)-1);

    if (cfgHashList_enabled[0] == '1') {
        bool ret;
        char cfgHashRemoteList[100];

        if (!q2adminhashlist_dir || isBlank(q2adminhashlist_dir->string)) {
            q2a_strcat(q2a_strcat(q2a_strncpy(cfgHashRemoteList, HASHLISTREMOTEDIR, sizeof(cfgHashRemoteList)-1), "/"), hashname);
        } else {
            q2a_strcat(q2a_strcat(q2a_strncpy(cfgHashRemoteList, q2adminhashlist_dir->string, sizeof(cfgHashRemoteList)-1), "/"), hashname);
        }
        ret = acReadRemoteHashListFile(cfgHashRemoteList, hashname);

        if (!ret) {
            logEvent(LT_INTERNALWARN, 0, NULL, HASHLISTREMOTEDIR " could not be found", IW_BANSETUPLOAD, 0.0, true);
        }
    }
}

/**
 * Load the cvar, hash and tokens hash lists
 */
void acLoadHashList(void) {
    char cfgHashList_enabled[100];
    q2a_strncpy(cfgHashList_enabled, q2adminhashlist_enable->string, sizeof(cfgHashList_enabled)-1);
    if (cfgHashList_enabled[0] == '1') {
        getR1chHashList("anticheat-cvars.txt");
        getR1chHashList("anticheat-hashes.txt");
        getR1chHashList("anticheat-tokens.txt");
    }
}

/**
 * Called for the reloadhashlist command
 */
void reloadhashlistRun(int startarg, edict_t *ent, int client) {
    acLoadHashList();
    cprintf_internal(ent, PRINT_HIGH, "Remote hashlist loaded.\n");
}
