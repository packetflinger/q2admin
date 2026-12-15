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

// server, mod, proxy connectivity
game_import_t gi;       // server access from q2admin
game_export_t ge;       // q2admin access from server
game_export_t *ge_mod;  // game access from q2admin

// console variables
cvar_t *configfile_ban;
cvar_t *configfile_bypass;
cvar_t *configfile_cloud;
cvar_t *configfile_cvar;
cvar_t *configfile_disable;
cvar_t *configfile_flood;
cvar_t *configfile_login;
cvar_t *configfile_log;
cvar_t *configfile_rcon;
cvar_t *configfile_spawn;
cvar_t *configfile_vote;
cvar_t *gamedir;
cvar_t *g_features;
cvar_t *logfile;
cvar_t *maxclients;
cvar_t *port;
cvar_t *q2aconfig;
cvar_t *q2adminbantxt;
cvar_t *q2adminbanremotetxt;
cvar_t *q2adminbanremotetxt_enable;
cvar_t *q2adminanticheat_enable;
cvar_t *q2adminanticheat_file;
cvar_t *q2adminhashlist_enable;
cvar_t *q2adminhashlist_dir;
cvar_t *rcon_password;
cvar_t *rconpassword;   // why?
cvar_t *serverbindip;
cvar_t *sv_features;
cvar_t *spawn_swap_bfg;
cvar_t *spawn_swap_chaingun;
cvar_t *spawn_swap_grenadelauncher;
cvar_t *spawn_swap_grenades;
cvar_t *spawn_swap_hyperblaster;
cvar_t *spawn_swap_invulnerability;
cvar_t *spawn_swap_machinegun;
cvar_t *spawn_swap_megahealth;
cvar_t *spawn_swap_powershield;
cvar_t *spawn_swap_quad;
cvar_t *spawn_swap_railgun;
cvar_t *spawn_swap_rocketlauncher;
cvar_t *spawn_swap_shotgun;
cvar_t *spawn_swap_supershotgun;

// default settings, overridden by q2admin.cfg and friends
char adminpassword[256];
bool banOnConnect                       = true;
char buffer[0x10000];
char buffer2[256];
char chatFloodProtectMsg[256];
bool checkClientIpAddress               = true;
char clientVoteCommand[256];
int client_map_cfg                      = CLMAPCFG_EXACT | CLMAPCFG_ALL;
cloud_config_t cloud_config = {
        .address = "[::1]",
        .cmd_invite = "!invite",
        .cmd_seen = "!seen",
        .cmd_teleport = "!teleport",
        .cmd_whois = "!whois",
        .dns = "64",
        .enabled = false,
        .encryption = true,
        .flags = 4095,
        .port = 9988,
        .private = "private.pem",
        .public = "public.pem",
        .serverkey = "server.pem",
        .uuid = "00000000-0000-0000-0000-000000000000",
};
bool cl_anglespeedkey_display           = true;
bool cl_anglespeedkey_enable            = false;
bool cl_anglespeedkey_kick              = false;
char cl_anglespeedkey_kickmsg[256];
bool cl_pitchspeed_display              = true;
bool cl_pitchspeed_enable               = false;
bool cl_pitchspeed_kick                 = false;
char cl_pitchspeed_kickmsg[256];
char com_token[MAX_TOKEN_CHARS];
bool consolechat_disable                = false;
bool consolelog_enable                  = true;
char consolelog_pattern[256]            = "[q2a] %s\n";
char customClientCmd[256];
char customClientCmdConnect[256];
char customServerCmd[256];
char customServerCmdConnect[256];
char defaultreconnectmessage[256];
bool disconnectuser                     = true;
bool displayimpulses                    = false;
bool displaynamechange                  = true;
bool displayzbotuser                    = true;
bool dllloaded                          = false;
char dllname[256];
bool do_franck_check                    = true;
bool do_vid_restart                     = false;
bool enforce_deadlines                  = true;
bool extendedsay_enable                 = true;
bool filternonprintabletext             = true;
char *finalentities;
struct chatflood_s floodinfo = {
    false, 5, 2, 10
};
bool fpsFloodExempt                     = false;
int framesperprocess                    = 0;
float frametime                         = 0.1;  // seconds per frame
char gamelibrary[MAX_QPATH]             = ""; // game library from config file
bool gamemaptomap                       = false;
int gl_driver_check                     = 0;
int gl_driver_max_changes               = 3;
char gmapname[MAX_QPATH];
char modifiedclientmsg[256];
char http_cacert_path[256]              = "/etc/ssl/certs";
bool http_debug                         = false;
bool http_enable                        = true;
bool http_verifyssl                     = false;
int  hz                                 = 10;
int  ip_limit                           = 0;
int  ip_limit_vpn                       = 0;
int lframenum;
bool lockDownServer                     = false;
char lockoutmsg[256]                    = "Server is currently locked";
int logfilecheckcount;
float ltime;
bool mapcfgexec                         = false;
int maxclientsperframe                  = 100;
int maxfpsallowed                       = 150;
int maxMsgLevel                         = 3;
int maxrateallowed                      = 15000;
int maxReconnectList                    = 0;
int maxretryList                        = 0;
int max_pmod_noreply                    = 2;
int minfpsallowed                       = 1;
int minrateallowed                      = 1;
char motd[4096];
msec_limits_t msec = {
        .max_allowed    = 5600,
        .min_required   = 0,    // 4400 should be a good value
        .timespan       = 5,
        .max_violations = 2
};
bool nameChangeFloodProtect             = true;
char nameChangeFloodProtectMsg[256]     = "Too many name changes";
int nameChangeFloodProtectNum           = 5;
int nameChangeFloodProtectSec           = 2;
int nameChangeFloodProtectSilence       = 10;
int numofdisplays                       = 4;
bool private_command_kick               = false;
proxyinfo_t *proxyinfo;
proxyinfo_t *proxyinfoBase;
int proxy_bwproxy                       = 1;
int proxy_nitro2                        = 1;
bool q2a_command_check                  = false;
int q2a_developer                       = 0;
int randomwaitreporttime                = 55;
reconnect_info *reconnectlist;
proxyreconnectinfo_t *reconnectproxyinfo;
char reconnect_address[256]             = {0};
int reconnect_checklevel                = 0;
int reconnect_time                      = 60;
// "msg" excluded: yquake2 never sends it (not in its userinfo cvars), so
// requiring it rejected every yquake2 connection. Safe to omit - both
// places that read it already tolerate a missing value (q2a_atoi("") == 0,
// the most permissive message level).
char *required_ui_keys[]                = {"name", "rate", "skin", NULL}; // end with null
retrylist_info *retrylist;
int runmode                             = 100; // don't change this
bool say_group_enable                   = false;
bool say_person_enable                  = true;
bool serverinfoenable                   = true;
char serverip[256]                      = "127.0.0.1";  // TODO: remove this
bool skinChangeFloodProtect             = true;
char skinChangeFloodProtectMsg[256]     = "Too many skin changes";
int skinChangeFloodProtectNum           = 5;
int skinChangeFloodProtectSec           = 2;
int skinChangeFloodProtectSilence       = 10;
char skincrashmsg[256];
bool spawnentities_enable               = true;
bool spawnentities_internal_enable      = true;
int speedbot_check_type                 = 3;
int startup_attempts                    = 3;  // q2startNN sends before giving up, see startupAttemptsUsed()
char timescaleuserdisplay[256];
bool userinfoProxy                      = false;
// true when q2admin requested GMF_EXTRA_USERINFO on the mod's behalf (see
// InitGame()), so the mod needs the extra keys merged into one string
static bool userinfoProxyActive         = false;
int UserinfoChangeTime                  = 60;
int UserinfoChangeCount                 = 40;
char version[256];
bool vote_enable                        = false;
char vpn_api_host[256]                  = "iplogs.com";
char vpn_api_path[256]                  = "/v1/check";
bool vpn_enable                         = false;
char vpn_ignorelist[1024]               = "";
bool zbotdetect                         = true;
char motdFilename[256];
char zbotuserdisplay[256];
int server_protocol                     = PROTOCOL_VANILLA;

//r1ch 2005-01-26 disable hugely buggy commands BEGIN
/*bool play_team_enable = false;
bool play_all_enable = false;
bool play_person_enable = false;*/
//r1ch 2005-01-26 disable hugely buggy commands END

// Classnames allowed for entity swapping via the spawn_tune_* cvars. If you
// change this list, don't forget to adjust MAX_ENTALLOWLIST
const char *entAllowlist[MAX_ENTALLOWLIST] = {
        "item_armor_body",      // RA
        "item_armor_combat",    // YA
        "item_armor_jacket",    // GA
        "item_armor_shard",
        "item_power_screen",    // only from front
        "item_power_shield",    // total body
        "item_health",
        "item_health_small",    // stim pack
        "item_health_large",
        "item_health_mega",
        "weapon_blaster",
        "weapon_shotgun",
        "weapon_supershotgun",
        "weapon_machinegun",
        "weapon_chaingun",
        "ammo_grenades",        // hand grenades
        "weapon_grenadelauncher",
        "weapon_rocketlauncher",
        "weapon_hyperblaster",
        "weapon_railgun",
        "weapon_bfg",
        "ammo_shells",
        "ammo_bullets",
        "ammo_cells",
        "ammo_rockets",
        "ammo_slugs",
        "item_quad",
        "item_invulnerability",
        "item_silencer",
        "item_breather",
        "item_enviro",
        "item_ancient_head",
        "item_adrenaline",
        "item_bandolier",
        "item_pack",            // backpack
        "key_data_cd",
        "key_power_cube",
        "key_pyramid",
        "key_data_spinner",
        "key_pass",
        "key_blue_key",
        "key_red_key",
        "key_commander_head",
};

/**
 * Ensure the user-specified classname from CVAR for entity substitution is a
 * valid classname and not something made up or misspelled that will cause a
 * crash or weirdness.
 */
bool entSwapAllowed(char *cn) {
    for (int i = 0; i < MAX_ENTALLOWLIST; i++) {
        if (Q_stricmp((char *)entAllowlist[i], cn) == 0) {
            return true;
        }
    }
    return false;
}

/**
 * Com_Parse will parse a token out of a string.
 *
 * It will provide you with the next word in the string. Whitespace is ignored
 * (multiple spaces, tabs, newlines). A quoted string containing spaces is
 * considered a single token and will be returned minus the quotes. C-style
 * comments (//) are ignored until a newline is reached. The input pointer is
 * modified every time this function is run.
 *
 * data_p
 *   The input string (will be modified)
 *
 * command_p
 *   Will be written with a pointer to where in the input the token
 *   was found
 *
 * Return value is just the word parsed
 */
char *COM_Parse(char **data_p, char **command_p) {
    int c;
    int len;
    char *data;

    data = *data_p;
    len = 0;
    com_token[0] = 0;

    if (!data) {
        *data_p = NULL;
        return "";
    }

    // skip whitespace
skipwhite:
    while ((c = *data) <= ' ') {
        if (c == 0) {
            *data_p = NULL;
            return "";
        }
        data++;
    }

    // skip // comments
    if (c == '/' && data[1] == '/') {
        while (*data && *data != '\n') {
            data++;
        }

        goto skipwhite;
    }

    // handle quoted strings specially
    if (c == '\"') {
        data++;

        if (command_p) {
            *command_p = data;
        }

        while (1) {
            c = *data++;
            if (c == '\"' || !c) {
                com_token[len] = 0;
                *data_p = data;
                return com_token;
            }
            if (len < MAX_TOKEN_CHARS) {
                com_token[len] = c;
                len++;
            }
        }
    }

    if (command_p) {
        *command_p = data;
    }

    // parse a regular word
    do {
        if (len < MAX_TOKEN_CHARS) {
            com_token[len] = c;
            len++;
        }
        data++;
        c = *data;
    } while (c > 32);

    if (len == MAX_TOKEN_CHARS) {
        len = 0;
    }
    com_token[len] = 0;

    *data_p = data;
    return com_token;
}

