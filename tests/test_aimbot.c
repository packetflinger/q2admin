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

/**
 * checkForAimbot() - the zbot jitter detector.
 *
 * The detector fires on a "spike and revert": a view angle that jumps by at
 * least zbc_jittermove and comes back to exactly where it was two usercmds
 * earlier. The hard part of testing it is that "how much did the view move"
 * and "how long has this been going on" are both easy to get wrong in ways
 * that only show up as kicked innocents on a live server, so most of what
 * is below is about the boundaries rather than the happy path:
 *
 *  - zbc_jittermove is in 16-bit angle units, and yaw wraps at 180 degrees.
 *    A plain subtraction reads a twitch across that seam as a near-full
 *    circle, which used to make the detector tens of times more sensitive
 *    for a player facing one particular direction.
 *  - a counted hit is rate limited to one a second. Without that, a client
 *    sending 60-120 usercmds a second crossed the confirmed-bot threshold
 *    in a fraction of a second and wrote a log line for every usercmd.
 *  - the streak expires zbc_jittertime after its first hit, and that has to
 *    be checked before a new hit is counted, or hits from an expired streak
 *    can push a later one over the threshold.
 *
 * What is not covered here: raiseSignal() is stubbed, so the scoring and
 * the removal threshold it feeds are not exercised (see test_log.c for the
 * score formatting). ClientThink()'s gating of this check - zbc_enable and
 * the CCMD_ZBOTDETECTED flag - is not covered either; these call
 * checkForAimbot() directly.
 */

#include "g_local.h"
#include "stub_engine.h"
#include "q2a_test.h"

#define CLIENT      0
#define CMD_HZ      12      // usercmds per server frame, ~120fps client

/**
 * Degrees to the engine's 16-bit angle encoding, the same conversion
 * ANGLE2SHORT does, so the test can be written in degrees.
 */
static short deg(double d) {
    return (short) (((int) (d * 65536.0 / 360.0)) & 65535);
}

/**
 * Runs one usercmd through the detector and returns its hard positive.
 */
static bool think(double pitch, double yaw) {
    usercmd_t ucmd;

    memset(&ucmd, 0, sizeof(ucmd));
    ucmd.angles[PITCH] = deg(pitch);
    ucmd.angles[YAW] = deg(yaw);
    return checkForAimbot(CLIENT, &ucmd);
}

/**
 * Feeds a two-value oscillation for the given number of seconds, advancing
 * ltime once per CMD_HZ usercmds the way a real server frame does. Returns
 * true if the detector ever reported a confirmed bot.
 *
 * lo/hi are the two pitch/yaw pairs it alternates between, which is the
 * spike-and-revert pattern the detector looks for.
 */
static bool oscillate(double seconds, double pitch_lo, double yaw_lo,
                      double pitch_hi, double yaw_hi) {
    int frames = (int) (seconds / frametime);
    bool hard = false;
    int i, f;

    for (f = 0; f < frames; f++) {
        for (i = 0; i < CMD_HZ; i++) {
            bool odd = ((f * CMD_HZ + i) & 1) != 0;
            if (think(odd ? pitch_hi : pitch_lo, odd ? yaw_hi : yaw_lo)) {
                hard = true;
            }
        }
        ltime += frametime;
    }
    return hard;
}

/**
 * A fresh client with no angle history, and the shipped cvar defaults -
 * a test that changes one puts it back.
 */
static void setup(void) {
    stub_engine_init();
    stub_add_client(CLIENT, "player", "q2pro", PROTOCOL_Q2PRO);
    zbc_jittermax = 4;
    zbc_jittertime = 10;
    zbc_jittermove = 4000;
}

static int jitter(void) {
    return proxyinfo[CLIENT].aim_assist.jitter;
}

