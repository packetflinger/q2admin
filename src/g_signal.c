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

int signal_score_threshold = 50; // 0 disables score-based removal

// Not const: weights are overridable at runtime/via cfg, see
// findSignalDef()/signalWeightRun()/signalWeightInit() below. The values
// here are just the defaults. signal_def_t itself lives in g_signal.h so
// convertToLogLine() can resolve a weight for the "#w" log format.
static signal_def_t signalDefs[] = {
    { SIGNAL_AIMBOT_JITTER,             15,  "aimbot-jitter" }, // each
    { SIGNAL_CHATFLOOD,                 15,  "chatflood" },
    { SIGNAL_CHAT_BOT,                  25,  "chat-bot" },
    { SIGNAL_SNAP_FIRE,                 15,  "snap-fire" },     // each
    { SIGNAL_AIM_TRACK,                 30,  "aim-track" },
    { SIGNAL_SKIN_OVERFLOW,             25,  "skin-overflow" },
    { SIGNAL_VERSION_DEADLINE,          20,  "version-probe" },
    { SIGNAL_TIMESCALE_DEADLINE,        20,  "timescale-probe" },
    { SIGNAL_ALIAS_DEADLINE,            20,  "alias-probe" },
    { SIGNAL_CHECKVAR_DEADLINE,         20,  "checkvar-probe" },
    { SIGNAL_MSEC_OVERRUN,              20,  "msec-overrun" },
    { SIGNAL_MSEC_UNDERRUN,             20,  "msec-underrun" },
    { SIGNAL_IMPULSE,                   10,  "impulse-sent" },  // each 
    { SIGNAL_MANUAL,                     0,  "admin-adjustment" },
    { SIGNAL_BAN_ADJUSTMENT,             0,  "ban-entry" },
    { SIGNAL_VPN_SUSPICIOUS,            20,  "vpn-suspicious" },
    { SIGNAL_VPN_LIKEY,                 30,  "vpn-likely" },
    { SIGNAL_VPN_DETECTED,              40,  "vpn-detected" },
    { SIGNAL_WONKY_USERINFO,            15,  "wonky-userinfo" },
    { SIGNAL_PROTOCOL_DOWNGRADE,        10,  "protocol-downgrade" },
    { SIGNAL_TIMESCALE_MODIFIED,   1000000,  "timescale-modified" },
    { SIGNAL_ZBOT_DETECTED,        1000000,  "zbot-detected" },
    { SIGNAL_RATBOT_DETECTED,      1000000,  "ratbot-detected" },
    { SIGNAL_PROXY_DETECTED,       1000000,  "proxy-detected" },
    { SIGNAL_ALIAS_UNSUPPORTED,    1000000,  "alias-unsupported" },
    { SIGNAL_BAD_CLIENT,           1000000,  "bad-client" },
    { SIGNAL_MVD_IMPOSTER,         1000000,  "mvd-imposter" },
};

static void cloudSignalChange(int client, uint8_t event, unsigned int signal);

/**
 * Marks a signal as currently matching for a client. Does not by itself remove
 * the client, callers that care about crossing the removal threshold should
 * follow up with evaluateSignalScore().
 */
void raiseSignal(int client, unsigned int signal) {
    if (!VALIDCLIENT(client)) {
        return;
    }
    // Q2Pro's MVD dummy is created by the server itself and can't respond
    // to q2admin's checks, so it's never scored (see ClientBegin()).
    if (proxyinfo[client].mvddummy) {
        return;
    }
    // Re-raising a signal that's already set changes nothing unless its
    // score is a running count or a per-player amount, so don't log it or
    // recount the score again. Some detectors (aim-track in particular)
    // re-raise on every usercmd while their condition holds, which would
    // otherwise write a SIGNALRAISED line 60-120 times a second per player.
    if ((proxyinfo[client].signalMask & signal) && !(signal & SIGNAL_SCORE_VARIES)) {
        return;
    }
    proxyinfo[client].signalMask |= signal;
    logEvent(LT_SIGNALRAISED, client, proxyinfo[client].ent, NULL, signal, 0.0, false);
    cloudSignalChange(client, CLOUD_SIGNAL_RAISED, signal);
    evaluateSignalScore(client);
}