/**
 * Extracts the client's IPv4/IPv6 address (and port) out of a userinfo
 * string. The normal case is a plain Info_ValueForKey(userinfo, "ip")
 * lookup, which is all that's needed for a userinfo string that's already
 * been merged into one continuous string (see the GMF_EXTRA_USERINFO
 * explanation on ClientConnect() above) - which is true of every current
 * caller, since ClientConnect() merges the two segments up front before
 * userinfo is passed anywhere else.
 *
 * If that lookup comes up empty, this falls back to scanning backward
 * from the end of the (first, NUL-terminated) segment for a trailing,
 * empty-valued "ip" key immediately before that embedded NUL - the
 * marker some GMF_EXTRA_USERINFO clients leave behind when the real ip
 * value has been relocated into the second, appended segment. If found,
 * it flags userInfoOverflow and returns a pointer positioned right past
 * that embedded NUL, at the start of the extra segment, rather than
 * giving up with an empty result. This exists defensively for a
 * not-yet-merged/raw userinfo buffer; given the exact reason
 * GMF_EXTRA_USERINFO relocates the ip key this way isn't fully understood
 * (see ClientConnect()'s comment), this fallback is kept as a safety net.
 *
 * userinfo:         the userinfo string to search.
 * userInfoOverflow: optional (may be NULL) out-param, set true only when
 *                   the fallback path above was taken.
 *
 * Returns a pointer into userinfo at the ip value (empty string if not
 * found at all); the caller is responsible for stripping off the ":port"
 * suffix if present.
 *
 * Called from UpdateInternalClientInfo() (during ClientConnect()) and
 * ClientConnect()'s reconnect_address handling, to recover a client's real
 * address from its userinfo.
 */
char *FindIpAddressInUserInfo(char *userinfo, bool *userInfoOverflow) {
    char *ip = Info_ValueForKey(userinfo, "ip");

    if (userInfoOverflow) {
        *userInfoOverflow = false;
    }
    if (*ip == 0) {
        char *ipuserinfo = userinfo + q2a_strlen(userinfo);
        while (ipuserinfo > userinfo && *ipuserinfo != '\\') { // find last "\\"
            ipuserinfo--;
        }
        if (ipuserinfo - 3 >= userinfo &&
                *(ipuserinfo - 3) == '\\' &&
                *(ipuserinfo - 2) == 'i' &&
                *(ipuserinfo - 1) == 'p') {
            if (userInfoOverflow) {
                *userInfoOverflow = true;
            }
            return ipuserinfo + 1;
        }
    }
    return ip;
}

/**
 * q2admin's intercept of the engine's Init callback - the very first
 * game-side entry point the engine calls, before any level loads or
 * client connects. This is where every piece of q2admin's own
 * server-lifetime state gets allocated and prepared:
 *
 *  - brings up libcurl globally (curl_global_init), since the various
 *    HTTP-backed features (VPN checks, cloud reporting) all
 *    depend on it and it must only be done once
 *  - detects which optional engine features are available (g_features/
 *    sv_features), and if the engine supports a variable server tick
 *    rate, reads the real sv_fps so q2admin's own frametime/ltime-based
 *    timeouts stay in sync with it instead of assuming the default
 *  - allocates and zeroes the core proxyinfo array (sized maxclients+1,
 *    the extra slot being the "-1" global slot used throughout q2admin)
 *    along with the lockdown-reconnect and redirect-reconnect tracking
 *    arrays (reconnectproxyinfo, reconnectlist, retrylist)
 *  - loads the admin config (readAdminConfig()), which is what actually
 *    puts q2admin's own tunables into effect
 *  - optionally sets up the whois tracking table, then brings up the
 *    HTTP subsystem and the cloud admin service connection
 *
 * The real game mod's own Init() is called deliberately early, before
 * proxyinfo is allocated - anything reachable from the mod's Init (per
 * the inline warning below) must not touch proxyinfo, since it doesn't
 * exist yet at that point.
 *
 * Takes no parameters - it's a bare engine entry point.
 *
 * Called by the engine itself (via the exported game API) once, at
 * server startup.
 */
void InitGame(void) {
    int i;

    profile_init(1);
    profile_init(2);

    proxyinfo = NULL;

    if (!dllloaded) {
        return;
    }

    if (runmode < 100) {
        gi.dprintf("(Q2Admin runlevel %d)\n", runmode);
    }

    if (runmode == 0) {
        ge_mod->Init();
        G_MergeEdicts();
        return;
    }

    profile_start(1);
    profile_start(2);
    
    curl_global_init(CURL_GLOBAL_ALL);

    /* Be carefull with all functions called from this one (like dprintf_internal) 
    to not use proxyinfo pointer because it's not initialized yet. -Harven */
    ge_mod->Init(); 

    profile_stop(2, "mod->InitGame", 0, NULL);

    G_MergeEdicts();

    g_features = gi.cvar("g_features", "0", CVAR_NOSET);
    sv_features = gi.cvar("sv_features", "0", CVAR_NOSET);

    // A mod declares the optional engine features it wants by setting
    // g_features during its own Init(), which just ran above. With
    // userinfo_proxy set, q2admin asks for GMF_EXTRA_USERINFO on the mod's
    // behalf, then merges the extra keys into one ordinary userinfo string
    // before forwarding ClientConnect() - so a mod that knows nothing about
    // the feature still gets the challenge/protocol/qport/zlib data.
    //
    // Only worth doing when the engine can actually supply it; asking an
    // engine that can't would leave g_features advertising a feature that
    // never arrives. The engine reads g_features after ge->Init() returns,
    // and this runs inside that call, so the change is seen in time.
    userinfoProxyActive = false;
    if (userinfoProxy
            && ((unsigned)sv_features->value & GMF_EXTRA_USERINFO)
            && !((unsigned)g_features->value & GMF_EXTRA_USERINFO)) {
        userinfoProxyActive = true;
        g_features = gi.cvar_forceset("g_features",
                va("%d", (int)g_features->value | GMF_EXTRA_USERINFO));
        Q_printf("userinfo_proxy: requesting extra userinfo for the mod\n");
    }

    if (((unsigned)sv_features->value) > 0 && ((unsigned)sv_features->value) < GMF_ENHANCED_SAVEGAMES) {
        server_protocol = PROTOCOL_R1Q2;
    } else if (((unsigned)sv_features->value) >= GMF_ENHANCED_SAVEGAMES) {
        server_protocol = PROTOCOL_Q2PRO;
    }

    if (q2a_developer) {
        Q_printf("Game supports:   %s\n", featuresToString((int)g_features->value));
        Q_printf("Server supports: %s\n", featuresToString((int)sv_features->value));
    }

    if (FEATURE_SUPPORTED(GMF_VARIABLE_FPS)) {
        hz = (int) gi.cvar("sv_fps", "10", CVAR_NOSET)->value;
        frametime = (float) 1 / hz;
        Q_printf("server fps=%d\n", hz);
    }

    maxclients = gi.cvar("maxclients", "4", 0);
    logfile = gi.cvar("logfile", "0", 0);
    rconpassword = gi.cvar("rcon_password", "", 0);
    proxyinfoBase = G_Malloc((maxclients->value + 1) * sizeof(proxyinfo_t));
    q2a_memset(proxyinfoBase, 0x0, (maxclients->value + 1) * sizeof(proxyinfo_t));
    proxyinfo = proxyinfoBase;
    proxyinfo += 1;
    proxyinfo[-1].inuse = 1;

    reconnectproxyinfo = G_Malloc(maxclients->value * sizeof(proxyreconnectinfo_t));
    q2a_memset(reconnectproxyinfo, 0x0, maxclients->value * sizeof(proxyreconnectinfo_t));

    reconnectCapacity = (unsigned int) maxclients->value;
    reconnectlist = (reconnect_info *) G_Malloc(reconnectCapacity * sizeof(reconnect_info));
    maxReconnectList = 0;

    retrylist = (retrylist_info *) G_Malloc(reconnectCapacity * sizeof (retrylist_info));
    maxretryList = 0;

    logEvent(LT_SERVERINIT, 0, NULL, NULL, 0, 0.0, false);

    banhead = NULL;
    motd[0] = 0;

    for (i = -1; i < maxclients->value; i++) {
        proxyinfo[i].speedfreeze = 0;
        proxyinfo[i].enteredgame = 0;
        proxyinfo[i].show_fps = false;
        proxyinfo[i].frames_count = 0;
        proxyinfo[i].timescale = 0;
        proxyinfo[i].admin_level = 0;
        proxyinfo[i].bypass_level = 0;
        proxyinfo[i].clientcommand = 0;
        proxyinfo[i].pmod_noreply_count = 0;
        proxyinfo[i].pcmd_noreply_count = 0;
        proxyinfo[i].private_command = 0;
        proxyinfo[i].pmod = 0;
        proxyinfo[i].pver = 0;
        proxyinfo[i].done_server_and_blocklist = 0;
        proxyinfo[i].cmdlist = 0;
        proxyinfo[i].cmdlist_timeout = 0;
        proxyinfo[i].newcmd_timeout = 0;
        proxyinfo[i].pmodver = 0;
        proxyinfo[i].gl_driver[0] = 0;
        proxyinfo[i].gl_driver_changes = 0;
        proxyinfo[i].vid_restart = false;
        proxyinfo[i].userid = -1;
        proxyinfo[i].inuse = 0;
        proxyinfo[i].admin = 0;
        proxyinfo[i].clientcommand = 0;
        proxyinfo[i].stuffFile = 0;
        proxyinfo[i].floodinfo.chatFloodProtect = false;
        proxyinfo[i].impulsesgenerated = 0;
        proxyinfo[i].retries = 0;
        proxyinfo[i].rbotretries = 0;
        proxyinfo[i].charindex = 0;
        proxyinfo[i].teststr[0] = 0;
        proxyinfo[i].votescast = 0;
        proxyinfo[i].votetimeout = 0;
        proxyinfo[i].checked_hacked_exe = 0;
        proxyinfo[i].ent = 0;

        q2a_memset(&proxyinfo[i].chat_stats, 0, sizeof(chatstats_t));
        q2a_memset(&proxyinfo[i].freeze, 0, sizeof(freeze_t));
        q2a_memset(&proxyinfo[i].msec, 0, sizeof(player_msec_t));
        q2a_memset(&proxyinfo[i].userinfo, 0, sizeof(userinfo_t));
        q2a_memset(&proxyinfo[i].hack, 0, sizeof(hack_t));

        proxyinfo[i].userinfo.changed_start = ltime;

        removeClientCommands(i);
    }

    readAdminConfig();

    if (whois_active) {
        whois_details = G_Malloc(whois_active * sizeof(user_details_t));
        q2a_memset(whois_details, 0, whois_active * sizeof(user_details_t));
        whoisReadFile();
    }

    vpnCacheInit();

    profile_stop(1, "q2admin->InitGame", 0, NULL);
    httpInit();
    cloudInit();
}

/**
 * Substitute a single edict in the entities string.
 *
 * newents: the new entity string (the destination)
 * sub: the replacement (supplied via cvar)
 * needle: what we're looking for
 * token: what we have
 * found: a match was found and substituted
 *
 * TODO: Why does this not just return a bool instead of setting a pointer arg?
 * TODO: Check destination size. Currently just malloc-ing twice the size of
 *       the original entity string to cover. That combined with the entity
 *       allow-list keeps it relatively safe.
 */
void SubstituteEntity(char *newents, cvar_t *sub, char *needle, char *token, bool *found) {
    if (sub->string[0] && (!Q_stricmp(needle, token))) {
        if (!entSwapAllowed(sub->string)) {
            Q_printf("can't swap entities %s > %s (classname not allowlisted)\n", needle, sub->string);
            return;
        }
        q2a_strcat(newents, va("\"%s\"\n", sub->string));
        Q_printf("entity swap: %s > %s\n", needle, sub->string);
        *found = true;
    }
}

/**
 * Rebuilds the level's entity string, letting admins swap specific item
 * and weapon spawns (quad, invulnerability, power shield, mega health,
 * bfg, railgun, rocket launcher, hyperblaster, grenade launcher,
 * chaingun, machinegun, supershotgun, shotgun, grenades) for a different
 * classname at runtime via the `spawn_swap_*` CVARs, without having to
 * edit the map itself. This is how an admin can, say, disable quad damage
 * spawns or replace a railgun spawn with something else map-wide.
 *
 * Re-reads the current `spawn_swap_*` CVAR values, then walks oldents
 * token by token (brace/key/value, using the same tokenizer the engine
 * uses to parse entity strings) and copies each token into newents
 * unchanged, except that a value token matching a configured `spawn_swap_*`
 * classname is replaced via SubstituteEntity() with the configured
 * substitute (subject to the entity allow-list there).
 *
 * newents: destination buffer for the rebuilt entity string. Must already
 *          be allocated large enough by the caller (see the sizing TODO
 *          on SubstituteEntity() above).
 * oldents: the source entity string to read from (already run through
 *          checkDisabledEntities()'s classname stripping by the caller).
 *          Consumed locally as it's tokenized; the caller's own copy of
 *          the pointer is untouched.
 *
 * Called from SpawnEntities() every time a new level is entered, right
 * before the rebuilt entity string is handed to the real game mod's
 * SpawnEntities.
 */
