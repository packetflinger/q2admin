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
#include "stub_engine.h"

#define STUB_MAXCLIENTS 8

// the globals q2admin expects the engine and mod to have set

static proxyinfo_t stub_clients[STUB_MAXCLIENTS + 1];
proxyinfo_t *proxyinfo;

static cvar_t stub_maxclients;
cvar_t *maxclients = &stub_maxclients;

/**
 * Slot 0 is the worldspawn entity, so clients start at 1 - the same
 * off-by-one getEnt(client + 1) assumes in production.
 */
static edict_t stub_edicts[STUB_MAXCLIENTS + 1];
static gclient_t stub_gclients[STUB_MAXCLIENTS + 1];

game_import_t gi;
game_export_t ge;
game_export_t *ge_mod;

float ltime;
int lframenum;
int server_protocol = PROTOCOL_Q2PRO;
int q2a_developer;
char moddir[256] = "baseq2";
char buffer2[256];

/**
 * What raiseSignal() was asked to set, per client, for tests to assert on,
 * and how many times it was asked. The count matters for detectors that
 * re-raise while their condition holds: the real raiseSignal() writes a
 * SIGNALRAISED log line per call for signals whose score is a running
 * count, so a test can use this to pin down how chatty one is.
 */
unsigned int stub_signals[STUB_MAXCLIENTS + 1];
int stub_raises[STUB_MAXCLIENTS + 1];

/**
 * g_ban.o reads these. The cvars stay zeroed: nothing under test reads a
 * ban file, and a NULL ->string would fault loudly if something tried.
 */
bool filternonprintabletext = true;
static cvar_t stub_ban_cvars[3];
cvar_t *configfile_ban = &stub_ban_cvars[0];
cvar_t *q2adminbanremotetxt = &stub_ban_cvars[1];
cvar_t *q2adminbanremotetxt_enable = &stub_ban_cvars[2];

/**
 * g_log.o reads these. buffer is q2admin's shared scratch string.
 */
char buffer[0x10000];
static cvar_t stub_configfile_log;
cvar_t *configfile_log = &stub_configfile_log;
bool consolelog_enable;
char consolelog_pattern[256] = "[q2a] %s\n";
int signal_score_threshold = 50;

/**
 * g_client.o reads these. They keep their production defaults where a
 * default makes the code under test behave as it does on a live server
 * (frametime is the server's seconds-per-frame; runmode 1 means q2admin is
 * active), and are otherwise zeroed so the checks that read them stay off.
 */
float frametime = 0.1f;
int runmode = 1;
bool dllloaded = true;
int hz = 10;
msec_limits_t msec;
int speedbot_check_type;
bool displayimpulses;
bool checkvarcmds_enable;
checkvar_t checkvarList[CHECKVAR_MAX];
char customServerCmd[256];
char customClientCmd[256];
int gl_driver_check;
bool q2a_command_check;

/**
 * Settable by a test, so "#x" and "#X" have a known value to format.
 */
int stub_signal_score;

/**
 * Stubbed q2admin functions.
 *
 * Stubbing raiseSignal() rather than linking the real g_signal.o keeps the
 * dependency list short, and recording the request is exactly what a test
 * wants to check anyway. g_signal.o needs a fuller gi, logEvent() and
 * addCmdQueue(); link it once something needs the real scoring.
 */

void raiseSignal(int client, unsigned int signal) {
    if (client >= 0 && client < STUB_MAXCLIENTS) {
        stub_signals[client] |= signal;
        stub_raises[client]++;
    }
}

/**
 * The real one also tells Cloud Admin and re-evaluates the player's score;
 * a test that needs either of those wants the real g_signal.o.
 */
void clearSignal(int client, unsigned int signal) {
    if (client >= 0 && client < STUB_MAXCLIENTS) {
        stub_signals[client] &= ~signal;
    }
}

/**
 * Deferred work: tests check the formatted output, not the queue.
 */
void addCmdQueue(int client, byte command, float timeout, unsigned long data,
                 char *str) {
    (void)client; (void)command; (void)timeout; (void)data; (void)str;
}

void removeClientCommand(int client, byte command) {
    (void)client; (void)command;
}

/**
 * Chat tracking, which nothing under test asserts on yet. Link the real
 * g_chat.o once something does.
 */
void updateChatStats(int client) {
    (void)client;
}

void checkForChatBot(int client, edict_t *ent) {
    (void)client; (void)ent;
}

// Weak, so test_cloud can link the real one from g_cloud.o instead.
__attribute__((weak)) uint16_t getport(void) {
    return 27910;
}

/**
 * logEvent() is not stubbed: g_log.o is linked, and the real one returns
 * straight away because every logtypes[] entry starts disabled.
 */

