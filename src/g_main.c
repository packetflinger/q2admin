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

#if defined(_WIN32) || defined(_WIN64)
  HINSTANCE hdll;
#else
  void *hdll = NULL;
#endif

typedef game_export_t *GAMEAPI(game_import_t *import);

char zbot_str_start_nl[] = ZBOT_START_NL;
char zbot_str_q2start[] = ZBOT_Q2START;
char zbot_str_q2e[] = ZBOT_Q2E;
char zbot_str_please_disconnect[] = ZBOT_PLEASE_DISCONNECT;
char zbot_testchar1;
char zbot_testchar2;

bool soloadlazy;

char moddir[256];

/**
 * q2admin's intercept of the engine's Shutdown callback, the counterpart
 * to InitGame() - called when the server is shutting down (or unloading
 * the game library, e.g. a full DLL reload), to cleanly tear back down
 * everything InitGame() and the rest of q2admin's runtime stood up:
 *
 *  - persists accumulated whois player-identity tracking data to disk
 *    before it's lost (whoisWriteFile) and frees its table
 *  - logs the server-end event
 *  - frees the level's substituted entity string (finalentities)
 *  - tears down the cloud admin service connection (cloudShutdown) and
 *    resets the lrcon remote-console password state
 *
 * Unlike InitGame() (which calls the wrapped game mod's own Init()
 * before doing its own allocation), this tears q2admin's own state down
 * first and only then calls the wrapped mod's own Shutdown(), so the mod
 * still has a fully-formed q2admin environment to shut down against.
 *
 * After that, it actually unloads the wrapped game mod's shared library
 * itself (FreeLibrary/dlclose on hdll, the handle InitGame's loader
 * opened it with) and clears dllloaded, then tears down libcurl
 * (curl_global_cleanup, matching InitGame's curl_global_init) and closes
 * any open log files.
 *
 * Takes no parameters - it's a bare engine entry point.
 *
 * Called by the engine itself, via the exported game API (ge.Shutdown,
 * wired up in GetGameAPI() below), when the server shuts down.
 */
void ShutdownGame(void) {
    profile_init(1);
    profile_init(2);

    if (!dllloaded) {
        return;
    }
    if (whois_active) {
        whoisWriteFile();
        G_Free(whois_details);
    }
    vpnCacheWrite();
    vpnCacheFree();
    if (runmode) {
        profile_start(1);
        logEvent(LT_SERVEREND, 0, NULL, NULL, 0, 0.0, true);
        profile_start(2);
    }
    G_Free(finalentities);
    cloudShutdown();
    if (runmode) {
        connectFloodReleaseAll();
    }

    lrcon_reset_rcon_password(0, 0, 0);
    ge_mod->Shutdown();

    if (runmode) {
        profile_stop(2, "mod->ShutdownGame", 0, NULL);
    }
#if (defined(_WIN32) || defined(_WIN64))
    FreeLibrary(hdll);
#else
    dlclose(hdll);
#endif
    dllloaded = false;
    if (runmode) {
        profile_stop(1, "q2admin->ShutdownGame", 0, NULL);
    }
    curl_global_cleanup();
    closeLogFiles();
}

/**
 * Whether a client has been sent the q2startNN startup handshake
 * startup_attempts times without answering, so it's time for the verdict.
 *
 * A genuine client answers the handshake immediately; it's a reliable
 * message the engine retransmits until it arrives. The few resends only
 * allow for a client that was mid-hiccup. One that still hasn't answered is
 * either filtering what the server sends it (a proxy) or not a real client,
 * and it skips every bot test until it answers, so it shouldn't be waited
 * on for long. Values below 1 are treated as 1, since 0 would give up
 * before the handshake was ever sent.
 *
 * Called from G_RunFrame()'s QCMD_STARTUPTEST handling before each send.
 */
bool startupAttemptsUsed(int client) {
    int limit = (startup_attempts > 0) ? startup_attempts : 1;

    return proxyinfo[client].retries >= limit;
}

/**
 * q2admin's intercept of the engine's RunFrame callback, ticked once
 * every server frame. Most of q2admin's own checks (ClientThink,
 * ClientConnect, etc) react to something the client just did, but a lot
 * of q2admin's detection relies on stuffing a console command to a
 * client and checking back later for the expected response - that
 * multi-step, delayed follow-up has to be driven by something, and this
 * is it:
 *
 *  - advances q2admin's own clock (lframenum/ltime) that every
 *    ltime-based deadline/timeout elsewhere in the codebase is measured
 *    against
 *  - times out lrcon passwords and expired reconnect_address redirect
 *    entries (reconnectlist/retrylist)
 *  - walks a rotating window of client slots (maxclientsperframe at a
 *    time, resuming where it left off last call via the static `client`
 *    cursor, so a large player count doesn't spike a single frame) and,
 *    for whichever of them have a command due in their proxy command
 *    queue, dispatches it through the large QCMD_* handler chain that
 *    drives every one of those async, stuffPlayer-based state machines
 *    forward one step: the startup/zbot/ratbot proxy-detection
 *    handshakes, userinfo tamper probes (cl_pitchspeed/cl_anglespeedkey),
 *    the client-version and timescale probes, freeze/unfreeze, map cfg
 *    exec, MOTD, pending vote command execution, and kick/disconnect
 *    handling - then enforces that client's response deadlines
 *    (checkClientDeadlines) if enforce_deadlines is set
 *  - drives non-blocking HTTP downloads forward (httpRunDownloads),
 *    which is what actually makes progress on the VPN API checks
 *    queued elsewhere
 *  - as an optimization, framesperprocess can skip q2admin's own
 *    per-client work entirely on most frames, forwarding straight to the
 *    real mod
 *
 * Finally calls the wrapped game mod's own RunFrame() and the cloud
 * admin service's per-frame tick (cloudFrame), so both still advance
 * normally underneath q2admin.
 *
 * Takes no parameters - it's a bare engine entry point.
 *
 * Called by the engine itself, via the exported game API (ge.RunFrame,
 * wired up in GetGameAPI() below), once per server frame.
 */