void SubstituteEntities(char *newents, char *oldents) {
    bool replaced;
    char *com_tok, *classnamepos;

    spawn_swap_railgun = gi.cvar("spawn_swap_railgun", "", CVAR_GENERAL);
    spawn_swap_bfg = gi.cvar("spawn_swap_bfg", "", CVAR_GENERAL);
    spawn_swap_quad = gi.cvar("spawn_swap_quad", "", CVAR_GENERAL);
    spawn_swap_invulnerability = gi.cvar("spawn_swap_invulnerability", "", CVAR_GENERAL);
    spawn_swap_powershield = gi.cvar("spawn_swap_powershield", "", CVAR_GENERAL);
    spawn_swap_megahealth = gi.cvar("spawn_swap_megahealth", "", CVAR_GENERAL);
    spawn_swap_rocketlauncher = gi.cvar("spawn_swap_rocketlauncher", "", CVAR_GENERAL);
    spawn_swap_hyperblaster = gi.cvar("spawn_swap_hyperblaster", "", CVAR_GENERAL);
    spawn_swap_grenadelauncher = gi.cvar("spawn_swap_grenadelauncher", "", CVAR_GENERAL);
    spawn_swap_chaingun = gi.cvar("spawn_swap_chaingun", "", CVAR_GENERAL);
    spawn_swap_machinegun = gi.cvar("spawn_swap_machinegun", "", CVAR_GENERAL);
    spawn_swap_supershotgun = gi.cvar("spawn_swap_supershotgun", "", CVAR_GENERAL);
    spawn_swap_shotgun = gi.cvar("spawn_swap_shotgun", "", CVAR_GENERAL);
    spawn_swap_machinegun = gi.cvar("spawn_swap_machinegun", "", CVAR_GENERAL);
    spawn_swap_grenades = gi.cvar("spawn_swap_grenades", "", CVAR_GENERAL);

    while (true) {
        com_tok = NULL;
        classnamepos = NULL;

        // parse the opening brace
        com_tok = COM_Parse(&oldents, NULL);
        if (!oldents) {
            break;
        }

        q2a_strcat(newents, va("%s\n", com_tok));

        if (com_tok[0] != '{') {
            break;
        }

        // go through all the dictionary pairs
        while (true) {
            // parse key
            com_tok = COM_Parse(&oldents, &classnamepos);
            if (com_tok[0] == '}') {
                q2a_strcat(newents, va("%s\n", com_tok));
                break;
            }

            if (!oldents) {
                break;
            }

            q2a_strcat(newents, va("\"%s\" ", com_tok));

            // parse value
            com_tok = COM_Parse(&oldents, NULL);
            if (!oldents) {
                break;
            }

            replaced = false;
            SubstituteEntity(newents, spawn_swap_quad, "item_quad", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_invulnerability, "item_invulnerability", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_powershield, "item_power_shield", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_megahealth, "item_health_mega", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_bfg, "weapon_bfg", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_railgun, "weapon_railgun", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_rocketlauncher, "weapon_rocketlauncher", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_hyperblaster, "weapon_hyperblaster", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_grenadelauncher, "weapon_grenadelauncher", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_chaingun, "weapon_chaingun", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_machinegun, "weapon_machinegun", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_supershotgun, "weapon_supershotgun", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_shotgun, "weapon_shotgun", com_tok, &replaced);
            SubstituteEntity(newents, spawn_swap_grenades, "ammo_grenades", com_tok, &replaced);

            // add the original token if it wasn't replaced
            if (!replaced) {
                q2a_strcat(newents, va("\"%s\"\n", com_tok));
            }

            if (com_tok[0] == '}') {
                break;
            }
        }
    }
}

/**
 * q2admin's intercept of the engine's SpawnEntities callback, fired every
 * time a new level is entered (including level changes for a server that
 * stays up, not just once at boot). This is the natural point to do all
 * of q2admin's own per-level setup before handing off to the real game
 * mod, since a level change is q2admin's equivalent of a clean slate:
 *
 *  - resets the per-level portion of each client slot's proxyinfo (plus
 *    the -1 "global" slot), and more thoroughly for slots not currently
 *    in use, since state like admin/bypass level or flood counters
 *    shouldn't carry over stale
 *  - frees and reloads every admin-config list that can vary per level
 *    (bans, lrcon, flood, votes, disabled entities, checkvars, the MOTD,
 *    the VPN ignorelist), since maps can have their own overrides
 *  - re-randomizes the zbot-detection test strings/chars for this level,
 *    so a cheat client can't hardcode a fixed value across level changes
 *  - if spawnentities_enable, loads this map's optional
 *    q2adminmaps/<mapname>.q2aspawn file and walks the entity string,
 *    disabling (renaming classname so the engine's spawn code ignores
 *    it, and unlinking any "team" reference to it) any entity whose
 *    classname matches the disabled-entities list
 *  - rebuilds the entity string via SubstituteEntities() for the
 *    spawn_swap_* item/weapon swaps, and passes that rebuilt string
 *    (not the original) to the real game mod's SpawnEntities
 *  - afterward, reloads the remaining runtime lists, execs an optional
 *    per-map mapcfg/<mapname>-post.cfg, and updates/reports the new map
 *    to the cloud admin service
 *
 * mapname:    name of the map being loaded (used for the spawnlist
 *             filename, the mapcfg exec, and cloud reporting).
 * entities:   the level's raw entity string as decoded from the map. Note
 *             this is walked/consumed locally while scanning for disabled
 *             entities; a separate copy of the original pointer
 *             (backupentities) is kept so SubstituteEntities() can still
 *             read it from the start afterward.
 * spawnpoint: the player spawnpoint string; q2admin doesn't touch this,
 *             it's passed straight through to the real game mod.
 *
 * Called by the engine itself (via the exported game API) on every level
 * load.
 */
void SpawnEntities(char *mapname, char *entities, char *spawnpoint) {
    int len, currentlen;
    size_t finalentities_size;
    FILE *motdptr;
    int i;
    char *backupentities = entities;
    profile_init(1);
    profile_init(2);

    if (!dllloaded) {
        return;
    }

    if (runmode == 0) {
        ge_mod->SpawnEntities(mapname, backupentities, spawnpoint);
        G_MergeEdicts();
        return;
    }
    
    profile_start(1);

    for (i = -1; i < maxclients->value; i++) {
        if (i < 0 || proxyinfo[i].inuse == 0) {
            proxyinfo[i].speedfreeze = 0;
            proxyinfo[i].enteredgame = 0;
            proxyinfo[i].timescale = 0;
            proxyinfo[i].frames_count = 0;
            proxyinfo[i].show_fps = false;
            proxyinfo[i].admin_level = 0;
            proxyinfo[i].bypass_level = 0;
            proxyinfo[i].admin = 0;
            proxyinfo[i].clientcommand = 0;
            proxyinfo[i].floodinfo.chatFloodProtect = false;
            // Closed, not just dropped: inuse is 0 for a player still
            // answering the startup check as well as for an empty slot, and
            // that player can have a "!stuff FILE" read in progress. Only
            // ClientDisconnect() closed it, so a map change in that window
            // leaked the FILE for the life of the server.
            if (proxyinfo[i].stuffFile) {
                fclose(proxyinfo[i].stuffFile);
            }
            proxyinfo[i].stuffFile = 0;
            q2a_memset(&proxyinfo[i].msec, 0, sizeof(player_msec_t));
            // userinfo is kept: inuse is 0 not only for empty slots but for
            // a player still answering the startup check that ClientBegin()
            // starts, and the engine doesn't send userinfo again on a map
            // change. ClientConnect() replaces it for the slot's next player.
        } else {
            proxyinfo[i].clientcommand &= (LEVELCHANGE_KEEP);
        }
        proxyinfo[i].userinfo.changed_count = 0;
        proxyinfo[i].userinfo.changed_start = ltime;
        proxyinfo[i].pcmd_noreply_count = 0;
        proxyinfo[i].pmod_noreply_count = 0;
        proxyinfo[i].private_command = 0;
        proxyinfo[i].pmod = 0;
        proxyinfo[i].pver = 0;
        proxyinfo[i].done_server_and_blocklist = 0;
        proxyinfo[i].cmdlist = 0;
        proxyinfo[i].newcmd_timeout = 0;
        proxyinfo[i].cmdlist_timeout = 0;
        proxyinfo[i].pmodver = 0;
        proxyinfo[i].gl_driver_changes = 0;
        proxyinfo[i].gl_driver[0] = 0;
        proxyinfo[i].impulsesgenerated = 0;
        proxyinfo[i].rbotretries = 0;
        proxyinfo[i].retries = 0;
        proxyinfo[i].charindex = 0;
        proxyinfo[i].teststr[0] = 0;
        proxyinfo[i].userinfo.cl_pitchspeed = 0;
        proxyinfo[i].userinfo.cl_anglespeedkey = 0.0;
        proxyinfo[i].votescast = 0;
        proxyinfo[i].votetimeout = 0;
        proxyinfo[i].checked_hacked_exe = 0;
        removeClientCommands(i);
    }

    proxyinfo[-1].inuse = 1;
    freeBanLists();
    freeLRconLists();
    freeFloodLists();
    freeVoteLists();
    freeDisableLists();
    if (finalentities) {
        G_Free(finalentities);
    }

    motd[0] = 0;
    if (motdFilename[0]) {
        motdptr = fopen(motdFilename, "rt");
        if (!motdptr) {
            motdFilename[0] = 0;
        } else {
            len = 0;
            while (fgets(buffer, 256, motdptr)) {
                currentlen = q2a_strlen(buffer);
                if (len + currentlen > sizeof (motd)) {
                    break;
                }
                len += currentlen;
                q2a_strcat(motd, buffer);
            }
            fclose(motdptr);
        }
    }

    zbot_str_start_nl[7] = zbot_str_q2start[7] = '0' + (int) (9.9 * random());
    zbot_str_start_nl[8] = zbot_str_q2start[8] = '0' + (int) (9.9 * random());
    zbot_str_q2e[3] = '0' + (int) (9.9 * random());
    zbot_str_q2e[4] = '0' + (int) (9.9 * random());
    zbot_testchar1 = '0' + (int) (9.9 * random());
    zbot_testchar2 = '0' + (int) (9.9 * random());

    if (spawnentities_enable) {
        readSpawnLists();
        q2a_strncpy(buffer, moddir, sizeof(buffer)-1);
        q2a_strcat(buffer, "/q2adminmaps/");
        q2a_strcat(buffer, mapname);
        q2a_strcat(buffer, ".q2aspawn");
        readSpawnFile(buffer, true);

        bool replaceteam;
        bool entremoved;

        // parse out all the turned off entities...
        while (true) {
            char *com_tok = 0;
            char *classnamepos = 0;
            char *teampos = 0;
            char keyname[256];

            // parse the opening brace
            com_tok = COM_Parse(&entities, NULL);
            if (!entities) {
                break;
            }

            if (com_tok[0] != '{') {
                break;
            }

            replaceteam = false;
            entremoved = false;

            // go through all the dictionary pairs
            while (true) {
                // parse key
                com_tok = COM_Parse(&entities, &classnamepos);
                if (com_tok[0] == '}') {
                    break;
                }

                if (!entities) {
                    break;
                }

                q2a_strncpy(keyname, com_tok, sizeof (keyname) - 1);

                // parse value
                com_tok = COM_Parse(&entities, NULL);
                if (!entities) {
                    break;
                }

                if (com_tok[0] == '}') {
                    break;
                }

                if (q2a_strcmp(keyname, "team") == 0) {
                    teampos = classnamepos;
                    replaceteam = true;
                }

                if (!Q_stricmp("classname", keyname) && checkDisabledEntities(com_tok)) {
                    // Change the 'classname' entry to '_lassname', this makes
                    // the q2 code ignore it.
                    classnamepos[0] = '_';
                    // Side-effect: it may cause error messages on the console
                    // screen depending on the mod...
                    entremoved = true;
                }
            }

            // If teamed and removed, change 'team' entry to '_eam' to unlink
            // it from the rest
            if (teampos && replaceteam && entremoved) {
                teampos[0] = '_';
                teampos = 0;
                replaceteam = false;
            }
        }
    }

    // Twice the original leaves room for spawn_swap_* replacements longer
    // than the classnames they replace, plus the terminator.
    finalentities_size = (strlen(backupentities) * 2) + 1;
    finalentities = G_Malloc(finalentities_size);
    q2a_memset(finalentities, 0, finalentities_size);
    SubstituteEntities(finalentities, backupentities);

    profile_start(2);

    ge_mod->SpawnEntities(mapname, finalentities, spawnpoint);
    profile_stop(2, "mod->SpawnEntities", 0, NULL);

    G_MergeEdicts();

    readBanLists();
    acLoadExceptions();
    acLoadHashList();
    readLRconLists();
    readFloodLists();
    readVoteLists();
    readDisableLists();
    readCheckVarLists();
    vpnBuildIgnorelist();
    vpnCacheWrite();

    // exec the map cfg file...
    Q_snprintf(gmapname, sizeof(gmapname), "%s", mapname);
    if (mapcfgexec) {
        Q_snprintf(buffer, sizeof(buffer), "exec mapcfg/%s-post.cfg\n", mapname);
        gi.AddCommandString(buffer);
    }

    if (!*serverip) {
        gi.dprintf("You have not set a server ip.  Please add the following to %s\nserverip \"ip\" where ip matches the outgoing one of the server.\n", CFGFILE);
    }

    cloud.maxclients = (int) maxclients->value;
    q2a_strncpy(cloud.mapname, mapname, sizeof(cloud.mapname)-1);
    cloud.port = getport();

    if (cloud.state == CLOUD_STATE_TRUSTED) {
        cloudMap(mapname);
    }

    profile_stop(1, "q2admin->SpawnEntities", 0, NULL);
}