size_t httpGetFile(generic_file_t *output, const char *url) {
    (void)output; (void)url;
    return 0;
}

int signalScore(int client) {
    (void)client;
    return stub_signal_score;
}

/**
 * Same test as the real one in g_vpn.c, minus the vpn_enable check, so a
 * test can mark a player as on a VPN by setting vpn.state.
 */
bool isVPN(int client) {
    return proxyinfo[client].vpn.state == VPN_POSITIVE;
}

/**
 * One fixed definition, so the "#w" format has something deterministic to
 * print. Linking the real g_signal.o instead would clash with this and with
 * raiseSignal() above.
 */
signal_def_t *findSignalDefFromID(const int id) {
    static signal_def_t def = { SIGNAL_CHATFLOOD, 15, "chatflood" };

    return (unsigned int)id == def.bit ? &def : NULL;
}

// fake engine print calls

static void stub_dprintf(char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    printf("    [gi.dprintf] ");
    vprintf(fmt, ap);
    va_end(ap);
}

/**
 * q2admin's own console output goes through cprintf_internal() rather than
 * gi.cprintf(), so that a "sv !..." command's answer reaches the Cloud Admin
 * console as well as the server's. The real one lives in g_cmd.c, which the
 * tests don't link; for the non-chat output the tested code produces it comes
 * down to a plain forward, which is what this does.
 */
void cprintf_internal(edict_t *ent, int printlevel, char *fmt, ...) {
    char text[8192];
    va_list args;

    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    gi.cprintf(ent, printlevel, "%s", text);
}

static void stub_cprintf(edict_t *ent, int level, char *fmt, ...) {
    va_list ap;
    (void)ent;
    (void)level;
    va_start(ap, fmt);
    printf("    [gi.cprintf] ");
    vprintf(fmt, ap);
    va_end(ap);
}

static void stub_bprintf(int level, char *fmt, ...) {
    va_list ap;
    (void)level;
    va_start(ap, fmt);
    printf("    [gi.bprintf] ");
    vprintf(fmt, ap);
    va_end(ap);
}

// fake engine memory calls, so code that allocates (ban parsing) can run

static void *stub_tagmalloc(int size, int tag) {
    (void)tag;
    return calloc(1, (size_t)size);
}

static void stub_tagfree(void *block) {
    free(block);
}

// test-facing setup

void stub_engine_init(void) {
    memset(stub_clients, 0, sizeof(stub_clients));
    memset(stub_signals, 0, sizeof(stub_signals));
    memset(stub_raises, 0, sizeof(stub_raises));
    memset(&gi, 0, sizeof(gi));

    gi.dprintf = stub_dprintf;
    gi.cprintf = stub_cprintf;
    gi.bprintf = stub_bprintf;
    gi.TagMalloc = stub_tagmalloc;
    gi.TagFree = stub_tagfree;

    // proxyinfo is offset by one in the real server: slot -1 is the
    // "not a player" entry. Mirror that so indexes match production.
    proxyinfo = stub_clients + 1;
    proxyinfo[-1].inuse = 1;

    memset(stub_edicts, 0, sizeof(stub_edicts));
    memset(stub_gclients, 0, sizeof(stub_gclients));
    ge.edicts = stub_edicts;
    ge.edict_size = sizeof(edict_t);
    ge.max_edicts = STUB_MAXCLIENTS + 1;
    ge_mod = NULL;
    stub_signal_score = 0;

    stub_maxclients.value = STUB_MAXCLIENTS;
    ltime = 100.0f;
    lframenum = 1000;
    server_protocol = PROTOCOL_Q2PRO;
}

proxyinfo_t *stub_add_client(int slot, const char *name,
                             const char *version, int protocol) {
    proxyinfo_t *cl = &proxyinfo[slot];

    memset(cl, 0, sizeof(*cl));
    cl->inuse = 1;
    cl->enteredgame = ltime;
    if (name) {
        snprintf(cl->name, sizeof(cl->name), "%s", name);
    }
    if (version) {
        snprintf(cl->client_version, sizeof(cl->client_version), "%s", version);
    }
    cl->protocol_major = protocol;
    stub_signals[slot] = 0;
    stub_raises[slot] = 0;

    // Give it an entity too, so code taking an edict_t * can be called.
    cl->ent = stub_ent(slot);
    cl->ent->inuse = true;
    cl->ent->client = &stub_gclients[slot + 1];
    return cl;
}

edict_t *stub_ent(int slot) {
    return &stub_edicts[slot + 1];
}

unsigned int stub_signals_for(int slot) {
    return stub_signals[slot];
}

int stub_raises_for(int slot) {
    return stub_raises[slot];
}