void G_RunFrame(void) {
    unsigned int j, required_cmdlist;

    int maxdoclients;
    static int client = -1;
    edict_t *ent;
    byte command;
    unsigned long data;
    char str[MAX_QCMD_STR];
    char checkConnectProxy[RANDOM_STRING_LENGTH + 1];
    char ReconnectString[RANDOM_STRING_LENGTH + 1];
    char rndConnectString[RANDOM_STRING_LENGTH + 1];

    profile_init_2(1);
    profile_init_2(2);

    if (!dllloaded) {
        return;
    }

    if (runmode == 0) {
        ge_mod->RunFrame();
        G_MergeEdicts();
        return;
    }

    profile_start(1);

    lframenum++;
    ltime = lframenum * frametime;

    if (serverinfoenable && (lframenum > 10)) {
        Q_snprintf(buffer, sizeof(buffer), "set q2admin \"%s\" s\n", version);
        gi.AddCommandString(buffer);
        serverinfoenable = 0;
    }

    // check if a lrcon password has timed out
    check_lrcon_password();

    // lift connect flood blocks whose cooldown has run out
    connectFloodRunFrame();

    expireReconnectEntries();

    if (framesperprocess && ((lframenum % framesperprocess) != 0)) {
        ge_mod->RunFrame();
        G_MergeEdicts();
        return;
    }

    maxdoclients = client;
    maxdoclients += maxclientsperframe;

    if (maxdoclients > maxclients->value) {
        maxdoclients = maxclients->value;
    }

    for (; client < maxdoclients; client++) {
        if (client < 0) {
            ent = NULL;
        } else {
            ent = getEnt((client + 1));
        }

        if (timers_active) {
            timerAction(client, ent);
        }

        if (getCommandFromQueue(client, &command, &data, str, sizeof(str))) {
            if (!proxyinfo[client].inuse) {
                if (command == QCMD_STARTUP) {
                    addCmdQueue(client, QCMD_STARTUPTEST, 2, 0, 0);
                    proxyinfo[client].clientcommand |= CCMD_STARTUPTEST;
                } else if (command == QCMD_STARTUPTEST) {

                    addCmdQueue(client, QCMD_EXECMAPCFG, 5, 0, 0);
                    if (do_franck_check) {
                        stuffPlayer(ent, "riconnect; roconnect; connect; set frkq2 disconnect; set quake2frk disconnect; set q2frk disconnect\n");
                    }

                    if (do_vid_restart) {
                        if (!proxyinfo[client].vid_restart) {
                            proxyinfo[client].vid_restart = true;
                            stuffPlayer(ent, "vid_restart\n");
                        }
                    }

                    addCmdQueue(client, QCMD_SHOWMOTD, 0, 0, 0);

                    if (proxyinfo[client].clientcommand & CCMD_PROBINGDONE) {
                        break;
                    }

                    proxyinfo[client].inuse = 1;

                    if (startupAttemptsUsed(client)) {
                        if (zbotdetect) {
                            serverLogZBot(ent, client, ZR_STARTUP_NOREPLY);
                            proxyinfo[client].clientcommand &= ~CCMD_STARTUPTEST;
                            proxyinfo[client].clientcommand |= (CCMD_PROBINGDONE | CCMD_ZPROXYCHECK2);
                            addCmdQueue(client, QCMD_ZPROXYCHECK2, 1, IW_STARTUP, 0);
                            logEvent(LT_INTERNALWARN, client, ent, "Startup Init Fail", IW_STARTUPFAIL, 0.0, true);
                        }
                        break;
                    }

                    stuffPlayer(ent, zbot_str_start_nl);
                    addCmdQueue(client, QCMD_STARTUPTEST, 5, 0, 0);
                    proxyinfo[client].retries++;
                } else if ((command == QCMD_DISCONNECT) || (command == QCMD_KICK)) {
                    proxyinfo[client].clientcommand |= CCMD_KICKED;
                    logEvent(LT_CLIENTKICK, client, ent, str, 0, 0.0, true);
                    cprintf_internal(ent, PRINT_HIGH, "You have been kicked %s\n", NAME(client));
                    Q_snprintf(buffer, sizeof(buffer), "\nkick %d\n", client);
                    gi.AddCommandString(buffer);
                } else if (command == QCMD_RECONNECT) {
                    int i;
                    char ip[sizeof(reconnectlist[0].ip)];

                    // the parsed address, without a port; works for IPv6 too
                    Q_strlcpy(ip, IP(client), sizeof(ip));

                    if (*ip) {
                        // The list holds maxclients entries; when it's full
                        // the oldest entry, which expires soonest, makes way.
                        reserveReconnectEntry();
                        Q_strlcpy(reconnectlist[maxReconnectList].ip, ip, sizeof(reconnectlist[maxReconnectList].ip));
                        q2a_strncpy(reconnectlist[maxReconnectList].userinfo, proxyinfo[client].userinfo.raw, sizeof(reconnectlist[maxReconnectList].userinfo) - 1);
                        reconnectlist[maxReconnectList].userinfo[sizeof(reconnectlist[maxReconnectList].userinfo) - 1] = 0;
                        reconnectlist[maxReconnectList].reconnecttimeout = ltime;
                        reconnectlist[maxReconnectList].reconnecttimeout += reconnect_time;

                        // check for retry entry..
                        for (i = 0; i < maxretryList; i++) {
                            if (q2a_strcmp(retrylist[i].ip, ip) == 0) {
                                break;
                            }
                        }

                        if (i < maxretryList) {
                            if (retrylist[i].retry >= 5) {
                                // done counting this address if nothing else uses it
                                releaseRetryEntry(i);

                                // cut off here...
                                Q_snprintf(buffer, sizeof(buffer), "\ndisconnect\n");
                                stuffPlayer(ent, buffer);
                                break;
                            }

                            retrylist[i].retry++;
                            reconnectlist[maxReconnectList].retrylistidx = i;
                        } else {
                            reconnectlist[maxReconnectList].retrylistidx = addRetryEntry(ip);
                        }

                        maxReconnectList++;
                    }

                    q2a_strncpy(buffer, va("%s\n", defaultreconnectmessage), sizeof(buffer)-1);
                    cprintf_internal(ent, PRINT_HIGH, "%s", buffer);

                    randomString(ReconnectString, 5);
                    randomString(rndConnectString, 5);
                    
                    // "set <str1> <reconnect_addr>"
                    // "set <str2> connect"
                    Q_snprintf(
                        buffer,
                        sizeof(buffer),
                        "\nset %s %s\nset %s connect\n",
                        ReconnectString,
                        reconnect_address,
                        rndConnectString
                    );
                    stuffPlayer(ent, buffer);

                    randomString(proxyinfo[client].connect_test_str, RANDOM_STRING_LENGTH);
                    randomString(checkConnectProxy, RANDOM_STRING_LENGTH);

                    // "alias connect <str3>"
                    // "alias <str4> $<randstr> $<str1>"
                    // "<str2>"
                    Q_snprintf(
                        buffer,
                        sizeof(buffer),
                        "\nalias connect %s\nalias %s $%s $%s\n%s\n",
                        proxyinfo[client].connect_test_str,
                        checkConnectProxy,
                        rndConnectString,
                        ReconnectString,
                        checkConnectProxy
                    );
                    
                    // "set"s should be resolved before "alias"es, so stuffing
                    // <str2> should resolve to "connect <reconnect_address".
                    proxyinfo[client].clientcommand |= CCMD_WAITFORCONNECTREPLY;
                    stuffPlayer(ent, buffer);
                } else {
                    // add command to back of line for processing later..
                    addCmdQueue(client, command, 0, data, str);
                }
            } else if (command == QCMD_STARTUPTEST) {
                if (proxyinfo[client].clientcommand & CCMD_PROBINGDONE) {
                    break;
                }

                if (startupAttemptsUsed(client)) {
                    if (zbotdetect) {
                        serverLogZBot(ent, client, ZR_STARTUP_NOREPLY2);
                        proxyinfo[client].clientcommand &= ~CCMD_STARTUPTEST;
                        proxyinfo[client].clientcommand |= (CCMD_PROBINGDONE | CCMD_ZPROXYCHECK2);
                        addCmdQueue(client, QCMD_ZPROXYCHECK2, 1, IW_STARTUPTEST, 0);
                        logEvent(LT_INTERNALWARN, client, ent, "Startup Init Fail 2", IW_STARTUPFAIL, 0.0, true);
                    }
                    // Outside the zbotdetect check, matching QCMD_STARTUP
                    // above: the attempts are spent either way, and falling
                    // through re-queues this handler for ever.
                    break;
                }

                stuffPlayer(ent, zbot_str_start_nl);
                addCmdQueue(client, QCMD_STARTUPTEST, 5, 0, 0);
                proxyinfo[client].retries++;
            } else if (command == QCMD_LETRATBOTQUIT) {
                if (zbotdetect) {
                    Q_snprintf(buffer, sizeof(buffer), "\n%s\n", zbot_str_please_disconnect);
                    stuffPlayer(ent, buffer);
                    stuffPlayer(ent, buffer);
                    stuffPlayer(ent, buffer);
                }
            } else if (command == QCMD_RESTART) {
                if (zbotdetect) {
                    if (!(proxyinfo[client].clientcommand & CCMD_ZBOTCLEAR)) {
                        addCmdQueue(client, QCMD_ZPROXYCHECK1, 0, 0, 0); // retry check for proxy
                    }
                }
            } else if (command == QCMD_ZPROXYCHECK1) {
                // are we at the end?
                if (proxyinfo[client].charindex >= testcharslength) {
                    break;
                }

                // begin test for proxies
                proxyinfo[client].teststr[0] = testchars[proxyinfo[client].charindex];
                proxyinfo[client].teststr[1] = BOTDETECT_CHAR1;
                proxyinfo[client].teststr[2] = BOTDETECT_CHAR2;
                proxyinfo[client].teststr[3] = zbot_testchar1;
                proxyinfo[client].teststr[4] = zbot_testchar2;
                proxyinfo[client].teststr[5] = RANDCHAR();
                proxyinfo[client].teststr[6] = RANDCHAR();
                proxyinfo[client].teststr[7] = 0;
                proxyinfo[client].teststr[8] = 0;

                // If both commands are sent back to the server, it's all good.
                // If only the second command comes back (q2eXX), we know it's
                // proxy/bot.
                Q_snprintf(buffer, sizeof(buffer), "\n%s\n%s\n", proxyinfo[client].teststr, zbot_str_q2e);
                stuffPlayer(ent, buffer);

                proxyinfo[client].clientcommand |= CCMD_ZPROXYCHECK2;
                addCmdQueue(client, QCMD_ZPROXYCHECK2, clientsidetimeout, IW_ZBOTTEST, 0);
            } else if (command == QCMD_ZPROXYCHECK2) // are we dealing with a proxy???
            {
                char text[35];

                if (!(proxyinfo[client].clientcommand & CCMD_ZPROXYCHECK2)) {
                    Q_snprintf(text, sizeof(text), "I(%d) Exp(%s)", proxyinfo[client].charindex, proxyinfo[client].teststr);
                    logEvent(LT_INTERNALWARN, client, ent, text, data, 0.0, true);
                    break;
                }

                if (proxyinfo[client].charindex >= testcharslength) {
                    Q_snprintf(text, sizeof(text), "I(%d >= end) Exp(%s)", proxyinfo[client].charindex, proxyinfo[client].teststr);
                    logEvent(LT_INTERNALWARN, client, ent, text, data, 0.0, true);
                    break;
                }

                // yes...  detected by long timeout or the normal timeout on detect
                if (!(proxyinfo[client].clientcommand & CCMD_PROBINGDONE)) {
                    if (proxyinfo[client].retries < MAXDETECTRETRIES) {
                        // try and get "unknown command" off the screen as fast as possible
                        proxyinfo[client].clientcommand &= ~CCMD_ZPROXYCHECK2;
                        addCmdQueue(client, QCMD_CLEAR, 0, 0, 0);
                        addCmdQueue(client, QCMD_RESTART, 2 + (3 * random()), 0, 0);
                        proxyinfo[client].retries++;
                        break;
                    }

                    // The console test ran out of retries, so what the log
                    // wants is how far it got, not a reason code.
                    serverLogZBot(ent, client, proxyinfo[client].charindex);
                }

                proxyinfo[client].clientcommand &= ~CCMD_ZPROXYCHECK2;
                proxyinfo[client].clientcommand |= CCMD_PROBINGDONE;

                if (displayzbotuser) {
                    //unsigned int i;

                    //q2a_strncpy(buffer, va("%s\n", zbotuserdisplay), sizeof(buffer)-1);

                    /* working out kicks in detection, stop wildly accuring players publicly
                    for (i = 0; i < numofdisplays; i++) {
                        gi.bprintf(PRINT_HIGH, buffer, NAME(client));
                    }
                    */
                }

                if (customClientCmd[0]) {
                    addCmdQueue(client, QCMD_CUSTOM, 0, 0, 0);
                }

                if (disconnectuser) {
                    raiseSignal(client, SIGNAL_ZBOT_DETECTED);
                }
            }
            else if (command == QCMD_TESTSTANDARDPROXY) {
                if (private_commands[0].command[0]) {
                    addCmdQueue(client, QCMD_PRIVATECOMMAND, 10, 0, 0);
                    stuffPrivateCommands(client, ent);
                }

                if (!proxyinfo[client].bypass_level) {
                    if (dopversion) {
                    }
                }
            }
            else if (command == QCMD_TESTRATBOT) {
                cprintf_internal(ent, PRINT_HIGH, "ratbot Detect Test ( %s )\r\n", "rbkck &%trf .disconnect");
                addCmdQueue(client, QCMD_TESTRATBOT2, clientsidetimeout, 0, 0);
                proxyinfo[client].clientcommand |= CCMD_RATBOTDETECT;
                addCmdQueue(client, QCMD_TESTRATBOT3, 2, 0, 0);
            } else if (command == QCMD_TESTRATBOT2) {
                if (!(proxyinfo[client].clientcommand & CCMD_RATBOTDETECT)) {
                    logEvent(LT_INTERNALWARN, client, ent, "RatBot detect problem", 0, 0.0, true);
                    break;
                }
                //proxyinfo[client].clientcommand &= ~CCMD_RATBOTDETECT;
            } else if (command == QCMD_TESTRATBOT3) {
                proxyinfo[client].clientcommand |= CCMD_RATBOTDETECTNAME;
                addCmdQueue(client, QCMD_TESTRATBOT4, clientsidetimeout, 0, 0);
                Q_snprintf(
                    buffer,
                    sizeof(buffer),
                    "\nname " RATBOT_CHANGENAMETEST ";wait;wait;name \"%s\"\n",
                    NAME(client)
                );
                stuffPlayer(ent, buffer);
            } else if (command == QCMD_TESTRATBOT4) {
                if (!(proxyinfo[client].clientcommand & CCMD_RATBOTDETECTNAME)) {
                    logEvent(LT_INTERNALWARN, client, ent, "RatBot Detect 2 problem", 0, 0.0, true);
                    break;
                }

                // yes...  detected by long timeout or the normal timeout on detect
                if (!(proxyinfo[client].clientcommand & CCMD_PROBINGDONE)) {
                    if (proxyinfo[client].rbotretries < MAXDETECTRETRIES) {
                        //            proxyinfo[client].clientcommand &= ~CCMD_RATBOTDETECTNAME;
                        addCmdQueue(client, QCMD_TESTRATBOT3, 2 + (3 * random()), 0, 0);
                        proxyinfo[client].rbotretries++;
                        break;
                    }

                    serverLogZBot(ent, client, ZR_RATBOT_NAME);
                }

                proxyinfo[client].clientcommand &= ~CCMD_RATBOTDETECTNAME;
                proxyinfo[client].clientcommand |= CCMD_PROBINGDONE;

                if (displayzbotuser) {
                    unsigned int i;

                    q2a_strncpy(buffer, va("%s\n", zbotuserdisplay), sizeof(buffer)-1);

                    for (i = 0; i < numofdisplays; i++) {
                        gi.bprintf(PRINT_HIGH, buffer, NAME(client));
                    }
                }

                if (customClientCmd[0]) {
                    addCmdQueue(client, QCMD_CUSTOM, 0, 0, 0);
                }

                if (disconnectuser) {
                    raiseSignal(client, SIGNAL_RATBOT_DETECTED);
                }
            } else if (command == QCMD_TESTALIASCMD1) {
                randomString(proxyinfo[client].alias_test_str1, RANDOM_STRING_LENGTH);
                randomString(proxyinfo[client].alias_test_str2, RANDOM_STRING_LENGTH);
                Q_snprintf(buffer, sizeof(buffer), "\nalias %s %s\n", proxyinfo[client].alias_test_str1, proxyinfo[client].alias_test_str2);
                stuffPlayer(ent, buffer);
                proxyinfo[client].clientcommand |= CCMD_WAITFORALIASREPLY1;
                addCmdQueue(client, QCMD_TESTALIASCMD2, 1, 0, NULL);
            } else if (command == QCMD_TESTALIASCMD2) {
                Q_snprintf(buffer, sizeof(buffer), "\n%s\n", proxyinfo[client].alias_test_str1);
                stuffPlayer(ent, buffer);
                proxyinfo[client].alias_deadline = ltime + PROBE_DEADLINE;
                proxyinfo[client].clientcommand |= CCMD_WAITFORALIASREPLY2;
            } else if (command == QCMD_DISPLOGFILE) {
                displayLogFileCont(ent, client, data);
            } else if (command == QCMD_DISPLOGFILELIST) {
                displayLogFileListCont(ent, client, data);
            } else if (command == QCMD_DISPLOGEVENTLIST) {
                displayLogEventListCont(ent, client, data, false);
            } else if (command == QCMD_LOGZBOT) {
                // serverLogZBot() put the reason in the queue entry. The cast
                // is the round trip back out of addCmdQueue()'s unsigned long
                // data slot, which the negative zbotreason_t codes go in
                // through.
                logEvent(LT_ZBOT, client, ent, NULL, (int) data, 0.0, false);
            } else if (command == QCMD_LOGZBOTIMPULSE) {
                int idx = proxyinfo[client].impulse - 169;
                if (0 <= idx && idx <= 7) {
                    logEvent(LT_ZBOTIMPULSES, client, ent, impulsemessages[idx], proxyinfo[client].impulse, 0.0, false);
                }
            } else if (command == QCMD_LOGIMPULSE) {
                logEvent(LT_IMPULSES, client, ent, NULL, proxyinfo[client].impulse, 0.0, false);
            } else if (command == QCMD_CONNECTCMD) {
                if (customClientCmdConnect[0]) {
                    Q_snprintf(buffer, sizeof(buffer), "%s\n", customClientCmdConnect);
                    stuffPlayer(ent, buffer);
                }

                if (customServerCmdConnect[0]) {
                    // copy string across to buffer, replacing %c with client number
                    char *cp = customServerCmdConnect;
                    char *dp = buffer;

                    while (*cp) {
                        if ((*cp == '%') && (tolower(*(cp + 1)) == 'c')) {
                            sprintf(dp, "%d", client);
                            dp += q2a_strlen(dp);
                            cp += 2;
                        } else {
                            *dp++ = *cp++;
                        }
                    }

                    *dp = 0x0;

                    gi.AddCommandString(buffer);
                }
            } else if (command == QCMD_CLEAR) {
                stuffPlayer(ent, "clear\n");
            } else if (command == QCMD_CUSTOM) {
                if (customClientCmd[0]) {
                    Q_snprintf(buffer, sizeof(buffer), "%s\n", customClientCmd);
                    stuffPlayer(ent, buffer);
                }
            } else if ((command == QCMD_DISCONNECT) || (command == QCMD_KICK)) {
                proxyinfo[client].clientcommand |= CCMD_KICKED;
                logEvent(LT_CLIENTKICK, client, ent, str, 0, 0.0, true);
                Q_snprintf(buffer, sizeof(buffer), "\nkick %d\n", client);
                gi.AddCommandString(buffer);
            } else if (command == QCMD_RECONNECT) {
                Q_snprintf(buffer, sizeof(buffer), "\nconnect %s\n", reconnect_address);
                stuffPlayer(ent, buffer);
            } else if (command == QCMD_CLIPTOMAXRATE) {
                Q_snprintf(buffer, sizeof(buffer), "rate %d\n", maxrateallowed);
                stuffPlayer(ent, buffer);
            } else if (command == QCMD_CLIPTOMINRATE) {
                Q_snprintf(buffer, sizeof(buffer), "rate %d\n", minrateallowed);
                stuffPlayer(ent, buffer);
            } else if (command == QCMD_SETUPMAXFPS) {
                stuffPlayer(ent, "set cl_maxfps $cl_maxfps u\n");
                addCmdQueue(client, QCMD_FORCEUDATAUPDATE, 0, 0, 0);
            } else if (command == QCMD_FORCEUDATAUPDATE) {
                if (proxyinfo[client].userinfo.rate) {
                    Q_snprintf(buffer, sizeof(buffer), "set rate %d\nset rate %d\n", proxyinfo[client].userinfo.rate + 1, proxyinfo[client].userinfo.rate);
                    stuffPlayer(ent, buffer);
                }
            } else if (command == QCMD_SETMAXFPS) {
                if (maxfpsallowed) {
                    Q_snprintf(buffer, sizeof(buffer), "cl_maxfps %d\n", maxfpsallowed);
                    stuffPlayer(ent, buffer);
                }
            } else if (command == QCMD_SETMINFPS) {
                if (minfpsallowed) {
                    Q_snprintf(buffer, sizeof(buffer), "cl_maxfps %d\n", minfpsallowed);
                    stuffPlayer(ent, buffer);
                }
            } else if (command == QCMD_DISPBANS) {
                displayNextBan(ent, client, data);
            } else if (command == QCMD_DISPLRCONS) {
                displayNextLRCon(ent, client, data);
            } else if (command == QCMD_DISPFLOOD) {
                displayNextFlood(ent, client, data);
            } else if (command == QCMD_DISPSPAWN) {
                displayNextSpawn(ent, client, data);
            } else if (command == QCMD_DISPVOTE) {
                displayNextVote(ent, client, data);
            } else if (command == QCMD_DISPDISABLE) {
                displayNextDisable(ent, client, data);
            } else if (command == QCMD_DISPCHECKVAR) {
                displayNextCheckvar(ent, client, data);
            } else if (command == QCMD_DISPVPNCACHE) {
                displayNextVPNCache(ent, client, data);
            } else if (command == QCMD_CHECKVARTESTS) {
                checkVariableTest(ent, client, data);
            } else if (command == QCMD_CHANGENAME) {
                Q_snprintf(buffer, sizeof(buffer), "name \"%s\"\n", NAME(client));
                stuffPlayer(ent, buffer);
            } else if (command == QCMD_CHANGESKIN) {
                Q_snprintf(buffer, sizeof(buffer), "skin \"%s\"\n", proxyinfo[client].userinfo.skin);
                stuffPlayer(ent, buffer);
            } else if (command == QCMD_BAN) {
                cprintf_internal(NULL, PRINT_HIGH, "%s: %s\n", NAME(client), proxyinfo[client].buffer);
                cprintf_internal(ent, PRINT_HIGH, "%s: %s\n", NAME(client), proxyinfo[client].buffer);
                logEvent(LT_INTERNALWARN, client, ent, "a queued ban came due (QCMD_BAN)", 0, 0.0, true);
                addCmdQueue(client, QCMD_DISCONNECT, 1, 0, proxyinfo[client].buffer);
            } else if (command == QCMD_DISPCHATBANS) {
                displayNextChatBan(ent, client, data);
            } else if (command == QCMD_STUFFCLIENT) {
                stuffNextLine(ent, client);
            } else if (command == QCMD_AUTHADMINPASS) {
                stuffPlayer(ent, "!setadmin $q2adminpassword\n");
            }
            else if (command == QCMD_AUTHADMIN) {
                stuffPlayer(ent, "!admin $q2adminuser $q2adminpass\n");
            } else if (command == QCMD_AUTHBYPASS) {
                stuffPlayer(ent, "!bypass $clientuser $clientpass\n");
            } else if (command == QCMD_PMODVERTIMEOUT) {
                //no reply? kick the bastard
            } else if (command == QCMD_PRIVATECOMMAND) {
                for (j = 0; j < PRIVATE_COMMANDS; j++) {
                    //check each command, if we didnt get a response log it
                    if (private_commands[j].command[0]) {
                        if (((!proxyinfo[client].private_command_got[j]) && (j < 4)) || ((proxyinfo[client].private_command_got[j]) && (j > 3))) {
                            //log
                            logEvent(LT_PRIVATELOG, client, ent, private_commands[j].command, 0, 0.0, true);

                            //kick on private_command
                            if (private_command_kick) {
                                gi.bprintf(PRINT_HIGH, PRV_KICK_MSG, NAME(client));
                                logEvent(LT_INTERNALWARN, client, ent, "wrong reply to a private command probe", 0, 0.0, true);
                                addCmdQueue(client, QCMD_DISCONNECT, 1, 0, Q2A_PRV_KICK_MSG);
                                //dont want this printed
                                //return false;
                            }
                        }
                    }
                }
            } else if (command == QCMD_PMODVERTIMEOUT_INGAME) {
            } else if (command == QCMD_GL_CHECK) {
            } else if (command == QCMD_SETUPTIMESCALE) {
                stuffPlayer(ent, "set timescale $timescale u\n");
            } else if (command == QCMD_SETTIMESCALE) {
                if (timescaledetect) {
                    q2a_strcpy(buffer, "set timescale 1\n");
                    stuffPlayer(ent, buffer);
                }
            } else if (command == QCMD_SPAMBYPASS) {
                if (proxyinfo[client].bypass_level) {
                    // this is nobody's business, don't spam it
                    /* gi.bprintf(PRINT_HIGH,
                            "%s has logged on without an anti-cheat client "
                            "because of an arrangement\n with the server "
                            "admin.  This is most likely because %s is using "
                            "a linux\n or mac client - contact the server "
                            "admin if you have issues with %s.",
                            NAME(client), NAME(client), NAME(client)); */
                }
            } else if (command == QCMD_GETCMDQUEUE) {
                addCmdQueue(client, QCMD_TESTCMDQUEUE, 5, 0, 0);
                proxyinfo[client].cmdlist_timeout = ltime;
                proxyinfo[client].cmdlist_timeout += 5;
                proxyinfo[client].cmdlist = 1;

                if (!proxyinfo[client].done_server_and_blocklist) {
                    proxyinfo[client].blocklist = random()*(MAX_BLOCK_MODELS - 1);
                    Q_snprintf(buffer, sizeof(buffer), "p_blocklist %i\n", proxyinfo[client].blocklist);
                    stuffPlayer(ent, buffer);
                    randomString(proxyinfo[client].serverip, 15);
                    Q_snprintf(buffer, sizeof(buffer), "p_server %s\n", proxyinfo[client].serverip);
                    stuffPlayer(ent, buffer);
                    //q2ace responds with blahblah %i %s
                }
            } else if (command == QCMD_TESTCMDQUEUE) {
                if (proxyinfo[client].done_server_and_blocklist) {
                    required_cmdlist = 1;
                } else {
                    required_cmdlist = 7;
                }

                if (!proxyinfo[client].cmdlist) {
                    proxyinfo[client].pcmd_noreply_count++;
                    if (proxyinfo[client].pcmd_noreply_count > max_pmod_noreply) {
                        gi.bprintf(PRINT_HIGH, MOD_KICK_MSG, NAME(client), 16);
                        logEvent(LT_INTERNALWARN, client, ent, "no reply to the client mod probe", 0, 0.0, true);
                        addCmdQueue(client, QCMD_DISCONNECT, 1, 0, Q2A_MOD_KICK_MSG);
                    }
                } else if (proxyinfo[client].cmdlist == required_cmdlist) {
                    //all 3 checks came thru fine
                    proxyinfo[client].done_server_and_blocklist = 1;
                } else {
                    logEvent(LT_INTERNALWARN, client, ent, "incomplete reply to the client mod probe", 0, 0.0, true);
                    addCmdQueue(client, QCMD_DISCONNECT, 1, 0, Q2A_MOD_KICK_MSG);
                }
            } else if (command == QCMD_EXECMAPCFG) {
                if (client_map_cfg & CLMAPCFG_SETMAP) {
                    Q_snprintf(buffer, sizeof(buffer), "set map_name %s\n", gmapname);
                    stuffPlayer(ent, buffer);
                }
                if (client_map_cfg & CLMAPCFG_ALL) {
                    Q_snprintf(buffer, sizeof(buffer), "exec cfg/all.cfg\n");
                    stuffPlayer(ent, buffer);
                }
                if (client_map_cfg & CLMAPCFG_EXACT) {
                    Q_snprintf(buffer, sizeof(buffer), "exec cfg/%s.cfg\n", gmapname);
                    stuffPlayer(ent, buffer);
                }
            } else if (command == QCMD_SHOWMOTD) {
                if (motdFilename[0]) {
                    gi.centerprintf(ent, "%s", motd);
                }
            } else if (command == QCMD_RUNVOTECMD) {
                gi.AddCommandString(cmdpassedvote);
            } else if (command == QCMD_TESTTIMESCALE) {
                if (timescaledetect) {
                    randomString(proxyinfo[client].timescale_test_str, RANDOM_STRING_LENGTH);
                    Q_snprintf(buffer, sizeof(buffer), "%s $timescale\n", proxyinfo[client].timescale_test_str);
                    stuffPlayer(ent, buffer);
                    proxyinfo[client].timescale_deadline = ltime + PROBE_DEADLINE;
                    addCmdQueue(client, QCMD_TESTTIMESCALE, 15, 0, 0);
                }
            } else if (command == QCMD_SETUPCL_PITCHSPEED) {
                stuffPlayer(ent, "set cl_pitchspeed $cl_pitchspeed u\n");
                addCmdQueue(client, QCMD_FORCEUDATAUPDATEPS, 0, 0, 0);
            } else if (command == QCMD_FORCEUDATAUPDATEPS) {
                if (proxyinfo[client].userinfo.cl_pitchspeed) {
                    Q_snprintf(buffer, sizeof(buffer), "set cl_pitchspeed %d\nset cl_pitchspeed %d\n", proxyinfo[client].userinfo.cl_pitchspeed + 1, proxyinfo[client].userinfo.cl_pitchspeed);
                    stuffPlayer(ent, buffer);
                }
            } else if (command == QCMD_SETUPCL_ANGLESPEEDKEY) {
                stuffPlayer(ent, "set cl_anglespeedkey $cl_anglespeedkey u\n");
                addCmdQueue(client, QCMD_FORCEUDATAUPDATEAS, 0, 0, 0);
            } else if (command == QCMD_FORCEUDATAUPDATEAS) {
                if (proxyinfo[client].userinfo.cl_anglespeedkey) {
                    Q_snprintf(buffer, sizeof(buffer), "set cl_anglespeedkey %g\nset cl_anglespeedkey %g\n", proxyinfo[client].userinfo.cl_anglespeedkey + 1.0, proxyinfo[client].userinfo.cl_anglespeedkey);
                    stuffPlayer(ent, buffer);
                }
            } else if (command == QCMD_CLIENTVERSION) {
                randomString(proxyinfo[client].version_test, sizeof(proxyinfo[client].version_test));
                Q_snprintf(buffer, sizeof(buffer), "%s $version\n", proxyinfo[client].version_test);
                proxyinfo[client].version_deadline = ltime + PROBE_DEADLINE;
                proxyinfo[client].clientcommand |= CCMD_WAITFORVERSION;
                stuffPlayer(ent, buffer);
            } else if (command == QCMD_FREEZEPLAYER) {
                q2a_memset(&proxyinfo[client].freeze, 0, sizeof(freeze_t));
                proxyinfo[client].freeze.frozen = true;
                proxyinfo[client].freeze.started = ltime;
                if (data > 0) {
                    proxyinfo[client].freeze.thaw = ltime + data;
                }
                cprintf_internal(proxyinfo[client].ent, PRINT_HIGH, "%s", str);
            } else if (command == QCMD_UNFREEZEPLAYER) {
                q2a_memset(&proxyinfo[client].freeze, 0, sizeof(freeze_t));
                cprintf_internal(proxyinfo[client].ent, PRINT_HIGH, "%s", str);
            }

            if (enforce_deadlines) {
                checkClientDeadlines(client);
            }
        } else {
            if (maxdoclients < maxclients->value) {
                maxdoclients++;
            }
        }
    }

    if (client >= maxclients->value) {
        client = -1;
    }
    checkOnVoting();
    httpRunDownloads();

    profile_start(2);
    ge_mod->RunFrame();
    cloudFrame();
    profile_stop_2(2, "mod->G_RunFrame", 0, NULL);

    G_MergeEdicts();

    profile_stop_2(1, "q2admin->G_RunFrame", 0, NULL);
}