int main(void) {
    SECTION("a spike and revert held long enough is a confirmed bot");
    setup();
    // zbc_jittermax is 4 and a hit counts once a second, so the fifth hit
    // - and the positive - lands in the fifth second.
    CHECK(oscillate(8.0, 10.0, 90.0, 18.0, 105.0));
    CHECK(stub_signals_for(CLIENT) & SIGNAL_AIMBOT_JITTER);

    SECTION("...but not before zbc_jittermax seconds of it");
    setup();
    CHECK(!oscillate(3.0, 10.0, 90.0, 18.0, 105.0));
    CHECK_INT(jitter(), 3);

    SECTION("a counted hit is rate limited to one a second");
    setup();
    // 3 seconds of a pattern that matches on every one of the 12 usercmds
    // per frame: 360 matching usercmds, but only one hit a second.
    CHECK(!oscillate(3.0, 10.0, 90.0, 18.0, 105.0));
    CHECK_INT(jitter(), 3);
    CHECK_INT(stub_raises_for(CLIENT), 3);

    SECTION("a smooth fast turn is not a spike and revert");
    setup();
    {
        double p = 10.0, y = 90.0;
        bool hard = false;
        int i;
        // 360 degrees in a second and a half, never returning to an
        // earlier angle.
        for (i = 0; i < 180; i++) {
            if (think(p, y)) {
                hard = true;
            }
            p += 0.4;
            y += 2.0;
            if ((i + 1) % CMD_HZ == 0) {
                ltime += frametime;
            }
        }
        CHECK(!hard);
    }
    CHECK_INT(jitter(), 0);
    CHECK_INT(stub_raises_for(CLIENT), 0);

    SECTION("a still view is not a spike and revert");
    setup();
    CHECK(!oscillate(8.0, 10.0, 90.0, 10.0, 90.0));
    CHECK_INT(jitter(), 0);

    SECTION("an isolated spike is not a streak");
    setup();
    // One spike and revert, then the view settles. The pattern has to match
    // on consecutive usercmds for anything to count.
    CHECK(!think(10.0, 90.0));
    CHECK(!think(18.0, 105.0));
    CHECK(!think(10.0, 90.0));
    CHECK_INT(jitter(), 0);
    CHECK_INT(stub_raises_for(CLIENT), 0);

    SECTION("zbc_jittermove is a combined pitch and yaw threshold");
    setup();
    // 11 degrees each axis is 22 combined, just over the 4000 unit default.
    CHECK(oscillate(8.0, 10.0, 90.0, 21.0, 101.0));
    setup();
    // 10 degrees each axis is 20 combined, just under it.
    CHECK(!oscillate(8.0, 10.0, 90.0, 20.0, 100.0));
    CHECK_INT(jitter(), 0);

    SECTION("a one-axis spike counts: yaw only");
    setup();
    // The most common aimbot of all corrects yaw and leaves pitch alone.
    // Requiring both axes to have moved missed it entirely.
    CHECK(oscillate(8.0, 10.0, 90.0, 10.0, 115.0));
    CHECK(stub_signals_for(CLIENT) & SIGNAL_AIMBOT_JITTER);

    SECTION("a one-axis spike counts: pitch only");
    setup();
    CHECK(oscillate(8.0, 10.0, 90.0, 35.0, 90.0));

    SECTION("a one-axis spike still has to clear zbc_jittermove");
    setup();
    CHECK(!oscillate(8.0, 10.0, 90.0, 10.0, 110.0));   // 20 degrees of yaw
    CHECK_INT(jitter(), 0);

    SECTION("yaw wrapping at 180 degrees is not a huge view change");
    setup();
    // A hair either side of the seam: a third of a degree of real movement
    // between the two samples, but the raw 16-bit difference is nearly a
    // full turn. Both axes move, so this is the wrap and nothing else.
    CHECK(!oscillate(8.0, 10.0, 179.9, 10.1, -179.9));
    CHECK_INT(jitter(), 0);
    CHECK_INT(stub_raises_for(CLIENT), 0);

    SECTION("...and a real spike across the seam is still caught");
    setup();
    // 30 degrees of yaw that happens to straddle the same seam.
    CHECK(oscillate(8.0, 10.0, 170.0, 10.0, -160.0));
    setup();
    // The same, with pitch moving too, so it does not rely on the one-axis
    // path above.
    CHECK(oscillate(8.0, 10.0, 170.0, 15.0, -160.0));

    SECTION("the same spike is detected whichever way the player faces");
    {
        // The seam bug made this fail for one heading out of the eight.
        double heading;
        for (heading = -180.0; heading < 180.0; heading += 45.0) {
            setup();
            CHECK_AT(__FILE__, __LINE__,
                     oscillate(8.0, 10.0, heading, 10.0, heading + 25.0),
                     "25 degree yaw spike detected at heading %.0f", heading);
        }
    }

    SECTION("a streak expires zbc_jittertime after its first hit");
    setup();
    CHECK(!oscillate(3.0, 10.0, 90.0, 18.0, 105.0));
    CHECK_INT(jitter(), 3);
    ltime += zbc_jittertime + 1.0f;
    // Any usercmd past the window clears it, matching or not.
    CHECK(!think(10.0, 90.0));
    CHECK_INT(jitter(), 0);
    CHECK(!(stub_signals_for(CLIENT) & SIGNAL_AIMBOT_JITTER));

    SECTION("expired streaks do not accumulate into a positive");
    setup();
    {
        // Eight bursts, each too short to confirm on its own, well spaced.
        // Checking the expiry after counting a hit instead of before let
        // these add up to a confirmed bot across unrelated bursts.
        int burst;
        bool hard = false;
        for (burst = 0; burst < 8; burst++) {
            if (oscillate(2.5, 10.0, 90.0, 18.0, 105.0)) {
                hard = true;
            }
            ltime += 20.0f;
        }
        CHECK(!hard);
        CHECK(jitter() <= zbc_jittermax);
    }

    SECTION("zbc_jittermove of 0 does not make everything a hit");
    setup();
    zbc_jittermove = 0;
    // Nothing moving at all still must not match, or an admin who zeroes
    // the cvar kicks the whole server.
    CHECK(!oscillate(8.0, 10.0, 90.0, 10.0, 90.0));
    CHECK_INT(jitter(), 0);
    zbc_jittermove = 4000;

    SECTION("a player's streak does not leak into another slot");
    setup();
    stub_add_client(1, "other", "q2pro", PROTOCOL_Q2PRO);
    CHECK(!oscillate(3.0, 10.0, 90.0, 18.0, 105.0));
    CHECK_INT(jitter(), 3);
    CHECK_INT(proxyinfo[1].aim_assist.jitter, 0);
    CHECK_INT(stub_raises_for(1), 0);

    return test_summary();
}