/**
 * Marks a signal as no longer matching for a client.
 */
void clearSignal(int client, unsigned int signal) {
    bool wasSet;

    if (!VALIDCLIENT(client)) {
        return;
    }
    wasSet = (proxyinfo[client].signalMask & signal) != 0;
    proxyinfo[client].signalMask &= ~signal;
    logEvent(LT_SIGNALCLEARED, client, proxyinfo[client].ent, NULL, signal, 0.0, false);
    // Some detectors clear on every usercmd, so only tell the backend when
    // something actually stopped matching.
    if (wasSet) {
        cloudSignalChange(client, CLOUD_SIGNAL_CLEARED, signal);
    }
}

/**
 * What one signal adds to a client's score while it's set: its weight, its
 * weight times a running count, or a per-client amount (see
 * SIGNAL_SCORE_VARIES).
 */
static int signalPoints(int client, const signal_def_t *d) {
    proxyinfo_t *cl = &proxyinfo[client];

    switch (d->bit) {
    case SIGNAL_IMPULSE:
        return d->weight * cl->impulsesgenerated;
    case SIGNAL_BAN_ADJUSTMENT:
        return cl->ban_signal_score;
    case SIGNAL_MANUAL:
        return cl->manual_signal_score;
    case SIGNAL_AIMBOT_JITTER:
        return d->weight * cl->aim_assist.jitter;
    case SIGNAL_SNAP_FIRE:
        return d->weight * cl->aimsnap.snapcount;
    default:
        return d->weight;
    }
}

/**
 * Tells Cloud Admin that signal was raised or cleared for client, with what
 * it adds to their score now and their score afterwards.
 */
static void cloudSignalChange(int client, uint8_t event, unsigned int signal) {
    signal_def_t *d = findSignalDefFromID(signal);
    int points = 0;

    if (d && event == CLOUD_SIGNAL_RAISED) {
        points = signalPoints(client, d);
    }
    cloudSignal(client, event, signal, d ? d->name : "unknown", points, signalScore(client));
}

/**
 * Sum of the weights of every signal currently matching this client.
 */
int signalScore(int client) {
    int score = 0;
    unsigned int mask;

    if (!VALIDCLIENT(client)) {
        return 0;
    }

    mask = proxyinfo[client].signalMask;
    for (unsigned int i = 0; i < lengthof(signalDefs); i++) {
        if (mask & signalDefs[i].bit) {
            score += signalPoints(client, &signalDefs[i]);
        }
    }
    return score;
}

/**
 * Comma separated list of the names of every signal currently matching
 * this client, for admin display and kick messages. "(none)" if nothing
 * currently matches.
 */
char *signalListString(int client) {
    // Big enough for every signal at once with its score: the names alone
    // add up to over 400 characters. Appends are bounded regardless, so a
    // future signal can only truncate the list, never overflow it.
    static char list[1024];
    unsigned int mask;
    bool first = true;
    signal_def_t *d;

    list[0] = 0;
    if (!VALIDCLIENT(client)) {
        return list;
    }

    mask = proxyinfo[client].signalMask;
    for (unsigned int i = 0; i < lengthof(signalDefs); i++) {
        d = &signalDefs[i];
        if (mask & d->bit) {
            if (!first) {
                Q_strlcat(list, ", ", sizeof(list));
            }
            if (d->bit == SIGNAL_BAN_ADJUSTMENT) {
                Q_strlcat(list, va("%s(%d)", d->name, proxyinfo[client].ban_signal_score), sizeof(list));
            } else if (d->bit == SIGNAL_MANUAL) {
                Q_strlcat(list, va("%s(%d)", d->name, proxyinfo[client].manual_signal_score), sizeof(list));
            } else if (d->bit == SIGNAL_IMPULSE) {
                Q_strlcat(list, va("%s(%d*%d)", d->name, d->weight, proxyinfo[client].impulsesgenerated), sizeof(list));
            } else if (d->bit == SIGNAL_SNAP_FIRE) {
                Q_strlcat(list, va("%s(%d*%d)", d->name, d->weight, proxyinfo[client].aimsnap.snapcount), sizeof(list));
            } else if (d->bit == SIGNAL_AIMBOT_JITTER) {
                Q_strlcat(list, va("%s(%d*%d)", d->name, d->weight, proxyinfo[client].aim_assist.jitter), sizeof(list));
            } else {
                Q_strlcat(list, va("%s(%d)", d->name, d->weight), sizeof(list));
            }
            first = false;
        }
    }

    if (first) {
        Q_strlcpy(list, "(none)", sizeof(list));
    }
    return list;
}