/**
 * This is the entry point for the library. It is called by the server when
 * it's trying to load the game library. We will in turn load the actual game
 * library creating the chain:
 *
 *   server <-> q2admin <-> q2mod
 *
 * Neither server nor q2mod will know (or care) we're MITM-ing. The server will
 * call our functions via the function pointers in `game_export_t` and we will
 * act on certain data and then pass the inputs along to the q2mod.
 *
 * The q2mod sees us as the server.
 * The server sees us as the q2mod.
 * We see both for what they are.
 */
q_exported game_export_t *GetGameAPI(game_import_t *import) {
    GAMEAPI *getapi;
    cvar_t *gamelib;

    dllloaded = false;
    gi = *import;

    q2a_strcpy(version, "r");
    q2a_strcat(version, Q2A_COMMIT);

    // real game lib will use these internal functions
    import->bprintf = bprintf_internal;
    import->cprintf = cprintf_internal;
    import->dprintf = dprintf_internal;
    import->AddCommandString = AddCommandString_internal;
    import->Pmove = Pmove_internal;
    import->linkentity = linkentity_internal;
    import->unlinkentity = unlinkentity_internal;

    // The server will call these functions directly
    ge.Init = InitGame;
    ge.Shutdown = ShutdownGame;
    ge.SpawnEntities = SpawnEntities;
    ge.WriteGame = WriteGame;
    ge.ReadGame = ReadGame;
    ge.WriteLevel = WriteLevel;
    ge.ReadLevel = ReadLevel;
    ge.ClientThink = ClientThink;
    ge.ClientConnect = ClientConnect;
    ge.ClientUserinfoChanged = ClientUserinfoChanged;
    ge.ClientDisconnect = ClientDisconnect;
    ge.ClientBegin = ClientBegin;
    ge.ClientCommand = ClientCommand;
    ge.RunFrame = G_RunFrame;
    ge.ServerCommand = ServerCommand;

    serverbindip = gi.cvar("ip", "", 0);
    port = gi.cvar("port", "", 0);
    rcon_password = gi.cvar("rcon_password", "", 0);
    q2aconfig = gi.cvar("q2aconfig", CFGFILE, CVAR_GENERAL);

    // override default config files
    configfile_ban = gi.cvar("q2a_banfile", BANLISTFILE, CVAR_LATCH);
    configfile_bypass = gi.cvar("q2a_bypassfile", BYPASSFILE, CVAR_LATCH);
    configfile_cloud = gi.cvar("q2a_cloudfile", CLOUDFILE, CVAR_LATCH);
    configfile_cvar = gi.cvar("q2a_cvarfile", CHECKVARFILE, CVAR_LATCH);
    configfile_disable = gi.cvar("q2a_disablefile", DISABLEFILE, CVAR_LATCH);
    configfile_flood = gi.cvar("q2a_floodfile", FLOODFILE, CVAR_LATCH);
    configfile_login = gi.cvar("q2a_loginfile", LOGINFILE, CVAR_LATCH);
    configfile_log = gi.cvar("q2a_logfile", LOGLISTFILE, CVAR_LATCH);
    configfile_rcon = gi.cvar("q2a_rconfile", LRCONFILE, CVAR_LATCH);
    configfile_spawn = gi.cvar("q2a_spawnfile", SPAWNFILE, CVAR_LATCH);
    configfile_vote = gi.cvar("q2a_votefile", VOTEFILE, CVAR_LATCH);

    q2adminbantxt = gi.cvar("q2adminbantxt", "", 0);
    q2adminbanremotetxt_enable = gi.cvar("q2adminbanremotetxt_enable", "0", 0);
    q2adminbanremotetxt = gi.cvar("q2adminbanremotetxt_file", "", 0);
    q2adminanticheat_enable = gi.cvar("q2adminanticheat_enable", "0", 0);
    q2adminanticheat_file = gi.cvar("q2adminanticheat_file", "", 0);
    q2adminhashlist_enable = gi.cvar("q2adminhashlist_enable", "0", 0);
    q2adminhashlist_dir = gi.cvar("q2adminhashlist_dir", "", 0);

    gamedir = gi.cvar("game", "baseq2", 0);
    q2a_strncpy(moddir, gamedir->string, sizeof(moddir)-1);

    if (moddir[0] == 0) {
        q2a_strcpy(moddir, "baseq2");
    }

    for (int i = 0; i < PRIVATE_COMMANDS; i++) {
        private_commands[i].command[0] = 0;
    }

    q2a_strcpy(zbotuserdisplay, DEFAULTUSERDISPLAY);
    q2a_strcpy(timescaleuserdisplay, DEFAULTTSDISPLAY);
    q2a_strcpy(modifiedclientmsg, DEFAULTMODIFIEDCLIENTMSG);
    q2a_strcpy(skincrashmsg, DEFAULTSKINCRASHMSG);
    q2a_strcpy(defaultreconnectmessage, DEFAULTRECONNECTMSG);
    q2a_strcpy(defaultBanMsg, DEFAULTBANMSG);
    q2a_strcpy(nameChangeFloodProtectMsg, DEFAULTFLOODMSG);
    q2a_strcpy(skinChangeFloodProtectMsg, DEFAULTSKINFLOODMSG);
    q2a_strcpy(defaultChatBanMsg, DEFAULTCHABANMSG);
    q2a_strcpy(chatFloodProtectMsg, DEFAULTCHATFLOODMSG);
    q2a_strcpy(clientVoteCommand, DEFAULTVOTECOMMAND);
    q2a_strcpy(cl_pitchspeed_kickmsg, DEFAULTCL_PITCHSPEED_KICKMSG);
    q2a_strcpy(cl_anglespeedkey_kickmsg, DEFAULTCL_ANGLESPEEDKEY_KICKMSG);
    q2a_strcpy(lockoutmsg, DEFAULTLOCKOUTMSG);

    adminpassword[0] = 0;
    customServerCmd[0] = 0;
    customClientCmd[0] = 0;
    customClientCmdConnect[0] = 0;
    customServerCmdConnect[0] = 0;

    readCfgFiles();

    if (runmode) {
        loadLogList();
    }

    srand((unsigned) time(NULL));

    zbot_str_start_nl[7] = zbot_str_q2start[7] = '0' + (int) (9.9 * random());
    zbot_str_start_nl[8] = zbot_str_q2start[8] = '0' + (int) (9.9 * random());
    zbot_str_q2e[3] = '0' + (int) (9.9 * random());
    zbot_str_q2e[4] = '0' + (int) (9.9 * random());
    zbot_testchar1 = '0' + (int) (9.9 * random());
    zbot_testchar2 = '0' + (int) (9.9 * random());

    // take cvar first, then gamelibrary from config, then old game.real.ext
    gamelib = gi.cvar("gamelib", (*gamelibrary) ? gamelibrary : DLLNAME, CVAR_LATCH);

    snprintf(dllname, sizeof(dllname), "%s/%s", moddir, gamelib->string);

#if defined(_WIN32) || defined(_WIN64)

    hdll = LoadLibrary(dllname);
    if (hdll == NULL) {
        cprintf_internal(NULL, PRINT_HIGH, "Unable to load %s, trying from baseq2 directory\n", dllname);
        Q_snprintf(dllname, sizeof(dllname), "baseq2/%s", gamelib->string);

        hdll = LoadLibrary(dllname);
        if (hdll == NULL) {
            gi.error("Unable to load game DLL %s\n", dllname);
            return &ge;
        }
    }

    getapi = (GAMEAPI *) GetProcAddress(hdll, "GetGameAPI");
    if (getapi == NULL) {
        FreeLibrary(hdll);
        gi.error("No GetGameApi() entry in DLL %s.\n", dllname);
        return &ge;
    }
#else
    int loadtype;
    loadtype = soloadlazy ? RTLD_LAZY : RTLD_NOW;

    hdll = dlopen(dllname, loadtype);
    if (hdll == NULL) {
        cprintf_internal(NULL, PRINT_HIGH, "Unable to load %s, trying from baseq2 directory\n", dllname);
        Q_snprintf(dllname, sizeof(dllname), "baseq2/%s", gamelib->string);

        hdll = dlopen(dllname, loadtype);
        if (hdll == NULL) {
            gi.error("Unable to load game library %s\n", dllname);
            return &ge;
        }
    }

    getapi = (GAMEAPI *) dlsym(hdll, "GetGameAPI");
    if (getapi == NULL) {
        dlclose(hdll);
        gi.error("No GetGameApi() entry in game library %s.\n", dllname);
        return &ge;
    }
#endif

    cprintf_internal(NULL, PRINT_HIGH, "Q2Admin %s -> %s\n", version, dllname);

    ge_mod = (*getapi)(import);
    dllloaded = true;
    G_MergeEdicts();

    if (runmode) {
        logEvent(LT_SERVERSTART, 0, NULL, NULL, 0, 0.0, true);
    }

    return &ge;
}