/**
 * Populates the connecting client's proxyinfo from their userinfo string
 * (the parts derivable straight from userinfo, before the rest of
 * ClientConnect()'s ban/flood checks run) and checks for the userinfo
 * signature of a couple of known third-party client-side proxy tools
 * (Nitro2 and bwproxy) that admins may want to disallow, since those are
 * a known way to mask a client's real behavior/identity from the server.
 *
 * Parses the client's real IP out of userinfo into proxyinfo[client].address
 * (special-cased for "loopback"), then checks for the "Nitro2"/"bwproxy"
 * userinfo keys those proxies add. If found and the corresponding
 * proxy_nitro2/proxy_bwproxy CVAR allows it, the connection is just
 * flagged (CCMD_NITRO2PROXY) and allowed to continue; if not allowed,
 * this returns true so the caller treats it as a bot/proxy signature
 * match and rejects/bans the connection.
 *
 * client:             the connecting client's index into proxyinfo.
 * ent:                the client's edict; currently unused here, kept for
 *                     signature consistency with sibling connect-time
 *                     checks.
 * userinfo:           the connecting client's raw userinfo string.
 * userInfoOverflow:   out-param, forwarded to FindIpAddressInUserInfo();
 *                     set if parsing the IP found the client's userinfo
 *                     had overflowed.
 *
 * Returns true if a disallowed proxy signature was found (caller should
 * reject/ban), false otherwise.
 *
 * Called from ClientConnect(), right after the client's proxyinfo slot is
 * reset for the new connection, before the remaining connect-time checks.
 */
bool UpdateInternalClientInfo(int client, edict_t *ent, char *userinfo, bool* userInfoOverflow) {
    char *ip = FindIpAddressInUserInfo(userinfo, userInfoOverflow);
    if (*ip) {
        if (q2a_strcmp(ip, "loopback") == 0) {
            net_parseIP(&proxyinfo[client].address, "127.0.0.1:0");
        } else {
            net_parseIP(&proxyinfo[client].address, ip);
        }
    }

    ip = Info_ValueForKey(userinfo, "Nitro2");
    if (*ip) {
        if (proxy_nitro2) {
            proxyinfo[client].clientcommand |= CCMD_NITRO2PROXY;
        } else {
            return true;
        }
    }

    ip = Info_ValueForKey(userinfo, "bwproxy");
    if (*ip) {
        if (proxy_bwproxy) {
            proxyinfo[client].clientcommand |= CCMD_NITRO2PROXY;
        } else {
            return true;
        }
    }
    return false;
}

/**
 * Keys the engine adds to a connecting client's userinfo: the client's
 * address, and with R1Q2/Q2Pro's extra userinfo the connection details.
 * They describe the connection rather than the player, and several change
 * on every connection (challenge, the port in ip, qport), so they're left
 * out when comparing userinfo across a reconnect.
 */
static const char *engineUserinfoKeys[] = {
    "challenge", "ip", "major", "minor", "netchan", "packetlen", "qport", "zlib", NULL
};

/**
 * Removes the engine-added keys above from a userinfo string, in place.
 */
static void stripEngineUserinfo(char *userinfo) {
    for (int i = 0; engineUserinfoKeys[i]; i++) {
        Info_RemoveKey(userinfo, engineUserinfoKeys[i]);
    }
}

/**
 * When q2admin redirects a connecting client elsewhere (reconnect_address
 * set - see ClientConnect()), it records them in reconnectlist and waits
 * for them to show back up. This decides whether an incoming connection is
 * that same player reconnecting, so q2admin can recognize the completed
 * reconnect and let it through instead of sending them away again.
 *
 * The address always has to match: the one stored when they were told to
 * reconnect against this connection's, both without a port since that can
 * legitimately change. Beyond that, reconnect_checklevel decides:
 *
 *   0 - the whole userinfo has to match, apart from the keys the engine
 *       adds itself (engineUserinfoKeys). Those can't be compared: the
 *       challenge and port change on every connection, and with extra
 *       userinfo the stored copy may not even have them.
 *   1 - only the name and skin have to match.
 *
 * entry:    the reconnectlist entry to compare against.
 * client:   the connecting client, whose address has already been parsed.
 * userinfo: the connecting client's userinfo. Not modified.
 *
 * Called from ClientConnect() and isExpectedReconnect().
 */
bool reconnectEntryMatches(reconnect_info *entry, int client, char *userinfo) {
    char mine[MAX_INFO_STRING * 2];
    char theirs[sizeof(entry->userinfo)];

    if (!entry->ip[0] || q2a_strcmp(entry->ip, IP(client)) != 0) {
        return false;
    }

    if (reconnect_checklevel) {
        if (q2a_strcmp(Info_ValueForKey(userinfo, "name"), Info_ValueForKey(entry->userinfo, "name")) != 0) {
            return false;
        }
        return q2a_strcmp(Info_ValueForKey(userinfo, "skin"), Info_ValueForKey(entry->userinfo, "skin")) == 0;
    }

    q2a_strncpy(mine, userinfo, sizeof(mine) - 1);
    mine[sizeof(mine) - 1] = 0;
    q2a_strncpy(theirs, entry->userinfo, sizeof(theirs) - 1);
    theirs[sizeof(theirs) - 1] = 0;
    stripEngineUserinfo(mine);
    stripEngineUserinfo(theirs);
    return q2a_strcmp(mine, theirs) == 0;
}

/**
 * Reconnect list bookkeeping, for the reconnect_address check.
 *
 * reconnectlist holds the players q2admin has told to reconnect, and
 * retrylist counts reconnect attempts per IP address so a client that never
 * manages it can be cut off. Each reconnect entry points at its address's
 * retry entry by index (retrylistidx, -1 for none). Both arrays hold
 * reconnectCapacity entries, and these helpers are the only way entries are
 * added or removed, which keeps the indexes valid and both lists bounded.
 */
unsigned int reconnectCapacity = 0;

/**
 * Whether any reconnect entry still points at retry entry r.
 */
static bool retryEntryInUse(int r) {
    for (int j = 0; j < maxReconnectList; j++) {
        if (reconnectlist[j].retrylistidx == r) {
            return true;
        }
    }
    return false;
}

/**
 * Removes retry entry r, shifting the later ones down and updating every
 * reconnect entry's index to match. Only call this for an entry nothing
 * points at.
 */
static void removeRetryEntry(int r) {
    if (r < 0 || r >= maxretryList) {
        return;
    }
    if (r + 1 < maxretryList) {
        q2a_memmove(&retrylist[r], &retrylist[r + 1], (maxretryList - (r + 1)) * sizeof(retrylist_info));
    }
    maxretryList--;
    for (int j = 0; j < maxReconnectList; j++) {
        if (reconnectlist[j].retrylistidx > r) {
            reconnectlist[j].retrylistidx--;
        }
    }
}

/**
 * Removes retry entry r if no reconnect entry points at it any more.
 */
void releaseRetryEntry(int r) {
    if (r >= 0 && !retryEntryInUse(r)) {
        removeRetryEntry(r);
    }
}

/**
 * Removes reconnect entry i, along with its retry entry if nothing else
 * points at it.
 *
 * keepRetry: keep the retry entry even if it's now unused, so the address's
 *            attempt count survives until its next reconnect entry is added.
 *            Unused entries are reclaimed by addRetryEntry() if space runs
 *            out.
 */
void removeReconnectEntry(int i, bool keepRetry) {
    int r;

    if (i < 0 || i >= maxReconnectList) {
        return;
    }
    r = reconnectlist[i].retrylistidx;
    if (i + 1 < maxReconnectList) {
        q2a_memmove(&reconnectlist[i], &reconnectlist[i + 1], (maxReconnectList - (i + 1)) * sizeof(reconnect_info));
    }
    maxReconnectList--;
    if (!keepRetry) {
        releaseRetryEntry(r);
    }
}

/**
 * Removes every reconnect entry whose time to reconnect has run out.
 */
void expireReconnectEntries(void) {
    int i = 0;

    while (i < maxReconnectList) {
        if (reconnectlist[i].reconnecttimeout < ltime) {
            removeReconnectEntry(i, false);
        } else {
            i++;
        }
    }
}

/**
 * Makes sure there's room for one more reconnect entry, dropping the oldest
 * (which expires soonest) when the list is full.
 */
void reserveReconnectEntry(void) {
    if (maxReconnectList >= (int) reconnectCapacity) {
        removeReconnectEntry(0, false);
    }
}

/**
 * Adds a retry entry for an address and returns its index, or -1 if there's
 * no room. Unused entries are reclaimed first if the list is full.
 */
int addRetryEntry(char *ip) {
    if (maxretryList >= (int) reconnectCapacity) {
        int r = 0;
        while (r < maxretryList) {
            if (!retryEntryInUse(r)) {
                removeRetryEntry(r);
            } else {
                r++;
            }
        }
    }
    if (maxretryList >= (int) reconnectCapacity) {
        return -1;
    }
    q2a_strncpy(retrylist[maxretryList].ip, ip, sizeof(retrylist[maxretryList].ip) - 1);
    retrylist[maxretryList].ip[sizeof(retrylist[maxretryList].ip) - 1] = 0;
    retrylist[maxretryList].retry = 0;
    return maxretryList++;
}

/**
 * While the server is locked down (lockDownServer), ClientDisconnect()
 * records the name of anyone who disconnects into reconnectproxyinfo so
 * they can rejoin despite the lockdown - otherwise a lockdown would also
 * strand players who simply drop and reconnect (a brief network blip, a
 * map change, etc) along with the new connections it's meant to keep out.
 *
 * Called from ClientConnect() whenever lockDownServer is active, to
 * decide whether an incoming connection is one of those returning
 * players or a genuinely new one that should be rejected. Consumes the
 * matching entry (one-time use, so it doesn't grant a standing bypass)
 * and returns false if found - meaning this connection is allowed
 * through despite the lockdown. Returns true (blocked) if no match is
 * found.
 */
bool checkReconnectList(char *username) {
    unsigned int i;

    for (i = 0; i < maxclients->value; i++) {
        if (reconnectproxyinfo[i].inuse && q2a_strcmp(reconnectproxyinfo[i].name, username) == 0) {
            reconnectproxyinfo[i].inuse = false;
            return false;
        }
    }
    return true;
}

/**
 * Is this connection q2pro's dummy MVD client? That's a fake client the
 * server creates entirely on its own to spectate the game for MVD
 * recording, with a fixed userinfo of:
 *
 *  "\name\[MVDSPEC]\skin\male/grunt\spectator\1\mvdspec\<ver>\ip\loopback"
 *
 * With GMF_EXTRA_USERINFO the "\mvdspec\...\ip\loopback" half arrives as the
 * extra segment after the NUL. The engine builds that segment itself for
 * real clients too (without mvdspec), so a player can't fake it by setting
 * keys in their own userinfo. Without the feature q2pro strips mvdspec from
 * every real client's userinfo, so its presence alone is trustworthy.
 *
 * ui:     the userinfo exactly as the engine passed it to ClientConnect()
 * extra:  the extra userinfo segment, or NULL if the feature isn't in use
 */
static bool IsMVDDummy(char *ui, char *extra) {
    char *info = extra ? extra : ui;

    return *Info_ValueForKey(info, "mvdspec")
            && q2a_strcmp(Info_ValueForKey(info, "ip"), "loopback") == 0;
}

/**
 * Flag a player whose userinfo carries the "mvdspec" key q2pro reserves for
 * its dummy MVD client. Real clients never send it, so it's only there if a
 * player set it hoping to be treated as the dummy (and skip checks). Without
 * GMF_EXTRA_USERINFO q2pro strips it before ClientConnect(), but it's still
 * worth catching here since it can be set later and arrive via
 * ClientUserinfoChanged(). Checking the key alone (rather than mvdspec with a
 * non-loopback ip) matters: a player can set ip too, and theirs is found
 * before the engine's in the merged userinfo.
 *
 * Called from ClientConnect() and ClientUserinfoChanged().
 */