/**
 * Checks whether a client's current signal score has reached the removal
 * threshold and, if so, disconnects them. Callers for soft/ambiguous
 * signals (aimbot jitter, vpn, chatflood) should call this after raising
 * their signal; hackDetected()'s hacktype_t signals are weighted to always
 * cross the threshold on their own but are removed via their own existing
 * disconnectuser-gated path instead, so they don't call this.
 */
void evaluateSignalScore(int client) {
    int score;

    if (!VALIDCLIENT(client) || signal_score_threshold <= 0) {
        return;
    }

    if (proxyinfo[client].clientcommand & CCMD_KICKED) {
        return;
    }

    score = signalScore(client);
    if (score >= signal_score_threshold) {
        proxyinfo[client].clientcommand |= CCMD_KICKED;
        cprintf_internal(proxyinfo[client].ent, PRINT_HIGH, "You exceeded the server's signal threshold (%d/%d)\n", score, signal_score_threshold);
        logEvent(LT_INTERNALWARN, client, proxyinfo[client].ent, "signal score reached the removal threshold", 0, 0.0, true);
        cloudSignal(client, CLOUD_SIGNAL_REMOVED, 0, signalListString(client), 0, score);
        addCmdQueue(client, QCMD_DISCONNECT, 1, 0,
            va("%s tripped the signal threshold (score %d/%d): %s", NAME(client), score, signal_score_threshold, signalListString(client))
        );
    }
}

/**
 * Looks up a signal_def_t by its display name (case insensitive, as
 * shown in !signals/signalListString()), for signalWeightRun()/
 * signalWeightInit() below. NULL if nothing matches.
 */
signal_def_t *findSignalDef(const char *name) {
    for (unsigned int i = 0; i < lengthof(signalDefs); i++) {
        if (Q_stricmp((char *) signalDefs[i].name, (char *) name) == 0) {
            return &signalDefs[i];
        }
    }
    return NULL;
}

signal_def_t *findSignalDefFromID(const int id) {
    for (unsigned int i = 0; i < lengthof(signalDefs); i++) {
        if (signalDefs[i].bit == id) {
            return &signalDefs[i];
        }
    }
    return NULL;
}

/**
 * !signal_weight <name> [weight] - with both args, overrides how much
 * one signal contributes to signalScore(), so an admin can retune
 * detection sensitivity (including softening/hardening a hack-type
 * signal's instant-kick weight) without a rebuild. With just <name>,
 * reports that signal's current weight instead of changing anything -
 * handy for checking what's currently in effect after a q2admin.cfg
 * override. <name> is whatever's shown in !signals for that signal (e.g.
 * "aimbot-jitter", "snap-fire"); the values baked into signalDefs[]
 * above are just the defaults, overridden here or, more usually, once at
 * startup from q2admin.cfg (see signalWeightInit() below, which shares
 * this same lookup).
 *
 * SIGNAL_MANUAL and SIGNAL_BAN_ADJUSTMENT are rejected either way: their
 * contribution comes from a per-client score (manual_signal_score /
 * ban_signal_score, see signalScore()) rather than this table, so their
 * table weight is meaningless to set or view.
 */
