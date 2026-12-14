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

#define MAXIMPULSESTOTEST           256
#define WORLDUNITSPERMILE           63000 // assumes ~1 inch per world unit

#define DEFAULTRECONNECTMSG         "Please wait to be reconnected to the server - this is normal for this level of bot protection.\nThe fastest way to do this is not to change any client info e.g. your name or skin."
#define DEFAULTUSERDISPLAY          "%s is using a client side proxy."
#define DEFAULTTSDISPLAY            "%s is using a speed cheat."
#define DEFAULTMODIFIEDCLIENTMSG    "%s is using a modified client."
#define DEFAULTSKINCRASHMSG         "%s tried to crash the server."
#define DEFAULTCL_PITCHSPEED_KICKMSG    "cl_pitchspeed changes not allowed on this server."
#define DEFAULTCL_ANGLESPEEDKEY_KICKMSG "cl_anglespeedkey changes not allowed on this server."

#define ZBOT_START_NL               "q2startxx\n"
#define ZBOT_Q2START                "q2startxx"
#define ZBOT_Q2E                    "q2exx"
#define ZBOT_PLEASE_DISCONNECT       ".please.disconnect.all.bots"
#define ZBOT_TESTSTRING_TEST1_OLD   "q2start"
#define ZBOT_TESTSTRING_TEST2_OLD   "q2e"
#define RATBOT_CHANGENAMETEST       "pwsnskle"
#define BOTDETECT_CHAR1             'F'
#define BOTDETECT_CHAR2             'U'

// In a perfect world the msec available vs used would be 1:1, but small delays
// are introduced here and there. This value is a multiplier for an acceptable
// amount of msec usage over. Q2Pro servers will allocate each client 1800ms of
// time for their moves over a period of 16 server frames (at the default HZ).
#define MSEC_SLOP                   1.125

// The hacktype is the specific reason a client is being disconnected
typedef enum {
    HT_NONE,            // they way it should be
    HT_GENERAL_PROXY,   // something between client and server
    HT_GENERAL_AIMBOT,  // custom aim assist detected
    HT_ZBOT,            // obvious zbot behavior
    HT_RATBOT,          // obvious ratbot behavior
    HT_CUSTOM_CLIENT,   // unknown but misbehaving
    HT_MSEC,            // msec used is anything but 1000/cl_maxfps +/- slop
    HT_TIMESCALE,       // timescale value is anything but 1.0
    HT_ALIAS,           // aliases are not handled properly
    HT_STUFF,           // seemingly doesn't respond to stufftet msgs
    HT_USERINFO,        // client ui missing required values
    HT_UNKNOWN,
} hacktype_t;

// The structure to hold most of the hack-related variables needed per client
typedef struct {
    hacktype_t type;
    bool disconnect;    // should disconnect this client?
    netadr_t addr;      // the address to kick if hack detected
} hack_t;

// What we need to figure out if a player is using some kind of aim assist
typedef struct {
    short angles[2][2]; // pitch and yaw for current and last frame
    int toggle;         // for alternating angles between frames
    int jitter;         // jitter violation count. bot confirmed over threshold
    float jitter_time;  // ltime of first violation
    float jitter_last;  // ltime the pattern most recently matched
    float jitter_counted;   // ltime of the most recent *counted* violation,
                            // which is at most one a second - see checkForAimbot()
} aimbot_t;

// Tracks whether a player's view just snapped onto another player who
// wasn't near their crosshair the frame before, right as they opened fire.
typedef struct {
    short lastangles[2];   // PITCH/YAW view angles from the previous frame
    bool haslast;          // false until lastangles holds a real sample
    bool wasattacking;     // BUTTON_ATTACK state on the previous frame
    float last_snap;       // ltime a snap-fire was last detected, for decay
    int snapcount;         // how many times has this matched? This * weight = score
} aimsnap_t;

// Tracks a player's crosshair error against the nearest visible enemy,
// looking for a streak where it stays implausibly tight while that enemy
// is actually moving across their view - the signature of a smoothed
// silent aim rather than a one-frame snap.
typedef struct {
    int targetnum;             // client currently being tracked tight, -1 if none
    int tight_samples;         // consecutive ClientThink samples error has stayed under track_tight_deg
    float target_motion_accum; // sum of the target's apparent angular movement (deg) during the streak
    vec3_t last_totarget;      // previous sample's eye->target vector, to measure the target's angular speed
    bool has_last_totarget;
    float last_match;          // ltime the tracking signal last matched, for decay
} aimtrack_t;

// Needed for tracking player freezing. When a player is frozen their msec
// value is set to 0.
typedef struct {
    bool frozen;
    float started;    // ltime
    float thaw;       // future ltime to automatically unfreeze
} freeze_t;

// Limits and such for ensuring msec values sent from clients are not abused.
// Instead of checking each second (1000ms) for a violation, extended over a
// larger period of time (a few seconds)
typedef struct {
    int max_allowed;        // Total consumption allowed per timespan
    int min_required;       // To prevent banking time to use in a burst later
    int timespan;           // Seconds
    int max_violations;     // Times max_used excseeded before a signal is raised
} msec_limits_t;

// A collection of msec-related properties associated with each player.
typedef struct {
    int total;              // The msec sum from frames over a period of time
    int previous;           // The value in the previous usercmd_t
    int violations;         // How many times player exceeded global msec limits
    float end_frame;        // lframenum marking the end of the timespan
} player_msec_t;

// All the userinfo-related variables we need to track
typedef struct {
    int changed_count;
    int changed_start;
    float cl_anglespeedkey;
    int cl_pitchspeed;
    char skin[40];
    int rate;
    int maxfps;
    int msg;
    int namechangecount;
    long namechangetimeout;
    char raw[MAX_INFO_STRING + 45]; // the raw userinfo string
    int skinchangecount;
    long skinchangetimeout;
} userinfo_t;

extern char zbot_str_start_nl[];
extern char zbot_str_q2start[];
extern char zbot_str_q2e[];
extern char zbot_str_please_disconnect[];
extern char zbot_testchar1;
extern char zbot_testchar2;
extern char testchars[];
extern int maxrateallowed;
extern int minrateallowed;
extern int maxfpsallowed;
extern int minfpsallowed;
extern int zbc_jittermax;
extern int zbc_jittertime;
extern int zbc_jittermove;
extern bool private_command_kick;
extern int speedbot_check_type;
extern int max_pmod_noreply;
extern msec_limits_t msec;
extern char *required_ui_keys[];

extern bool snapfire_enable;
extern int snapfire_min_snap_deg;
extern int snapfire_off_crosshair_deg;

extern bool track_enable;
extern int track_tight_deg;
extern int track_min_motion_deg;

void serverLogZBot(edict_t *ent, int client, int reason);
void ClientThink(edict_t *ent, usercmd_t *ucmd);
void G_RunFrame(void);
void Pmove_internal(pmove_t *pmove);
bool checkForAimbot(int client, usercmd_t *ucmd);
bool checkForSnapFire(int client, edict_t *ent, usercmd_t *ucmd);
bool checkForTracking(int client, edict_t *ent, usercmd_t *ucmd);
void checkClientDeadlines(int c);