static void checkMVDImposter(int client, char *userinfo) {
    if (proxyinfo[client].mvddummy || !*Info_ValueForKey(userinfo, "mvdspec")) {
        return;
    }
    Q_printf("%s: userinfo claims to be the MVD dummy client (IP = %s)\n", NAME(client), IP(client));
    raiseSignal(client, SIGNAL_MVD_IMPOSTER);
}

/**
 * Whether this connection is the reconnect that reconnect_address makes every
 * new player do, i.e. it matches an entry in the reconnect list.
 */
static bool isExpectedReconnect(int client, char *userinfo) {
    if (isBlank(reconnect_address)) {
        return false;
    }
    for (int i = 0; i < maxReconnectList; i++) {
        if (reconnectEntryMatches(&reconnectlist[i], client, userinfo)) {
            return true;
        }
    }
    return false;
}

/**
 * Called when a new player first connects to the server, before entering the
 * game. This function checks the userinfo string from the client as well.
 *
 * If the forward game library supports the GMF_EXTRA_USERINFO feature, the
 * player's IP will be removed from the standard userinfo and added to the
 * extended portion (not sure why). Therefore q2admin needs to be aware of
 * this feature and be able to find the client's IP depending on where it is.
 * When this feature is enabled, the extra data is appended AFTER THE NULL at
 * the end of the original userinfo string:
 *
 *  "\key1\val2\key2\val2<NULL>\exkey1\exval1\exkey2\exval2<NULL>"
 *
 * Q2admin will build a new userinfo string combining these into a single
 * string with only a null at the end. The extra userinfo should include these
 * key/value pairs:
 *
 *     challenge/<number>
 *     ip/<address:port>  (ex: "192.0.2.3:12345", ex: "[2001:db8::b00b:face]:12345")
 *     major/<protocol>   (ex: "36" the main protocol version, 34/35/36)
 *     minor/<protocol>   (ex: "1021" the minor protocol version)
 *     netchan/<type>     (ex: "1" )
 *     packetlen/<number> (ex: "1390" default MTU of 1400 with room for headers)
 *     qport/<number>     (ex: "234" random num for Q2 UDP connection tracking)
 *     zlib/<number>      ("1" or "0" depending on zlib support)
 *
 * Return values
 *  true  = allow client to proceed connecting (ClientBegin is next)
 *  false = reject the connection
 */
bool ClientConnect(edict_t *ent, char *ui) {
    int client;
    char *skinname, *extra = NULL, *userinfo;
    // Holds the standard and extra userinfo spliced together. va()'s buffers
    // rotate every 8 calls and this has to stay valid all the way down to the
    // ge_mod->ClientConnect() forward at the bottom of the function, which is
    // hundreds of lines and many va() calls away.
    char merged[MAX_INFO_STRING * 2];
    bool ret;
    bool userInfoOverflow = false;
    bool mvddummy;

    client = getEntOffset(ent) - 1;

    profile_init(1);
    profile_init(2);

    if (!dllloaded) {
        return false;
    }

    // Both early returns have to come before the feature check below.
    // InitGame() returns as soon as it sees runmode 0, which is before it
    // looks up g_features, so that pointer is still NULL here and
    // FEATURE_SUPPORTED() would dereference it. Nothing on this path wants
    // the merged userinfo anyway - runmode 0 forwards everything untouched.
    if (runmode == 0) {
        ret = ge_mod->ClientConnect(ent, ui);
        G_MergeEdicts();
        return ret;
    }

    if (FEATURE_SUPPORTED(GMF_EXTRA_USERINFO)) {
        extra = ui + q2a_strlen(ui) + 1;
        if (q2a_strlen(extra) == 0) {
            Info_SetValueForKey(ui, "rejmsg", "Error: wonky userinfo.");
            return false;
        }
        Q_snprintf(merged, sizeof(merged), "%s%s", ui, extra);
        userinfo = merged;
    } else {
        userinfo = ui;
    }

    // q2pro's dummy MVD client has a minimal, fixed userinfo (no rate, etc)
    // and can't follow a reconnect, so it skips those checks below.
    mvddummy = IsMVDDummy(ui, extra);

    profile_start(1);

    // always clear out just in case there isn't any clients (therefore runframe doesn't get called)
    expireReconnectEntries();

    // The slot's VPN request state is about to be zeroed, so drop
    // any lookup a previous occupant left running first.
    vpnCancelLookup(client);
    q2a_memset(&proxyinfo[client], 0, sizeof(proxyinfo_t));
    proxyinfo[client].ent = ent;
    proxyinfo[client].enteredgame = ltime;
    proxyinfo[client].userinfo.changed_start = ltime;
    proxyinfo[client].mvddummy = mvddummy;

    if (FEATURE_SUPPORTED(GMF_EXTRA_USERINFO)) {
        proxyinfo[client].challenge = q2a_atoi(Info_ValueForKey(userinfo, "challenge"));
        proxyinfo[client].protocol_major = q2a_atoi(Info_ValueForKey(userinfo, "major"));
        proxyinfo[client].protocol_minor = q2a_atoi(Info_ValueForKey(userinfo, "minor"));
        proxyinfo[client].mtu = q2a_atoi(Info_ValueForKey(userinfo, "packetlen"));
        proxyinfo[client].qport = q2a_atoi(Info_ValueForKey(userinfo, "qport"));
        proxyinfo[client].zlib = q2a_strcmp(Info_ValueForKey(userinfo, "zlib"), "1") == 0;
    }

    ret = 1;

    if (client < maxclients->value) {
        if (UpdateInternalClientInfo(client, ent, userinfo, &userInfoOverflow)) {
            Q_snprintf(buffer, sizeof(buffer), zbotuserdisplay, NAME(client));
            currentBanMsg = buffer;
            logEvent(LT_BAN, client, ent, currentBanMsg, 0, 0.0, true);

            if (!banOnConnect) {
                // ret = 0;
                Info_SetValueForKey(ui, "rejmsg", "rejected: proxy/bot signature found");
                return false;
            } else {
                proxyinfo[client].clientcommand |= CCMD_BANNED;
                q2a_strncpy(proxyinfo[client].buffer, currentBanMsg, sizeof(proxyinfo[client].buffer)-1);
            }
        }
    }

    if (!Info_Validate(userinfo)) {
        Info_SetValueForKey(ui, "rejmsg", "rejected: invalid client detected");
        return false;
    }

    // ensure required keys are present and have values
    char *val;
    for (int i = 0; !mvddummy && required_ui_keys[i] != NULL; i++) {
        val = Info_ValueForKey(userinfo, required_ui_keys[i]);
        if (val[0] == 0) {
            Q_printf("%s: required userinfo variable missing: %s\n", IP(client), required_ui_keys[i]);
            Info_SetValueForKey(ui, "rejmsg", "rejected: userinfo missing required value");
            return false;
        }
    }

    Q_strlcpy(proxyinfo[client].userinfo.raw, userinfo, sizeof(proxyinfo[client].userinfo.raw));
    q2a_strncpy(NAME(client), Info_ValueForKey(userinfo, "name"), sizeof(NAME(client)) - 1);

    skinname = Info_ValueForKey(userinfo, "skin");
    if (q2a_strlen(skinname) > MAX_SKIN_CHARS) {
        Q_printf("%s: skin name overflow \"%s\" (IP = %s)\n", NAME(client), skinname, IP(client));
        raiseSignal(client, SIGNAL_SKIN_OVERFLOW);
        Info_SetValueForKey(ui, "skin", "female/jezebel");
        q2a_strcpy(skinname, "female/jezebel");
    }

    q2a_strncpy(proxyinfo[client].userinfo.skin, skinname, sizeof(proxyinfo[client].userinfo.skin) - 1);
    Q_strlcpy(proxyinfo[client].userinfo.raw, userinfo, sizeof(proxyinfo[client].userinfo.raw));

    checkMVDImposter(client, userinfo);

    // Counted ahead of the lockdown/IP/ban checks below so a banned player
    // hammering the server with reconnects is caught too.
    if (!mvddummy && checkConnectFlood(client, isExpectedReconnect(client, userinfo))) {
        Info_SetValueForKey(ui, "rejmsg", connectFloodProtectMsg);
        return false;
    }

    if (lockDownServer && checkReconnectList(NAME(client))) {
        currentBanMsg = lockoutmsg;
        logEvent(LT_BAN, client, ent, currentBanMsg, 0, 0.0, true);
        if (banOnConnect) {
            // ret = 0;
            Info_SetValueForKey(ui, "rejmsg", va("rejected: %s", currentBanMsg));
            return false;
        } else {
            proxyinfo[client].clientcommand |= CCMD_BANNED;
            q2a_strncpy(proxyinfo[client].buffer, currentBanMsg, sizeof(proxyinfo[client].buffer)-1);
        }
    } else if (checkClientIpAddress && !HASIP(client)) {
        logEvent(LT_INVALIDIP, client, ent, userinfo, 0, 0.0, true);
        if (banOnConnect) {
            // ret = 0;
            Info_SetValueForKey(ui, "rejmsg", "rejected: invalid IP address");
            return false;
        } else {
            proxyinfo[client].clientcommand |= CCMD_BANNED;
            Q_snprintf(proxyinfo[client].buffer, sizeof(proxyinfo[client].buffer), "Client doesn't have a valid IP address");
        }
    } else if (checkIfBanned(ent, client)) {
        logEvent(LT_BAN, client, ent, currentBanMsg, 0, 0.0, true);
        if (banOnConnect) {
            // ret = 0;
            Info_SetValueForKey(ui, "rejmsg", va("banned: %s", currentBanMsg));
            return false;
        } else {
            proxyinfo[client].clientcommand |= CCMD_BANNED;
            q2a_strncpy(proxyinfo[client].buffer, currentBanMsg, sizeof(proxyinfo[client].buffer)-1);
        }
    } else if (ret && !(proxyinfo[client].clientcommand & CCMD_BANNED)) {
        bool doConnect = true;

        // is reconnect_address set?
        if (!isBlank(reconnect_address) && !mvddummy) {
            char *ip = FindIpAddressInUserInfo(userinfo, 0);
            int i;

            if (*ip == 0) {
                // force a reconnect and exit...
                doConnect = false;
                proxyinfo[client].clientcommand |= CCMD_RECONNECT;
            } else {
                // check to see if they are in the reconnect list?
                for (i = 0; i < maxReconnectList; i++) {
                    if (reconnectEntryMatches(&reconnectlist[i], client, userinfo)) {
                        // found a match...
                        break;
                    } else if (q2a_strcmp(reconnectlist[i].ip, IP(client)) == 0) {
                        // Same address but not a match: remove it, which
                        // stops proxies from reconnecting, and continue
                        // with connect. The address's retry count is kept,
                        // so a client stuck in a reconnect loop is still
                        // cut off after enough attempts.
                        removeReconnectEntry(i, true);
                        i--;
                    }
                }

                if (i < maxReconnectList) {
                    // the reconnect we asked for, remove it and continue with connect
                    removeReconnectEntry(i, false);
                } else {
                    // force a reconnect and exit...

                    doConnect = false;
                    proxyinfo[client].clientcommand |= CCMD_RECONNECT;
                }
            }
        }

        if (doConnect) {
            profile_start(2);
            // When q2admin requested the extra userinfo feature on the mod's
            // behalf, hand the mod the merged string so a mod with no
            // knowledge of the feature reads the extra keys like any other.
            // A mod that asked for the feature itself expects the engine's
            // two-segment string, with the extra keys after the NUL, so it
            // gets that untouched (merged has nothing after its NUL, which
            // such a mod rejects, eg OpenTDM's "invalid userinfo.").
            char *modinfo = userinfoProxyActive ? userinfo : ui;
            ret = ge_mod->ClientConnect(ent, modinfo);
            profile_stop(2, "mod->ClientConnect", client, ent);

            // A rejecting mod reports why by setting "rejmsg" on the userinfo
            // it was handed, and the engine reads that back out of its own
            // buffer. Those are different buffers here, so carry it across or
            // the player is dropped with no reason given.
            if (!ret && modinfo != ui) {
                Info_SetValueForKey(ui, "rejmsg", Info_ValueForKey(modinfo, "rejmsg"));
            }
            G_MergeEdicts();
        }
    }

    if (whois_active) {
        whoisGetID(client, ent);
        whoisUpdateSeen(client, ent);
    }

    // the MVD dummy's loopback address isn't worth an API lookup
    if (vpn_enable && !mvddummy) {
        vpnLookupStatus(ent);
    }

    if (ret) {
        logEvent(LT_CLIENTCONNECT, client, ent, userinfo, 0, 0.0, true);

        if (userInfoOverflow) {
            Q_printf("%s: WARNING: userinfo overflowed (%s)\n", NAME(client), IP(client));
            proxyinfo[client].clientcommand |= CCMD_CLIENTOVERFLOWED;
        }
    }

    profile_stop(1, "q2admin->ClientConnect", client, ent);
    return ret;
}