void signalWeightRun(int startarg, edict_t *ent, int client) {
    char *name;
    signal_def_t *def;
    int weight;

    if (gi.argc() < startarg + 1) {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !signal_weight <name> [weight]\n");
        return;
    }

    name = gi.argv(startarg);
    def = findSignalDef(name);
    if (!def) {
        cprintf_internal(ent, PRINT_HIGH, "unknown signal \"%s\", see !signals for valid names\n", name);
        return;
    }
    if (def->bit == SIGNAL_MANUAL || def->bit == SIGNAL_BAN_ADJUSTMENT) {
        cprintf_internal(ent, PRINT_HIGH, "%s's score doesn't come from a fixed weight, can't set/view it here\n", def->name);
        return;
    }

    if (gi.argc() < startarg + 2) {
        cprintf_internal(ent, PRINT_HIGH, "%s weight = %d\n", def->name, def->weight);
        return;
    }

    weight = q2a_atoi(gi.argv(startarg + 1));
    def->weight = weight;
    cprintf_internal(ent, PRINT_HIGH, "%s weight = %d\n", def->name, weight);
}

/**
 * CFGFILE counterpart to signalWeightRun() above: one
 * "signal_weight <name> <weight>" line per signal to override, read at startup
 * (readAdminConfig() -> readCfgFile()) so admins can retune signalDefs[]'s
 * default weights from q2admin.cfg instead of only at runtime via the
 * console/rcon.
 */
void signalWeightInit(char *arg) {
    char name[32];
    char *cp = arg;
    unsigned int i;

    SKIPBLANK(cp);
    for (i = 0; i < sizeof(name) - 1 && *cp && *cp != ' '; i++, cp++) {
        name[i] = *cp;
    }
    name[i] = 0;
    SKIPBLANK(cp);

    if (!name[0] || !(*cp == '-' || *cp == '+' || isdigit((unsigned char) *cp))) {
        return;
    }

    signal_def_t *def = findSignalDef(name);
    if (!def || def->bit == SIGNAL_MANUAL || def->bit == SIGNAL_BAN_ADJUSTMENT) {
        return;
    }
    def->weight = q2a_atoi(cp);
}

/**
 * !signaladd <player> <+/-integer> - manually adjust a player's signal
 * score by an admin-chosen amount, for evidence the automated detectors
 * don't catch (e.g. an admin spotting cheating in a demo) or to correct
 * a false positive with a negative adjustment. Accumulates into
 * manual_signal_score (repeated uses add up rather than replace) and
 * raises SIGNAL_MANUAL so the adjustment shows up in !signals and counts
 * in signalScore(); like any other signal it can push a client straight
 * over signal_score_threshold.
 */
void signaladdRun(int startarg, edict_t *ent, int client) {
    char *text;
    edict_t *enti;
    int clienti;
    int amount;

    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    enti = getClientFromArg(client, ent, &clienti, text, &text);

    if (!enti || !(*text == '-' || *text == '+' || isdigit((unsigned char) *text))) {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !signaladd %s <+/-integer>\n", PLAYERSPEC);
        return;
    }

    amount = q2a_atoi(text);

    proxyinfo[clienti].manual_signal_score += amount;
    raiseSignal(clienti, SIGNAL_MANUAL);

    Q_printf(
        "%s manual signal adjusted by %d (now %d, score %d/%d)\n",
        NAME(clienti),
        amount,
        proxyinfo[clienti].manual_signal_score,
        signalScore(clienti),
        signal_score_threshold
    );
}

/**
 * !signals <player> - show which signals currently match a player and
 * their resulting score, even if that score is below the removal
 * threshold.
 */
void signalsRun(int startarg, edict_t *ent, int client) {
    char *text;
    edict_t *enti;
    int clienti;
    char tmptext[MAX_STRING_CHARS];

    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    enti = getClientFromArg(client, ent, &clienti, text, &text);

    if (enti) {
        Q_snprintf(
            tmptext,
            sizeof(tmptext),
            "%s signals (score %d/%d): %s\n",
            NAME(clienti),
            signalScore(clienti),
            signal_score_threshold,
            signalListString(clienti)
        );
        cprintf_internal(ent, PRINT_HIGH, "%s", tmptext);
    } else {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !signals %s\n", PLAYERSPEC);
    }
}