/**
 * Detects a player renaming mid-game (via the "name" userinfo key) and
 * handles everything that should happen as a result: clearing ratbot name
 * detection when the change matches the expected test string, enforcing
 * name-change flood protection, logging/announcing the change, and
 * re-running the ban check against the new name in case it matches a
 * name-based ban (reverting the name and kicking/re-prompting if so).
 *
 * Returns false if the userinfo change should NOT be passed on to the
 * underlying game mod (flood-silenced or still within a flood window),
 * true otherwise.
 *
 * Called from ClientUserinfoChanged()
 */
bool checkForNameChange(int client, edict_t *ent, char *userinfo) {
    char *s = Info_ValueForKey(userinfo, "name");
    char oldname[sizeof(NAME(client))];
    char newname[sizeof(NAME(client))];

    q2a_strncpy(newname, s, sizeof(newname) - 1);
    newname[sizeof(newname) - 1] = 0;

    if (NAME(client)[0] == 0) {
        Q_snprintf(NAME(client), sizeof(NAME(client)), "%s", newname);
    } else if (q2a_strcmp(NAME(client), newname) != 0) {
        // check if ratbot detect?
        if (q2a_strcmp(newname, RATBOT_CHANGENAMETEST) == 0) {
            removeClientCommand(client, QCMD_TESTRATBOT4);
            proxyinfo[client].clientcommand &= ~CCMD_RATBOTDETECTNAME;
            proxyinfo[client].clientcommand |= CCMD_RBOTCLEAR;
            return false;
        }

        // check for flooding..
        if (nameChangeFloodProtect) {
            if (proxyinfo[client].clientcommand & CCMD_NCSILENCE) {
                if (proxyinfo[client].userinfo.namechangetimeout < ltime) {
                    proxyinfo[client].clientcommand &= ~CCMD_NCSILENCE;
                } else {
                    int secleft = (int) (proxyinfo[client].userinfo.namechangetimeout - ltime) + 1;
                    addCmdQueue(client, QCMD_CHANGENAME, 0, 0, 0);
                    cprintf_internal(ent, PRINT_HIGH, "%d seconds of name change silence left.\n", secleft);
                    return false;
                }
            }
        }

        Q_snprintf(oldname, sizeof(oldname), "%s", NAME(client));
        Q_snprintf(NAME(client), sizeof(NAME(client)), "%s", newname);

        if (whois_active) {
            if (proxyinfo[client].userid == -1) {
                whoisAddUser(client, ent);
            }
            whoisNewName(client, ent);
        }

        if (checkIfBanned(ent, client)) {
            logEvent(LT_BAN, client, ent, currentBanMsg, 0, 0.0, true);
            Q_snprintf(NAME(client), sizeof(NAME(client)), "%s", oldname);
            cprintf_internal(ent, PRINT_HIGH, "%s\n", currentBanMsg);
            if (kickOnNameChange) {
                logEvent(LT_INTERNALWARN, client, ent, "name change when not allowed", 0, 0.0, true);
                addCmdQueue(client, QCMD_DISCONNECT, 1, 0, currentBanMsg);
            } else {
                addCmdQueue(client, QCMD_CHANGENAME, 0, 0, 0);
            }
        } else {
            logEvent(LT_NAMECHANGE, client, ent, oldname, 0, 0.0, false);

            if (displaynamechange) {
                gi.bprintf(PRINT_HIGH, "%s changed name to %s\n", oldname, NAME(client));
            }

            if (nameChangeFloodProtect) {
                if (proxyinfo[client].userinfo.namechangetimeout < ltime) {
                    proxyinfo[client].userinfo.namechangetimeout = ltime + nameChangeFloodProtectSec;
                    proxyinfo[client].userinfo.namechangecount = 0;
                } else {
                    if (proxyinfo[client].userinfo.namechangecount >= nameChangeFloodProtectNum) {
                        Q_snprintf(buffer, sizeof(buffer), nameChangeFloodProtectMsg, NAME(client));
                        gi.bprintf(PRINT_HIGH, "%s\n", buffer);

                        if (nameChangeFloodProtectSilence == 0) {
                            logEvent(LT_INTERNALWARN, client, ent, "changed name too many times", 0, 0.0, true);
                            addCmdQueue(client, QCMD_DISCONNECT, 0, 0, nameChangeFloodProtectMsg);
                        } else {
                            proxyinfo[client].userinfo.namechangetimeout = ltime + nameChangeFloodProtectSilence;
                            proxyinfo[client].clientcommand |= CCMD_NCSILENCE;
                        }
                        return false;
                    }
                    proxyinfo[client].userinfo.namechangecount++;
                }
            }
        }
    }
    return true;
}

/**
 * Detects a player changing skins mid-game (via the "skin" userinfo key)
 * and handles everything that should happen as a result: enforcing
 * skin-change flood protection, logging the change, and rejecting an
 * oversized skin name outright since long skin strings have historically
 * been used to crash vulnerable clients/servers.
 *
 * Returns false if the userinfo change should NOT be passed on to the
 * underlying game mod (flood-silenced, still within a flood window, or
 * the oversized-skin kick), true otherwise.
 *
 * Called from ClientUserinfoChanged()
 */
bool checkForSkinChange(int client, edict_t *ent, char *userinfo) {
    char *s = Info_ValueForKey(userinfo, "skin");
    char oldskin[sizeof(proxyinfo[client].userinfo.skin)];
    char newskin[sizeof(proxyinfo[client].userinfo.skin)];
    char *skinname;

    q2a_strncpy(newskin, s, sizeof(newskin) - 1);
    newskin[sizeof(newskin) - 1] = 0;

    if (proxyinfo[client].userinfo.skin[0] == 0) {
        Q_snprintf(proxyinfo[client].userinfo.skin, sizeof(proxyinfo[client].userinfo.skin), "%s", newskin);
    } else if (q2a_strcmp(proxyinfo[client].userinfo.skin, newskin) != 0) {
        // check for flooding..
        if (skinChangeFloodProtect) {
            if (proxyinfo[client].clientcommand & CCMD_SCSILENCE) {
                if (proxyinfo[client].userinfo.skinchangetimeout < ltime) {
                    proxyinfo[client].clientcommand &= ~CCMD_SCSILENCE;
                } else {
                    int secleft = (int) (proxyinfo[client].userinfo.skinchangetimeout - ltime) + 1;
                    addCmdQueue(client, QCMD_CHANGESKIN, 0, 0, 0);
                    cprintf_internal(ent, PRINT_HIGH, "%d seconds of skin change silence left.\n", secleft);
                    return false;
                }
            }
        }

        Q_snprintf(oldskin, sizeof(oldskin), "%s", proxyinfo[client].userinfo.skin);
        Q_snprintf(proxyinfo[client].userinfo.skin, sizeof(proxyinfo[client].userinfo.skin), "%s", newskin);

        logEvent(LT_SKINCHANGE, client, ent, oldskin, 0, 0.0, false);

        if (skinChangeFloodProtect) {
            if (proxyinfo[client].userinfo.skinchangetimeout < ltime) {
                proxyinfo[client].userinfo.skinchangetimeout = ltime + skinChangeFloodProtectSec;
                proxyinfo[client].userinfo.skinchangecount = 0;
            } else {
                if (proxyinfo[client].userinfo.skinchangecount >= skinChangeFloodProtectNum) {
                    Q_snprintf(buffer, sizeof(buffer), skinChangeFloodProtectMsg, NAME(client));
                    gi.bprintf(PRINT_HIGH, "%s\n", buffer);

                    if (skinChangeFloodProtectSilence == 0) {
                        logEvent(LT_INTERNALWARN, client, ent, "changed skin too many times", 0, 0.0, true);
                        addCmdQueue(client, QCMD_DISCONNECT, 0, 0, skinChangeFloodProtectMsg);
                    } else {
                        proxyinfo[client].userinfo.skinchangetimeout = ltime + skinChangeFloodProtectSilence;
                        proxyinfo[client].clientcommand |= CCMD_SCSILENCE;
                    }
                    return false;
                }
                proxyinfo[client].userinfo.skinchangecount++;
            }
        }
    }

    skinname = Info_ValueForKey(userinfo, "skin");
    if (strlen(skinname) > MAX_SKIN_CHARS) {
        Q_printf("%s: skin name overflow \"%s\" (IP = %s)\n", NAME(client), skinname, IP(client));
        raiseSignal(client, SIGNAL_SKIN_OVERFLOW);
        Info_SetValueForKey(userinfo, "skin", "female/jezebel");
    }
    return true;
}

/**
 * q2admin's intercept of the engine's ClientUserinfoChanged callback, fired
 * any time a client's userinfo string changes (name, skin, rate, hand,
 * cl_maxfps, cl_pitchspeed, timescale, etc). Since this covers most of the
 * settings a cheat client would tamper with to gain an advantage or evade
 * detection, this is where q2admin inspects and enforces policy on each of
 * those fields before optionally forwarding the change to the real game
 * mod:
 *
 *  - logs the change and kicks on a known cheat-client signature string
 *  - flood-protects against excessive userinfo changes (with an exemption
 *    for cl_maxfps, since jump mods toggle it legitimately)
 *  - delegates name/skin changes to checkForNameChange()/checkForSkinChange(),
 *    whose results (plus any pending ban check) decide whether the change
 *    is passed on to the underlying mod at all
 *  - clips rate to the configured min/max
 *  - detects and corrects/kicks over timescale, cl_maxfps, cl_pitchspeed
 *    and cl_anglespeedkey tampering, each a known way to speed up
 *    movement/turning or otherwise cheat
 *
 * Finally stores the raw userinfo string for the next comparison and
 * reports the update to the cloud admin service.
 */
void ClientUserinfoChanged(edict_t *ent, char *userinfo) {
    int client;
    bool passon;
    char tmptext[128];
    char *cl_max_temp;
    char *cl_max_curr;
    char *timescale_temp;
    int temp;

    profile_init(1);
    profile_init(2);

    if (!dllloaded) {
        return;
    }

    if (runmode == 0) {
        ge_mod->ClientUserinfoChanged(ent, userinfo);
        G_MergeEdicts();
        return;
    }

    profile_start(1);

    client = getEntOffset(ent) - 1;

    // Every time fov changes (zooming) this function is called which can spam
    // the logs with these msgs
    logEvent(LT_CLIENTUSERINFO, client, ent, userinfo, 0, 0.0, false);

    checkMVDImposter(client, userinfo);

    // zgh_frk check
    if (stringContains(userinfo, "\\skon\\")) {
        raiseSignal(client, SIGNAL_ZBOT_DETECTED);
        logEvent(LT_ZBOT, client, ent, userinfo, ZR_USERINFO_SKON, 0.0, true);
    }

    // Don't count excessive cl_maxfps changes as flooding if fpsfloodexempt is true.
    // Changing FPS frequently is normal behavior for jumpmod
    cl_max_temp = Info_ValueForKey(userinfo, "cl_maxfps");
    cl_max_curr = Info_ValueForKey(proxyinfo[client].userinfo.raw, "cl_maxfps");
    if (!fpsFloodExempt && Q_stricmp(cl_max_temp, cl_max_curr) != 0) {
        proxyinfo[client].userinfo.changed_count++;
    }

    if (proxyinfo[client].userinfo.changed_count > UserinfoChangeCount) {
        temp = ltime - proxyinfo[client].userinfo.changed_start;
        if (temp < UserinfoChangeTime) {
            gi.bprintf(PRINT_HIGH, "%s tried to flood the server (2)\n", NAME(client));
            Q_snprintf(tmptext, sizeof(tmptext), "kick %d\n", client);
            gi.AddCommandString(tmptext);
        } else {
            // enough time passed, reset count
            proxyinfo[client].userinfo.changed_count = 0;
            proxyinfo[client].userinfo.changed_start = ltime;
        }
    }

    passon = checkForNameChange(client, ent, userinfo);
    if (!checkForSkinChange(client, ent, userinfo)) {
        passon = false;
    }

    if (passon && !(proxyinfo[client].clientcommand & BANCHECK)) {
        profile_start(2);
        ge_mod->ClientUserinfoChanged(ent, userinfo);
        profile_stop(2, "mod->ClientUserinfoChanged", client, ent);

        G_MergeEdicts();
    }

    proxyinfo[client].userinfo.rate = q2a_atoi(Info_ValueForKey(userinfo, "rate"));

    if (maxrateallowed && proxyinfo[client].userinfo.rate > maxrateallowed) {
        addCmdQueue(client, QCMD_CLIPTOMAXRATE, 0, 0, 0);
    }

    if (minrateallowed && proxyinfo[client].userinfo.rate < minrateallowed) {
        addCmdQueue(client, QCMD_CLIPTOMINRATE, 0, 0, 0);
    }

    timescale_temp = Info_ValueForKey(userinfo, "timescale");

    if (strlen(timescale_temp)) {
        //if timescale has length, then its set
        proxyinfo[client].timescale = atoi(timescale_temp);

        //my check here, if timescale = 0 and it has length we will NOT allow
        if (proxyinfo[client].timescale == 0) {
            if (displayzbotuser) {
                gi.bprintf(PRINT_HIGH, "%s%s\n", timescaleuserdisplay, NAME(client));
            }
            if (proxyinfo[client].inuse) {
                cprintf_internal(ent, PRINT_HIGH, PRV_KICK_MSG, NAME(client));
            }

            logEvent(LT_INTERNALWARN, client, ent, "cl_timescale set to 0", 0, 0.0, true);
            addCmdQueue(client, QCMD_DISCONNECT, 1, 0, timescaleuserdisplay);
        } else {
            if (timescaledetect) {
                if (proxyinfo[client].timescale != 1) {
                    //if its not 1, make it so
                    addCmdQueue(client, QCMD_SETTIMESCALE, 0, 0, 0);
                }
            }
        }
    } else {
        //if not, we need to do initial check
        proxyinfo[client].timescale = 0;
        if (timescaledetect) {
            addCmdQueue(client, QCMD_SETUPTIMESCALE, 0, 0, 0);
        }
    }

    cl_max_temp = Info_ValueForKey(userinfo, "cl_maxfps");

    if (strlen(cl_max_temp)) {
        //if cl_maxfps has length, then its set
        proxyinfo[client].userinfo.maxfps = atoi(cl_max_temp);

        //my check here, if maxfps = 0 and it has length we will NOT allow
        if (proxyinfo[client].userinfo.maxfps == 0) {
            // Pass the name as an argument rather than formatting it into
            // the format string: a player called "%s%s%s" would otherwise
            // make bprintf read arguments that were never passed. The va()
            // below is fine, that string is the kick reason, not a format.
            gi.bprintf(PRINT_HIGH, PRV_KICK_MSG, NAME(client));
            logEvent(LT_INTERNALWARN, client, ent, "cl_maxfps set to 0", 0, 0.0, true);
            addCmdQueue(client, QCMD_DISCONNECT, 1, 0, va(PRV_KICK_MSG, NAME(client)));
        } else {
            if (maxfpsallowed) {
                if (proxyinfo[client].userinfo.maxfps > maxfpsallowed) {
                    addCmdQueue(client, QCMD_SETMAXFPS, 0, 0, 0);
                }
            }
        }
    } else {
        //if not, we need to do initial check
        proxyinfo[client].userinfo.maxfps = 0;
        if (maxfpsallowed) {
            addCmdQueue(client, QCMD_SETUPMAXFPS, 0, 0, 0);
        }
    }

    if (minfpsallowed) {
        if (proxyinfo[client].userinfo.maxfps == 0) {
            addCmdQueue(client, QCMD_SETUPMAXFPS, 0, 0, 0);
        } else if (proxyinfo[client].userinfo.maxfps < minfpsallowed) {
            addCmdQueue(client, QCMD_SETMINFPS, 0, 0, 0);
        }
    }


    if (cl_pitchspeed_enable) {
        int newps = q2a_atoi(Info_ValueForKey(userinfo, "cl_pitchspeed"));

        if (newps == 0) {
            addCmdQueue(client, QCMD_SETUPCL_PITCHSPEED, 0, 0, 0);
        } else if (proxyinfo[client].userinfo.cl_pitchspeed == 0) {
            proxyinfo[client].userinfo.cl_pitchspeed = newps;
        } else {
            proxyinfo[client].userinfo.cl_pitchspeed = newps;

            // ingore changes to 150 because action quake2 generates them itself...

            if (proxyinfo[client].userinfo.cl_pitchspeed != 150) {
                logEvent(LT_ZBOT, client, ent, NULL, ZR_PITCHSPEED, 0.0, true);

                if (cl_pitchspeed_display) {
                    gi.bprintf(PRINT_HIGH, "%s changed cl_pitchspeed to %d\n", NAME(client), newps);
                }

                if (cl_pitchspeed_kick) {
                    cprintf_internal(ent, PRINT_HIGH, "%s\n", cl_pitchspeed_kickmsg);

                    logEvent(LT_INTERNALWARN, client, ent, "changed cl_pitchspeed", 0, 0.0, true);
                    addCmdQueue(client, QCMD_DISCONNECT, 1, 0, cl_pitchspeed_kickmsg);
                }
            }
        }
    }

    if (cl_anglespeedkey_enable) {
        float newas = q2a_atof(Info_ValueForKey(userinfo, "cl_anglespeedkey"));

        if (newas == 0.0) {
            addCmdQueue(client, QCMD_SETUPCL_ANGLESPEEDKEY, 0, 0, 0);
        } else if (proxyinfo[client].userinfo.cl_anglespeedkey == 0.0) {
            proxyinfo[client].userinfo.cl_anglespeedkey = newas;
        } else {
            proxyinfo[client].userinfo.cl_anglespeedkey = newas;

            // ingore changes to 1.5 because action quake2 generates them itself...

            if (proxyinfo[client].userinfo.cl_anglespeedkey != 1.5) {
                logEvent(LT_ZBOT, client, ent, NULL, ZR_ANGLESPEEDKEY, 0.0, true);

                if (cl_anglespeedkey_display) {
                    gi.bprintf(PRINT_HIGH, "%s changed cl_anglespeedkey to %g\n", NAME(client), newas);
                }

                if (cl_anglespeedkey_kick) {
                    cprintf_internal(ent, PRINT_HIGH, "%s\n", cl_anglespeedkey_kickmsg);

                    logEvent(LT_INTERNALWARN, client, ent, "changed cl_anglespeedkey", 0, 0.0, true);
                    addCmdQueue(client, QCMD_DISCONNECT, 1, 0, cl_anglespeedkey_kickmsg);
                }
            }
        }
    }

    // The engine only puts "ip" in the userinfo it passes to ClientConnect(),
    // not in later changes, so carry it over. Without it, CloudAdmin loses
    // the player's address the next time it gets the player list.
    char ip[MAX_INFO_KEY];
    Q_strlcpy(ip, Info_ValueForKey(proxyinfo[client].userinfo.raw, "ip"), sizeof(ip));
    q2a_strncpy(proxyinfo[client].userinfo.raw, userinfo, sizeof(proxyinfo[client].userinfo.raw)-1);
    if (ip[0] && !Info_ValueForKey(proxyinfo[client].userinfo.raw, "ip")[0]) {
        Info_SetValueForKey(proxyinfo[client].userinfo.raw, "ip", ip);
    }

    proxyinfo[client].next_report = 0;

    cloudPlayerUpdate(client, proxyinfo[client].userinfo.raw);
    
    profile_stop(1, "q2admin->ClientUserinfoChanged", client, ent);
}

/**
 * q2admin's intercept of the engine's ClientDisconnect callback, fired
 * whenever a client leaves - quitting, timing out, getting kicked, or
 * moving to a new level in a way that drops them. This is the
 * counterpart to ClientBegin()/ClientConnect(): where those (re)arm a
 * client's per-connection proxyinfo state, this is where it all gets torn
 * back down so the slot is a clean slate for whoever connects next -
 * admin/bypass levels, queued proxy commands, VPN results,
 * address, userinfo, msec tracking, ban usage count, and any open
 * !stuff file handle.
 *
 * If the server is currently locked down (lockDownServer), this also
 * records the disconnecting player's name into reconnectproxyinfo so
 * checkReconnectList() can let them straight back in despite the
 * lockdown when they reconnect, rather than treating them as a new,
 * unwelcome connection.
 *
 * The real game mod's ClientDisconnect (and the lockdown reconnect
 * recording above) are both skipped while the client is still pending a
 * ban check (BANCHECK), since in that state the mod was never told about
 * this client in the first place.
 *
 * ent: the disconnecting client's edict; its client index is derived
 *      internally via getEntOffset().
 *
 * Called by the engine itself (via the exported game API) any time a
 * client disconnects.
 */
void ClientDisconnect(edict_t *ent) {
    int client;

    profile_init(1);
    profile_init(2);

    if (!dllloaded) {
        return;
    }

    if (runmode == 0) {
        ge_mod->ClientDisconnect(ent);
        G_MergeEdicts();
        return;
    }

    profile_start(1);

    client = getEntOffset(ent) - 1;

    if (client >= maxclients->value) {
        return;
    }

    cloudPlayerDisconnect(ent);

    // A lookup that finishes after this point would land on whoever takes
    // the slot next.
    vpnCancelLookup(client);

    if (!(proxyinfo[client].clientcommand & BANCHECK)) {
        profile_start(2);
        ge_mod->ClientDisconnect(ent);
        profile_stop(2, "mod->ClientDisconnect", client, ent);

        G_MergeEdicts();

        // setup the reconnect info if required.
        if (lockDownServer) {
            unsigned int i;

            for (i = 0; i < maxclients->value; i++) {
                if (!reconnectproxyinfo[i].inuse) {
                    Q_snprintf(reconnectproxyinfo[i].name, sizeof(reconnectproxyinfo[i].name), "%s", NAME(client));
                    reconnectproxyinfo[i].inuse = true;
                    break;
                }
            }
        }
    }

    logEvent(LT_CLIENTDISCONNECT, client, ent, NULL, 0, 0.0, false);

    if (proxyinfo[client].baninfo) {
        if (proxyinfo[client].baninfo->numberofconnects) {
            proxyinfo[client].baninfo->numberofconnects--;
        }
        proxyinfo[client].baninfo = NULL;
    }

    if (proxyinfo[client].stuffFile) {
        fclose(proxyinfo[client].stuffFile);
    }

    proxyinfo[client].inuse = 0;
    proxyinfo[client].admin = 0;
    proxyinfo[client].retries = 0;
    proxyinfo[client].rbotretries = 0;
    proxyinfo[client].clientcommand = 0;
    proxyinfo[client].charindex = 0;
    NAME(client)[0] = 0;
    proxyinfo[client].stuffFile = 0;
    proxyinfo[client].impulsesgenerated = 0;
    proxyinfo[client].floodinfo.chatFloodProtect = false;
    proxyinfo[client].votescast = 0;
    proxyinfo[client].votetimeout = 0;
    proxyinfo[client].checked_hacked_exe = 0;
    removeClientCommands(client);

    proxyinfo[client].pcmd_noreply_count = 0;
    proxyinfo[client].pmod_noreply_count = 0;
    proxyinfo[client].private_command = 0;
    proxyinfo[client].pmod = 0;
    proxyinfo[client].pver = 0;
    proxyinfo[client].done_server_and_blocklist = 0;
    proxyinfo[client].cmdlist = 0;
    proxyinfo[client].newcmd_timeout = 0;
    proxyinfo[client].cmdlist_timeout = 0;
    proxyinfo[client].pmodver = 0;
    proxyinfo[client].gl_driver_changes = 0;
    proxyinfo[client].gl_driver[0] = 0;
    proxyinfo[client].speedfreeze = 0;
    proxyinfo[client].enteredgame = 0;
    proxyinfo[client].timescale = 0;
    proxyinfo[client].frames_count = 0;
    proxyinfo[client].show_fps = false;
    proxyinfo[client].admin_level = 0;
    proxyinfo[client].bypass_level = 0;
    proxyinfo[client].vid_restart = false;
    proxyinfo[client].version_deadline = 0;
    proxyinfo[client].alias_deadline = 0;
    proxyinfo[client].userid = -1;

    q2a_memset(&proxyinfo[client].vpn, 0, sizeof(vpn_t));
    q2a_memset(&proxyinfo[client].address, 0, sizeof(netadr_t));
    q2a_memset(&proxyinfo[client].msec, 0, sizeof(player_msec_t));
    q2a_memset(&proxyinfo[client].userinfo, 0, sizeof(userinfo_t));

    proxyinfo[client].userinfo.changed_start = ltime;

    profile_stop(1, "q2admin->ClientDisconnect", 0, NULL);
}

/**
 * q2admin's intercept of the engine's ClientBegin callback: fired every
 * time a connected client actually enters the game world, not just once
 * per connection. That includes the initial spawn right after
 * ClientConnect() succeeds, but also every subsequent map change the
 * client rides out without disconnecting.
 *
 * This is the first point a client is fully in-game and able to reliably
 * respond to the stuffPlayer-based probes q2admin relies on, so it's where
 * the per-session anti-cheat/admin bookkeeping in proxyinfo gets
 * (re)armed and the whole battery of connect-time checks gets queued:
 * client version probe, admin/bypass password auth, timescale/checkvar
 * tests, the MOTD, etc. Fields that should only ever be set once per
 * physical connection (not reset on every map change) are guarded behind
 * proxyinfo[client].inuse.
 *
 * If a ban check is still pending, the real game mod's ClientBegin is
 * skipped in favor of just enough entity setup (fov) to keep the ent
 * valid, since the client shouldn't be allowed to actually spawn in
 * until that resolves. Also enforces the same-IP connection limit here,
 * since that's only meaningful once a client is actually in the game.
 */
void ClientBegin(edict_t *ent) {
    int client;
    profile_init(1);
    profile_init(2);

    if (!dllloaded) {
        return;
    }

    if (runmode == 0) {
        ge_mod->ClientBegin(ent);
        G_MergeEdicts();
        return;
    }

    profile_start(1);

    client = getEntOffset(ent) - 1;

    if (!(proxyinfo[client].clientcommand & BANCHECK)) {
        profile_start(2);
        ge_mod->ClientBegin(ent);
        profile_stop(2, "mod->ClientBegin", client, ent);

        G_MergeEdicts();
    } else {
        // setup ent to be valid...
        ent->client->ps.fov = 10;
    }

    if (client >= maxclients->value) {
        profile_stop(1, "q2admin->ClientBegin (client >= maxclients)", client, ent);
        return;
    }

    if (!proxyinfo[client].inuse) {
        proxyinfo[client].admin = 0;
        proxyinfo[client].speedfreeze = 0;
        proxyinfo[client].enteredgame = ltime;
        proxyinfo[client].timescale = 0;
        proxyinfo[client].frames_count = 0;
        proxyinfo[client].show_fps = false;
        proxyinfo[client].admin_level = 0;
        proxyinfo[client].bypass_level = 0;
    }

    proxyinfo[client].userinfo.changed_count = 0;
    proxyinfo[client].userinfo.changed_start = ltime;
    proxyinfo[client].pcmd_noreply_count = 0;
    proxyinfo[client].pmod_noreply_count = 0;
    proxyinfo[client].private_command = 0;
    proxyinfo[client].pmod = 0;
    proxyinfo[client].pver = 0;
    proxyinfo[client].done_server_and_blocklist = 0;
    proxyinfo[client].cmdlist = 0;
    proxyinfo[client].newcmd_timeout = 0;
    proxyinfo[client].cmdlist_timeout = 0;
    proxyinfo[client].pmodver = 0;
    proxyinfo[client].gl_driver_changes = 0;
    proxyinfo[client].gl_driver[0] = 0;
    proxyinfo[client].inuse = 0;
    proxyinfo[client].retries = 0;
    proxyinfo[client].rbotretries = 0;
    proxyinfo[client].charindex = 0;
    proxyinfo[client].teststr[0] = 0;
    proxyinfo[client].impulsesgenerated = 0;
    proxyinfo[client].votescast = 0;
    proxyinfo[client].votetimeout = 0;
    proxyinfo[client].checked_hacked_exe = 0;
    proxyinfo[client].alias_deadline = 0;
    proxyinfo[client].version_deadline = 0;
    proxyinfo[client].timescale_deadline = 0;

    q2a_memset(&proxyinfo[client].chat_stats, 0, sizeof(chatstats_t));
    q2a_memset(&proxyinfo[client].msec, 0, sizeof(player_msec_t));
    q2a_memset(&proxyinfo[client].checkvar_deadline, 0, sizeof(float) * CHECKVAR_MAX);
    q2a_memset(&proxyinfo[client].hack, 0, sizeof(hack_t));

    if (ip_limit > 0 && !proxyinfo[client].mvddummy) {
        int sameaddr = 1;
        for (int i = 0; i < (int)maxclients->value; i++) {
            if (!proxyinfo[i].inuse || i == client) {
                continue;
            }
            if (net_addressesMatch(&proxyinfo[i].address, &proxyinfo[client].address)) {
                sameaddr++;
            }
        }
        if (sameaddr > ip_limit) {
            Q_snprintf(buffer, sizeof(buffer), "Too many connections from the same IP address\n");
            cprintf_internal(ent, PRINT_HIGH, "%s", buffer);
            logEvent(LT_INTERNALWARN, client, ent, "over the connection limit for one IP address", 0, 0.0, true);
            addCmdQueue(client, QCMD_DISCONNECT, 1, 0, buffer);
        }
    }

    if (num_bypasses) {
        addCmdQueue(client, QCMD_SPAMBYPASS, 60 + (10 * random()), 0, 0);
    }

    if (proxyinfo[client].clientcommand & CCMD_RECONNECT) {
        addCmdQueue(client, QCMD_RECONNECT, 1, 0, NULL);
    } else if (proxyinfo[client].clientcommand & CCMD_BANNED) {
        cprintf_internal(ent, PRINT_HIGH, "\n*****\n%s\n*****\n\n", proxyinfo[client].buffer);
        logEvent(LT_INTERNALWARN, client, ent, "flagged as banned (CCMD_BANNED)", 0, 0.0, true);
        addCmdQueue(client, QCMD_DISCONNECT, 1, 0, proxyinfo[client].buffer);
    } else if (proxyinfo[client].clientcommand & CCMD_KICKED) {
        logEvent(LT_INTERNALWARN, client, ent, "flagged to be kicked (CCMD_KICKED)", 0, 0.0, true);
        addCmdQueue(client, QCMD_DISCONNECT, 1, 0, "Kicked.");
    } else if (proxyinfo[client].mvddummy) {
        // Q2Pro's MVD dummy is created by the server itself and, by default
        // (sv_mvd_allow_stufftext 0), ignores stuffed text entirely, so it
        // can never answer a probe. Every missed deadline would raise a
        // signal until the recording client got removed, and the startup
        // handshake would repeat forever. Mark it in use, as the handshake
        // would have, and skip the probes.
        proxyinfo[client].inuse = 1;
    } else {
        addCmdQueue(client, QCMD_STARTUP, 0, 0, 0);
        addCmdQueue(client, QCMD_CLIENTVERSION, 0, 0, 0);

        if (adminpassword[0] && !proxyinfo[client].admin) {
            addCmdQueue(client, QCMD_AUTHADMINPASS, 0, 0, 0);
        }
        if (num_admins && !proxyinfo[client].admin_level) {
            addCmdQueue(client, QCMD_AUTHADMIN, 0, 0, 0);
        }
        if (num_bypasses && !proxyinfo[client].bypass_level) {
            addCmdQueue(client, QCMD_AUTHBYPASS, 0, 0, 0);
        }
        if (customClientCmdConnect[0] || customServerCmdConnect[0]) {
            addCmdQueue(client, QCMD_CONNECTCMD, 0, 0, 0);
        }

        if (timescaledetect) {
            addCmdQueue(client, QCMD_TESTTIMESCALE, 0, 0, 0);
        }

        if (proxyinfo[client].clientcommand & CCMD_CLIENTOVERFLOWED) {
            cprintf_internal(ent, PRINT_HIGH, "WARNING: Your userinfo looks to have overflowed. This may cause you problems during gameplay. Restart quake2 to clear your userinfo space.\n");
        }

        if (motdFilename[0]) {
            gi.centerprintf(ent, "%s", motd);
        }

        addCmdQueue(client, QCMD_CHECKVARTESTS, (float) checkvar_poll_time, 0, 0);
    }

    logEvent(LT_CLIENTBEGIN, client, ent, NULL, 0, 0.0, false);
    profile_stop(1, "q2admin->ClientBegin", client, ent);
}

/**
 * q2admin's intercept of the engine's WriteGame callback, called every
 * time a level is exited to persist cross-level game/client state (player
 * inventory, scores, etc - see game.h) to disk, either as part of a
 * normal level change (autosave true) or a manual save game (false).
 *
 * q2admin itself has no persistent state that belongs in a save game, so
 * this is a pure pass-through to the real game mod's WriteGame - it's
 * only intercepted at all so it can apply the same dllloaded/runmode
 * gating and edict bookkeeping (G_MergeEdicts) as every other forwarded
 * callback.
 */
void WriteGame(char *filename, bool autosave) {
    profile_init(1);
    if (!dllloaded) {
        return;
    }
    if (runmode == 0) {
        ge_mod->WriteGame(filename, autosave);
        G_MergeEdicts();
        return;
    }
    profile_start(1);
    ge_mod->WriteGame(filename, autosave);
    G_MergeEdicts();
    profile_stop(1, "q2admin->WriteGame", 0, NULL);
}

/**
 * q2admin's intercept of the engine's ReadGame callback, the counterpart
 * to WriteGame() above - called on a loadgame to restore the persisted
 * cross-level game/client state from disk before any level is loaded.
 *
 * Like WriteGame(), q2admin has no state of its own to restore here, so
 * this just forwards to the real game mod's ReadGame under the usual
 * dllloaded/runmode gating and edict bookkeeping (G_MergeEdicts).
 */
void ReadGame(char *filename) {
    profile_init(1);
    if (!dllloaded) {
        return;
    }
    if (runmode == 0) {
        ge_mod->ReadGame(filename);
        G_MergeEdicts();
        return;
    }
    profile_start(1);
    ge_mod->ReadGame(filename);
    G_MergeEdicts();
    profile_stop(1, "q2admin->ReadGame", 0, NULL);
}

/**
 * q2admin's intercept of the engine's WriteLevel callback, called just
 * before moving to a new level to save the state of the current level
 * (entity states, etc) - the level-scoped counterpart to WriteGame()'s
 * cross-level state above.
 *
 * q2admin has no level state of its own to persist, so this just forwards
 * to the real game mod's WriteLevel under the usual dllloaded/runmode
 * gating and edict bookkeeping (G_MergeEdicts).
 */
void WriteLevel(char *filename) {
    profile_init(1);
    if (!dllloaded) {
        return;
    }
    if (runmode == 0) {
        ge_mod->WriteLevel(filename);
        G_MergeEdicts();
        return;
    }
    profile_start(1);
    ge_mod->WriteLevel(filename);
    G_MergeEdicts();
    profile_stop(1, "q2admin->WriteLevel", 0, NULL);
}

/**
 * q2admin's intercept of the engine's ReadLevel callback, the counterpart
 * to WriteLevel() above - called after the new map's default state has
 * already been loaded via SpawnEntities, to fill back in the saved level
 * state written by WriteLevel().
 *
 * Like WriteLevel(), q2admin has nothing of its own to restore here, so
 * this just forwards to the real game mod's ReadLevel under the usual
 * dllloaded/runmode gating and edict bookkeeping (G_MergeEdicts).
 */
void ReadLevel(char *filename) {
    profile_init(1);
    if (!dllloaded) {
        return;
    }
    if (runmode == 0) {
        ge_mod->ReadLevel(filename);
        G_MergeEdicts();
        return;
    }
    profile_start(1);
    ge_mod->ReadLevel(filename);
    G_MergeEdicts();
    profile_stop(1, "q2admin->ReadLevel", 0, NULL);
}

/**
 * Build a string of what's included in a feature bitmask
 */
char *featuresToString(int f) {
    static char out[256];

    q2a_memset(&out, 0, sizeof(out));
    if (f & GMF_CLIENTNUM) {
        q2a_strcat(out, va("proper clientnum, "));
    }
    if (f & GMF_PROPERINUSE) {
        q2a_strcat(out, va("proper inuse, "));
    }
    if (f & GMF_MVDSPEC) {
        q2a_strcat(out, va("MVD client aware, "));
    }
    if (f & GMF_WANT_ALL_DISCONNECTS) {
        q2a_strcat(out, va("proper disconnects, "));
    }
    if (f & GMF_ENHANCED_SAVEGAMES) {
        q2a_strcat(out, va("enhanced saves, "));
    }
    if (f & GMF_VARIABLE_FPS) {
        q2a_strcat(out, va("variable FPS, "));
    }
    if (f & GMF_EXTRA_USERINFO) {
        q2a_strcat(out, va("additional userinfo, "));
    }
    if (f & GMF_IPV6_ADDRESS_AWARE) {
        q2a_strcat(out, va("IPv6, "));
    }
    if (f & GMF_ALLOW_INDEX_OVERFLOW) {
        q2a_strcat(out, va("index overflowing, "));
    }
    if (f & GMF_PROTOCOL_EXTENSIONS) {
        q2a_strcat(out, va("protocol extensions, "));
    }
    out[q2a_strlen(out)-2] = 0; // trim the last ", "
    return out;
}
