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

int lastClientCmd = -1;

// Projected model wallhack protection list.
block_model block_models[MAX_BLOCK_MODELS] = {
    {"models/items/adrenal/tris.md2"},
    {"models/items/armor/body/tris.md2"},
    {"models/items/armor/combat/tris.md2"},
    {"models/items/armor/jacket/tris.md2"},
    {"models/items/armor/shield/tris.md2"},
    {"models/items/band/tris.md2"},
    {"models/items/invulner/tris.md2"},
    {"models/items/mega_h/tris.md2"},
    {"models/items/quaddama/tris.md2"},
    {"models/objects/rocket/tris.md2"},
    {"models/ctf/strength/tris.md2"},
    {"models/ctf/haste/tris.md2"},
    {"models/ctf/resistance/tris.md2"},
    {"models/ctf/regeneration/tris.md2"},
    {"players/male/flag2.md2"},
    {"players/male/flag1.md2"},
    {"models/objects/grenade2/tris.md2"},
    {"models/weapons/g_machn/tris.md2"},
    {"models/weapons/g_rocket/tris.md2"},
    {"models/weapons/g_hyperb/tris.md2"},
    {"models/weapons/g_shotg/tris.md2"},
    {"models/weapons/g_chain/tris.md2"},
    {"models/weapons/g_rail/tris.md2"},
    {"models/weapons/g_shotg2/tris.md2"},
    {"models/weapons/g_launch/tris.md2"},
    {"models/items/armor/shard/tris.md2"}
};

q2acmd_t q2aCommands[] = {
    // config values
    {
        "adminpassword",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        adminpassword,
        false,
    },
    {
        "ban",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        banRun,
    },
    {
        "banonconnect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &banOnConnect,
        true,
    },
    {
        "chat_stats",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        chatStatsRun,
    },
    {
        "chatban",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        chatbanRun,
    },
    {
        "chatbanning_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &ChatBanning_Enable,
        true,
    },
    {
        "chatbot_min_playtime",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &chatbot_min_playtime,
        false,
    },
    {
        "chatbot_min_words",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &chatbot_min_words,
        false,
    },
    {
        "chatbot_words_per_mile",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &chatbot_words_per_mile,
        false,
    },
    {
        "chatbot_words_per_shot",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &chatbot_words_per_shot,
        false,
    },
    {
        "chatfloodprotect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        true,
        chatFloodProtectRun,
        chatFloodProtectInit,
    },
    {
        "chatfloodprotectmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        chatFloodProtectMsg,
        true,
    },
    {
        "checkclientipaddress",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &checkClientIpAddress,
        false,
    },
    {
        "checkvarcmd",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        checkvarcmdRun,
    },
    {
        "checkvardel",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        checkvarDelRun,
    },
    {
        "checkvarcmds_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &checkvarcmds_enable,
        true,
    },
    {
        "checkvar_poll_time",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &checkvar_poll_time,
        false,
        checkvar_poll_timeRun,
        checkvar_poll_timeInit,
    },
    {
        "clearlogfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        clearlogfileRun,
    },
    {
        "clientchatfloodprotect",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        true,
        clientchatfloodprotectRun,
    },
    {
        "clientremindtimeout",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &clientRemindTimeout,
        false,
    },
    {
        "clientsidetimeout",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &clientsidetimeout,
        false,
        clientsidetimeoutRun,
        clientsidetimeoutInit,
    },
    {
        "clientvotecommand",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        clientVoteCommand,
        true,
    },
    {
        "clientvotetimeout",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &clientVoteTimeout,
        true,
    },
    {
        "cloud",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        cloudRun,
    },
    {
        "cloud_flags",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &cloud_config.flags,
        false,
    },
    {
        "cloud_cmd_teleport",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.cmd_teleport,
        false,
    },
    {
        "cloud_cmd_invite",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.cmd_invite,
        false,
    },
    {
        "cloud_cmd_seen",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.cmd_seen,
        false,
    },
    {
        "cloud_cmd_whois",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.cmd_whois,
        false,
    },
    {
        "cloud_dns",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.dns,
        false,
    },
    {
        "cloud_enabled",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &cloud_config.enabled,
        false,
    },
    {
        "cloud_address",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.address,
        false,
    },
    {
        "cloud_port",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &cloud_config.port,
        false,
    },
    {
        "cloud_encryption",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &cloud_config.encryption,
        false,
    },
    {
        "cloud_publickey",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.public,
        false,
    },
    {
        "cloud_privatekey",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.private,
        false,
    },
    {
        "cloud_serverkey",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.serverkey,
        false,
    },
    {
        "cloud_uuid",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cloud_config.uuid,
        false,
    },
    {
        "cloud_connect",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        cloudConnectRun,
    },
    {
        "cloud_disconnect",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        cloudDisconnectRun,
    },
    {
        "cloud_reconnect",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        cloudReconnectRun,
    },
    {
        "client_map_cfg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &client_map_cfg,
        false,
    },
    {
        "cl_anglespeedkey_display",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &cl_anglespeedkey_display,
        false,
    },
    {
        "cl_anglespeedkey_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &cl_anglespeedkey_enable,
        false,
        cl_anglespeedkey_enableRun,
    },
    {
        "cl_anglespeedkey_kick",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &cl_anglespeedkey_kick,
        false,
    },
    {
        "cl_anglespeedkey_kickmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cl_anglespeedkey_kickmsg,
        false,
    },
    {
        "cl_pitchspeed_display",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &cl_pitchspeed_display,
        false,
    },
    {
        "cl_pitchspeed_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &cl_pitchspeed_enable,
        false,
        cl_pitchspeed_enableRun,
    },
    {
        "cl_pitchspeed_kick",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &cl_pitchspeed_kick,
        false,
    },
    {
        "cl_pitchspeed_kickmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        cl_pitchspeed_kickmsg,
        false,
    },
    {
        "connectfloodcmd",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        connectFloodCmd,
        false,
    },
    {
        "connectfloodprotect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        connectFloodProtectRun,
        connectFloodProtectInit
    },
    {
        "connectfloodprotectmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        connectFloodProtectMsg,
        false,
    },
    {
        "connectfloodreleasecmd",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        connectFloodReleaseCmd,
        true,
    },
    {
        "consolechat_disable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &consolechat_disable,
        true,
    },
    {
        "consolelog_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &consolelog_enable,
        true,
    },
    {
        "consolelog_pattern",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &consolelog_pattern,
        false,
    },
    {
        "customclientcmd",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        customClientCmd,
        false,
    },
    {
        "customclientcmdconnect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        customClientCmdConnect,
        false,
    },
    {
        "customservercmd",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        customServerCmd,
        false,
    },
    {
        "customservercmdconnect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        customServerCmdConnect,
        true,
    },
    {
        "cvarset",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        true,
        cvarsetRun,
    },
    {
        "defaultbanmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        defaultBanMsg,
        true,
    },
    {
        "defaultchatbanmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        defaultChatBanMsg,
        true,
    },
    {
        "defaultreconnectmessage",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        defaultreconnectmessage,
        false,
    },
    {
        "delban",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        delbanRun,
    },
    {
        "delchatban",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        delchatbanRun,
    },
    {
        "disablecmd",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        disablecmdRun,
    },
    {
        "disablecmds_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &disablecmds_enable,
        true,
    },
    {
        "disabledel",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        disableDelRun,
    },
    {
        "disconnectuser",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &disconnectuser,
        true,
    },
    {
        "displayimpulses",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &displayimpulses,
        true,
    },
    {
        "displaylogfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        displaylogfileRun,
    },
    {
        "displaynamechange",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &displaynamechange,
        false,
    },
    {
        "dopversion",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &dopversion,
        false,
    },
    {
        "do_franck_check",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &do_franck_check,
        false
    },
    {
        "do_vid_restart",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &do_vid_restart,
        false,
    },
    {
        "displayzbotuser",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &displayzbotuser,
        true,
    },
    {
        "floodcmd",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        floodcmdRun,
    },
    {
        "flooddel",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        floodDelRun,
    },
    {
        "freeze",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        freezeRun,
    },
    {
        "flush_logs",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        flushLogsRun,
    },
    {
        "enforce_deadlines",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &enforce_deadlines,
        false,
    },
    {
        "entity_classname_offset",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &entity_classname_offset,
        false,
    },
    {
        "extendedsay_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &extendedsay_enable,
        true,
    },
    {
        "filternonprintabletext",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &filternonprintabletext,
        false,
    },
    {
        "fpsfloodexempt",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &fpsFloodExempt,
        true,
    },
    {
        "framesperprocess",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &framesperprocess,
        false,
    },
    {
        "gamemaptomap",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &gamemaptomap,
        false,
    },
	{
        "gamelibrary",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        gamelibrary,
        true,
    },
    {
        "gl_driver_check",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &gl_driver_check,
        true,
    },
    {
        "gl_driver_max_changes",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &gl_driver_max_changes,
        true,
    },
    {
        "hackuserdisplay",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        modifiedclientmsg,
        true,
    },
    {
        "http_cacert_path",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        http_cacert_path,
        false,
    },
    {
        "http_debug",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &http_debug,
        false,
    },
    {
        "http_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &http_enable,
        false,
    },
    {
        "http_verifyssl",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &http_verifyssl,
        false,
    },
    {
        // both a value getter/setter and a command!
        "impulsestokickon",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &impulsesToKickOn,
        false,
        impulsesToKickOnRun,
        impulsesToKickOnInit
    },
    {
        "inverted_command1",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &private_commands[4].command,
        false,
    },
    {
        "inverted_command2",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &private_commands[5].command,
        false,
    },
    {
        "inverted_command3",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &private_commands[6].command,
        false,
    },
    {
        "inverted_command4",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &private_commands[7].command,
        false,
    },
    {
        "ip",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        ipRun
    },
    {
        "ip_limit",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &ip_limit,
        true,
        ipLimitRun,
        ipLimitInit
    },
    {
        "ip_limit_vpn",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &ip_limit_vpn,
        true,
        ipLimitVPNRun,
        ipLimitVPNInit
    },
    {
        "ipbanning_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &IPBanning_Enable,
        true,
    },
    {
        "kick",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        kickRun
    },
    {
        "kickonnamechange",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &kickOnNameChange,
        false,
    },
    {
        "listbans",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        listbansRun,
    },
    {
        "listchatbans",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        listchatbansRun,
    },
    {
        "listcheckvar",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        listcheckvarsRun,
    },
    {
        "listdisable",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        listdisablesRun,
    },
    {
        "listfloods",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        listfloodsRun,
    },
    {
        "listlrcons",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        listlrconsRun,
    },
    {
        "listspawns",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        listspawnsRun,
    },
    {
        "listvotes",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        listvotesRun,
    },
    {
        // getter/setter and command
        "lock",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &lockDownServer,
        true,
        lockDownServerRun,
    },
    {
        "lockoutmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        lockoutmsg,
        false,
    },
    {
        "logevent",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        logeventRun,
    },
    {
        "logfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        logfileRun,
    },
    {
        "lrcon",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        lrconRun,
    },
    {
        "lrcondel",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        lrconDelRun,
    },
    {
        "lrcon_timeout",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &lrcon_timeout,
        false,
    },
    {
        "mapcfgexec",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &mapcfgexec,
        true,
    },
    {
        "maxclientsperframe",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &maxclientsperframe,
        false,
    },
    {
        // getter/setter and command
        "maxfps",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &maxfpsallowed,
        true,
        maxfpsallowedRun,
        maxfpsallowedInit,
    },
    {
        "maxmsglevel",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &maxMsgLevel,
        false,
    },
    {
        // getter/setter and command
        "maxrate",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &maxrateallowed,
        true,
        maxrateallowedRun,
    },
    {
        "max_pmod_noreply",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &max_pmod_noreply,
        false,
    },
    {
        // getter/setter and command
        "minfps",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &minfpsallowed,
        true,
        minfpsallowedRun,
        minfpsallowedInit,
    },
    {
        // getter/setter and command
        "minrate",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &minrateallowed,
        true,
        minrateallowedRun,
    },
    {
        "msec_max_allowed",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &(msec.max_allowed),
        false,
    },
    {
        "msec_max_violations",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &(msec.max_violations),
        false,
    },
    {
        "msec_min_required",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &(msec.min_required),
        false,
    },
    {
        "msec_timespan",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &(msec.timespan),
        false,
    },
    {
        "mute",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        muteRun,
    },
    {
        "namechangefloodprotect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        NULL,
        false,
        nameChangeFloodProtectRun,
        nameChangeFloodProtectInit,
    },
    {
        "namechangefloodprotectmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        nameChangeFloodProtectMsg,
        false,
    },
    {
        "nickbanning_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &NickBanning_Enable,
        true,
    },
    {
        "numofdisplays",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &numofdisplays,
        false,
    },
    {
        "private_command1",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &private_commands[0].command,
        false,
    },
    {
        "private_command2",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &private_commands[1].command,
        false,
    },
    {
        "private_command3",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &private_commands[2].command,
        false,
    },
    {
        "private_command4",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &private_commands[3].command,
        false,
    },
    {
        "private_command_kick",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &private_command_kick,
        false,
    },
    {
        "proxy_bwproxy",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &proxy_bwproxy,
        false,
    },
    {
        "proxy_nitro2",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &proxy_nitro2,
        false,
    },
    {
        "q2adminrunmode",
        CMDCTX_CFGFILE,
        CMDTYPE_NUMBER,
        &runmode,
        false,
    },
    {
        "q2a_command_check",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &q2a_command_check,
        false,
    },
    {
        "q2a_developer",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &q2a_developer,
        false,
    },
    {
        "randomwaitreporttime",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &randomwaitreporttime,
        false,
    },
    {
        "rcon_random_password",
        CMDCTX_CFGFILE,
        CMDTYPE_LOGICAL,
        &rcon_random_password,
        false,
    },
    {
        "rcon_insecure",
        CMDCTX_CFGFILE,
        CMDTYPE_LOGICAL,
        &rcon_insecure,
        false,
    },
    {
        "reconnect_address",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        reconnect_address,
        true,
    },
    {
        "reconnect_checklevel",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &reconnect_checklevel,
        false,
    },
    {
        "reconnect_time",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &reconnect_time,
        false,
    },
    {
        "reloadanticheatlist",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        acReloadExceptions,
    },
    {
        "reloadbanfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadbanfileRun,
    },
    {
        "reloadexceptionlist",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        acReloadExceptions,
    },
    {
        "reloadcheckvarfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadCheckVarFileRun,
    },
    {
        "reloaddisablefile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadDisableFileRun,
    },
    {
        "reloadfloodfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadFloodFileRun,
    },
    {
        "reloadhashlist",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadhashlistRun,
    },
    {
        "reloadloginfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadLoginFileRun,
    },
    {
        "reloadlrconfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadlrconfileRun,
    },
    {
        "reloadspawnfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadSpawnFileRun,
    },
    {
        "reloadvotefile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        reloadVoteFileRun,
    },
    {
        "reloadwhoisfile",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        whoisReloadFileRun,
    },
    {
        "resetrcon",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        lrcon_reset_rcon_password,
    },
    {
        "say_group",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        sayGroupRun,
    },
    {
        "say_group_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &say_group_enable,
        true,
    },
    {
        "say_person",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        sayPersonRun,
    },
    {
        "say_person_low",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        sayPersonLowRun,
    },
    {
        "say_person_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &say_person_enable,
        true,
    },
    {
        "serverinfoenable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &serverinfoenable,
        false,
    },
    {
        "serverip",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        serverip,
        true,
    },
    {
        "setadmin",
        CMDCTX_CLIENTCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        setadminRun
    },
    {
        // getter/setter and command
        "setmotd",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        motdFilename,
        true,
        motdRun,
    },
    {
        "signal_score_threshold",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &signal_score_threshold,
        true,
    },
    {
        "signal_weight",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        NULL,
        true,
        signalWeightRun,
        signalWeightInit
    },
    {
        "signaladd",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        signaladdRun
    },
    {
        "signals",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        signalsRun
    },
    {
        "skinchangefloodprotect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        NULL,
        false,
        skinChangeFloodProtectRun,
        skinChangeFloodProtectInit
    },
    {
        "skinchangefloodprotectmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        skinChangeFloodProtectMsg,
        false,
    },
    {
        "skincrashmsg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        skincrashmsg,
        false,
    },
    {
        "snapfire_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &snapfire_enable,
        true,
    },
    {
        "snapfire_min_snap_deg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &snapfire_min_snap_deg,
        false,
    },
    {
        "snapfire_off_crosshair_deg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &snapfire_off_crosshair_deg,
        false,
    },
    {
        "soloadlazy",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &soloadlazy,
        false,
    },
    {
        "spawncmd",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        spawncmdRun
    },
    {
        "spawndel",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        spawnDelRun
    },
    {
        "spawnentities_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &spawnentities_enable,
        true,
    },
    {
        "spawnentities_internal_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &spawnentities_internal_enable,
        true,
    },
    {
        "speedbot_check_type",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &speedbot_check_type,
        false,
    },
    {
        "startup_attempts",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &startup_attempts,
        false,
    },
    {
        "stifle",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        stifleRun
    },
    {
        "stuff",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        stuffClientRun,
    },
    {
        "swap_attack_use",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &swap_attack_use,
        false,
    },
    {
        "testplayer",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        testPlayerRun
    },
    {
        "timers_active",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &timers_active,
        false,
    },
    {
        "timers_max_seconds",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &timers_max_seconds,
        false,
    },
    {
        "timers_min_seconds",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &timers_min_seconds,
        false,
    },
    {
        "timescaledetect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &timescaledetect,
        true,
    },
    {
        "timescaleuserdisplay",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        timescaleuserdisplay,
        true,
    },
    {
        "track_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &track_enable,
        true,
    },
    {
        "track_min_motion_deg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &track_min_motion_deg,
        false,
    },
    {
        "track_tight_deg",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &track_tight_deg,
        false,
    },
    {
        "unfreeze",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        unfreezeRun
    },
    {
        "unstifle",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        unstifleRun
    },
    {
        "userinfo_proxy",
        CMDCTX_CFGFILE,
        CMDTYPE_LOGICAL,
        &userinfoProxy,
        true,
    },
    {
        "userinfochange_count",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &UserinfoChangeCount,
        false,
    },
    {
        "userinfochange_time",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &UserinfoChangeTime,
        false,
    },
    {
        "version",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        versionRun
    },
    {
        "versionbanning_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &VersionBanning_Enable,
        true,
    },
    {
        "votecmd",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        votecmdRun
    },
    {
        "voteclientmaxvotes",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &clientMaxVotes,
        true,
    },
    {
        "voteclientmaxvotetimeout",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &clientMaxVoteTimeout,
        true,
    },
    {
        "votecountnovotes",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &votecountnovotes,
        true,
    },
    {
        "votedel",
        CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        voteDelRun
    },
    {
        "voteminclients",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &voteminclients,
        true,
    },
    {
        "votepasspercent",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &votepasspercent,
        true,
    },
    {
        "vote_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &vote_enable,
        true,
    },
    {
        "vpncache",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        vpnCacheRun,
    },
    {
        "vpncacheload",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        vpnCacheLoadRun,
    },
    {
        "vpncacheprune",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        vpnCachePruneRun,
    },
    {
        "vpncachesave",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        vpnCacheSaveRun,
    },
    {
        "vpnusers",
        CMDCTX_SERVERCONSOLE,
        CMDTYPE_COMMAND,
        NULL,
        false,
        vpnUsersRun,
    },
    {
        "vpn_api_host",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &vpn_api_host,
        false,
    },
    {
        "vpn_api_path",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &vpn_api_path,
        false,
    },
    {
        "vpn_cache_file",
        CMDCTX_CFGFILE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &vpn_cache_file,
        false,
    },
    {
        "vpn_cache_probe",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &vpn_cache_probe,
        false,
    },
    {
        "vpn_cache_size",
        CMDCTX_CFGFILE, // Only allocates memory at InitGame: can only be read from config
        CMDTYPE_NUMBER,
        &vpn_cache_size,
        false,
    },
    {
        "vpn_cache_ttl",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &vpn_cache_ttl,
        false,
    },
    {
        "vpn_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &vpn_enable,
        true,
    },
    {
        "vpn_ignorelist",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        &vpn_ignorelist,
        true,
    },
    {
        "whois_active",
        CMDCTX_CFGFILE, // Only allocates memory at InitGame: can only be read from config
        CMDTYPE_NUMBER,
        &whois_active,
        false,
    },
    {
        "zbc_enable",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &zbc_enable,
        true,
    },
    {
        "zbc_jittermax",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &zbc_jittermax,
        false,
    },
    {
        "zbc_jittermove",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &zbc_jittermove,
        false,
    },
    {
        "zbc_jittertime",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &zbc_jittertime,
        false,
    },
    {
        "zbotdetect",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_LOGICAL,
        &zbotdetect,
        true,
    },
    {
        "zbotdetectactivetimeout",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_NUMBER,
        &zbotdetectactivetimeout,
        false,
    },
    {
        "zbotuserdisplay",
        CMDCTX_CFGFILE | CMDCTX_CLIENTCONSOLE | CMDCTX_SERVERCONSOLE,
        CMDTYPE_STRING,
        zbotuserdisplay,
        true,
    },
};

char mutedText[8192] = "";

// Set while the mod runs a server console command (ServerCommand()), so
// dprintf_internal() knows its output answers that command.
static bool inServerCommand;

/**
 * dprintf is for printf-style formatted debug printing to the server console.
 *
 * Called when the real game library calls gi.dprintf(), does some stuff on
 * the input and then sends the result to the real dprintf() from the server.
 *
 * Checks if it's a chat mmessage (has player name prepended) and filters if
 * instructed to, checks for mutes, flood protection and also checks for and
 * filters non-printable characters if instructed to.
 */
void dprintf_internal(char *fmt, ...) {
    char cbuffer[8192];
    va_list arglist;
    int clienti = lastClientCmd;

    // convert to string
    va_start(arglist, fmt);
    Q_vsnprintf(cbuffer, sizeof(cbuffer), fmt, arglist);
    va_end(arglist);

    if (runmode == 0 || !proxyinfo) {
        gi.dprintf("%s", cbuffer);
        return;
    }

    if (clienti == -1) {
        unsigned int i;

        if (maxclients) {
            for (i = 0; i < maxclients->value; i++) {
                if (proxyinfo[i].inuse
                        && startContains(cbuffer, NAME(i))) {
                    if (q2a_strstr(cbuffer, proxyinfo[i].lastcmd)) {
                        if (consolechat_disable) {
                            return;
                        }

                        clienti = i;
                        break;
                    }
                }
            }
        }
    } else if (((proxyinfo[clienti].inuse
            && !q2a_strstr(cbuffer, NAME(clienti)))
            || !q2a_strstr(cbuffer, proxyinfo[clienti].lastcmd))) {
        clienti = -1;
    } else if (consolechat_disable
            && q2a_strstr(cbuffer, proxyinfo[clienti].lastcmd)) {
        return;
    }

    if (clienti != -1) {
        if (checkForMute(clienti, getEnt((clienti + 1)), true)) {
            Q_strlcpy(mutedText, cbuffer, sizeof(mutedText));
            return;
        }

        mutedText[0] = 0;

        logEvent(LT_CHAT, clienti, getEnt((clienti + 1)), cbuffer, 0, 0.0, false);
    }

    if (filternonprintabletext) {
        char *cp = cbuffer;

        while (*cp) {
            if (!isprint(*cp) && *(cp + 1) != 0) {
                *cp = ' ';
            }

            cp++;
        }
    }
    gi.dprintf("%s", cbuffer);
    // the cloud console sends commands like "sv ..." and should see their
    // output; other debug prints would only be noise there
    if (inServerCommand && clienti == -1) {
        cloudPrint(PRINT_HIGH, cbuffer);
    }
    if (clienti != -1 && (floodinfo.chatFloodProtect || proxyinfo[clienti].floodinfo.chatFloodProtect)) {
        if (checkForFlood(clienti)) {
            return;
        }
    }
}

/**
 * cprintf is for printf-style formatted client printing. Used for printing
 * strings to the player's client (on screen and in the console. Supplying a
 * NULL edict_t arg will send the print to the server console instead of a
 * player.
 *
 * Called when the real game library calls gi.cprintf(), and directly by
 * q2admin's own code in place of gi.cprintf(): the forwarding to the Cloud
 * Admin console below is the whole reason, so that an "sv !..." command's
 * answer reaches an admin watching the web console and not just the server's.
 * Three sets of calls stay on gi.cprintf(): the two in here, which would be
 * infinite recursion; the "[cloud] " printers in g_cloud.c, which would loop
 * through the outgoing queue (see cloudPrintf()); and q2admin's own PRINT_CHAT
 * relays, which are messages between players rather than command output - they
 * would be counted into the sender's chat statistics and logged as LT_CHAT a
 * second time, on top of the engine's own echo of the same text.
 *
 * ent          = the client entity to send the print to
 * printlevel   = how the client should handle it
 *   PRINT_HIGH for important stuff like chats (plays a sound, emphasized)
 *   PRINT_MED for obituaries
 *   PRINT_LOW for pickups
 * fmt          = the printf style format
 */
void cprintf_internal(edict_t *ent, int printlevel, char *fmt, ...) {
    char cbuffer[8192];
    va_list arglist;
    char *cp;
    int clienti = lastClientCmd;

    va_start(arglist, fmt);
    Q_vsnprintf(cbuffer, sizeof(cbuffer), fmt, arglist);
    va_end(arglist);

    if (runmode == 0) {
        // gi.cprintf(), not cprintf_internal(): this is the function
        gi.cprintf(ent, printlevel, "%s", cbuffer);
        return;
    }

    if (q2a_strcmp(mutedText, cbuffer) == 0) {
        return;
    }

    if (printlevel == PRINT_CHAT && clienti == -1) {
        unsigned int i;

        for (i = 0; i < maxclients->value; i++) {
            if (proxyinfo[i].inuse && startContains(cbuffer, NAME(i))) {
                if (q2a_strstr(cbuffer, proxyinfo[i].lastcmd)) {
                    if (consolechat_disable) {
                        return;
                    }

                    clienti = i;
                    break;
                }
            }
        }
    }

    if (printlevel == PRINT_CHAT && clienti != -1 && consolechat_disable && q2a_strstr(cbuffer, proxyinfo[clienti].lastcmd)) {
        return;
    }

    if (printlevel == PRINT_CHAT && clienti != -1) {
        if (checkForMute(clienti, getEnt((clienti + 1)), (ent == NULL))) {
            return;
        }
    }

    if (printlevel == PRINT_CHAT && filternonprintabletext) {
        cp = cbuffer;

        while (*cp) {
            if (!isprint(*cp) && *(cp + 1) != 0) {
                *cp = ' ';
            }
            cp++;
        }
    }

    if (printlevel == PRINT_CHAT && ent == NULL) {
        if (clienti == -1) {
            logEvent(LT_CHAT, 0, 0, cbuffer, 0, 0.0, false);
        } else {
            logEvent(LT_CHAT, clienti, getEnt((clienti + 1)), cbuffer, 0, 0.0, false);

            chatstats_t *chat = &proxyinfo[clienti].chat_stats;
            chat->printchars += strlen(cbuffer) - 1; // don't count the trailing \n
            chat->chatrate = chat->printchars / (ltime - proxyinfo[clienti].enteredgame);

            // Feed the chat side of the words-per-activity metrics. A player
            // talks while getting on with the game, so their chat is spread
            // across the ground they cover and the shots they take; a chatbot
            // racks up words against neither, which those ratios separate out
            // in a way a plain rate-per-second can't - a slow, steady spammer
            // stays under the flood limits but still isn't playing.
            chat->words += wordCount(cbuffer);
            updateChatStats(clienti);

            Q_strlcpy(chat->last[chat->last_index], cbuffer, MAX_CHAT_CHARS);
            if (chat->last_index == (MSG_SAVE_COUNT - 1)) {
                chat->last_index = -1;
            }
            chat->last_index++;
        }
    }

    // only works if we're a dedicated server
    if (ent == NULL) {
        cloudPrint(printlevel, cbuffer);	// send the one for the server console
    }

    // likewise the engine's, not this function again
    gi.cprintf(ent, printlevel, "%s", cbuffer);

    if (printlevel == PRINT_CHAT && clienti != -1 && ent == NULL && (floodinfo.chatFloodProtect || proxyinfo[clienti].floodinfo.chatFloodProtect)) {
        if (checkForFlood(clienti)) {
            return;
        }
    }
}

/**
 * bprintf is for printf-style formatted broadcast printing. It will send the
 * print string to all players connected to the server.
 *
 * Called when real game library calls gi.bprintf()
 *
 * printlevel   = how the client should handle it
 *   PRINT_HIGH for important stuff like chats (plays a sound, emphasized)
 *   PRINT_MED for obituaries
 *   PRINT_LOW for pickups
 * fmt          = the printf style format
 */
void bprintf_internal(int printlevel, char *fmt, ...) {
    char cbuffer[8192];
    va_list arglist;
    int clienti = lastClientCmd;

    // convert to string
    va_start(arglist, fmt);
    Q_vsnprintf(cbuffer, sizeof(cbuffer), fmt, arglist);
    va_end(arglist);
	
    if (runmode == 0) {
        gi.bprintf(printlevel, "%s", cbuffer);
        return;
    }

    // scrap obituaries for frags to send to remote admin server
    if (printlevel == PRINT_MEDIUM ||printlevel == PRINT_HIGH) {
        /**
         * There doesn't seem to be a way of getting the means-of-death
         * for a frag. I've hijacked all player entities' *die() function
         * pointer to capture when a frag happens, but it only give you
         * the victim and attacker edicts. Since edict_s is game-specific,
         * we can't even figure out what gun the attacker is holding at
         * frag-time because we don't know the offset for the weapon gitem_t
         * in the client structure.
         *
         * We can scrape the obituary here, but that requires comparing text,
         * which again is game-specific and could be anything. Not only that,
         * but by doing it here, we can't pinpoint the actual victim and attacker,
         * we have to match by comparing names, and if more than 1 player has
         * the same name (which is allowed) we'll never know who is who.
         *
         * So which is better? Getting a basic idea of means-of-death but
         * possibly not knowing who it applies to, or knowing definitely who
         * fragged who, but not how?
         *
         * -claire (Dec. 22, 2019)
         */
        cloudPrint(printlevel, cbuffer);
    }

    if (q2a_strcmp(mutedText, cbuffer) == 0) {
        return;
    }

    if (printlevel == PRINT_CHAT && clienti == -1) {
        unsigned int i;

        for (i = 0; i < maxclients->value; i++) {
            if (proxyinfo[i].inuse && startContains(cbuffer, NAME(i))) {
                if (q2a_strstr(cbuffer, proxyinfo[i].lastcmd)) {
                    clienti = i;
                    break;
                }
            }
        }
    }

    if (printlevel == PRINT_CHAT && clienti != -1) {
        if (checkForMute(clienti, getEnt((clienti + 1)), true)) {
            return;
        }
    }

    if (printlevel == PRINT_CHAT) {
        if (filternonprintabletext) {
            char *cp = cbuffer;

            while (*cp) {
                if (!isprint(*cp) && *(cp + 1) != 0) {
                    *cp = ' ';
                }
                cp++;
            }
        }

        if (clienti == -1) {
            logEvent(LT_CHAT, 0, 0, cbuffer, 0, 0.0, false);
        } else {
            logEvent(LT_CHAT, clienti, getEnt((clienti + 1)), cbuffer, 0, 0.0, false);
        }
    }

    gi.bprintf(printlevel, "%s", cbuffer);

    if (printlevel == PRINT_CHAT && clienti != -1 && (floodinfo.chatFloodProtect || proxyinfo[clienti].floodinfo.chatFloodProtect)) {
        if (checkForFlood(clienti)) {
            return;
        }
    }
}

/**
 * Add a command to execute to the server's command buffer.
 *
 * Called when the upstream game library calls gi.addcommandstring()
 *
 * Handles gamemap<->map command auto-conversion
 * Forces server to load map-specific configs before changing map
 *   `mapcfg/{mapname}-end.cfg`
 *   `{mapname}-pre.cfg`
 *
 */
void AddCommandString_internal(char *text) {
    char *str;
    bool mapChangeFound = false;

    if (runmode == 0) {
        gi.AddCommandString(text);
        return;
    }

    // The rewrite below sizes its copy from the length of text while writing
    // into buffer, so a command that doesn't fit would run past the end of
    // it. Nothing the mod sends is anywhere near 64KB, but the copy has no
    // bound of its own, so the conversion is skipped rather than trusted.
    if (gamemaptomap && q2a_strlen(text) < sizeof(buffer)) {
        // check for gamemap in string.
        q2a_strncpy(buffer, text, sizeof(buffer)-1);
        upperCase(buffer);

        str = q2a_strstr(buffer, "GAMEMAP");

        // double check the string is correct
        if (str && (str == buffer || *(str - 1) == ' ') && *(str + 7) == ' ') {
            // change to a map command
            if (str != buffer) {
                q2a_memcpy(buffer, text, str - buffer);
            }
            q2a_memcpy(str, text + ((str + 4) - buffer), q2a_strlen(text) - ((str + 4) - buffer) + 1);
            text = buffer;
        }
    }

    Q_strlcpy(buffer, text, sizeof(buffer));
    upperCase(buffer);

    str = q2a_strstr(buffer, "GAMEMAP");
    if (str && (str == buffer || *(str - 1) == ' ') && *(str + 7) == ' ') {
        // gamemap found, find map name
        str += 7;
        while (*str == ' ') {
            str++;
        }
        if (*str == '\"') {
            str++;
            str = text + (str - buffer);
            mapChangeFound = true;
        }
    } else {
        str = q2a_strstr(buffer, "MAP");

        if (str && (str == buffer || *(str - 1) == ' ') && *(str + 3) == ' ') {
            // map found, find map name
            str += 3;
            while (*str == ' ') {
                str++;
            }
            if (*str == '\"') {
                str++;
                str = text + (str - buffer);
                mapChangeFound = true;
            }
        }
    }

    if (mapChangeFound) {
        if (mapcfgexec) {
            char *nameBuffer;

            q2a_strncpy(buffer, "exec mapcfg/", sizeof(buffer)-1);
            q2a_strcat(buffer, gmapname);
            q2a_strcat(buffer, "-end.cfg\n");
            gi.AddCommandString(buffer);

            q2a_strncpy(buffer, "exec ", sizeof(buffer)-1);
            nameBuffer = buffer + q2a_strlen(buffer);
            while (*str && *str != '\"') {
                *nameBuffer++ = *str++;
            }
            *nameBuffer = 0;
            q2a_strcat(buffer, "-pre.cfg\n");
            gi.AddCommandString(buffer);
        }

        // force all clients to report if map changes
        uint32_t i;
        for (i=0; i<cloud.maxclients; i++) {
            if (proxyinfo[i].inuse) {
                proxyinfo[i].remote_reported = 0;
            }
        }
    }
    gi.AddCommandString(text);
}

char argtext[2048];

/**
 * Fetch the entire set of args as a single string, remove beginning and ending
 * quotes.
 *
 * Called by a bunch of funcs in g_cmd.c and a few in g_flood.c
 */
char *getArgs(void) {
    char *p;

    p = gi.args();
    q2a_strncpy(argtext, p, sizeof(argtext)-1);
    p = argtext;
    if (*p == '"') {
        p++;
        p[q2a_strlen(p) - 1] = 0;
    }
    return p;
}

/**
 * Figure out what kind of args (string, numeric, boolean) a command has and
 * store it appropriately.
 *
 * Boolean values can be 1/0, yes/no, y/n, true (case insensitive)
 */
void processCommand(int cmdidx, int startarg, edict_t *ent) {
    // save value
    if (gi.argc() > startarg) {
        switch (q2aCommands[cmdidx].cmdtype) {
            case CMDTYPE_LOGICAL:
                *((bool *) q2aCommands[cmdidx].datapoint) = getLogicalValue(gi.argv(startarg));
                break;
            case CMDTYPE_NUMBER:
                *((int *) q2aCommands[cmdidx].datapoint) = q2a_atoi(gi.argv(startarg));
                break;
            case CMDTYPE_STRING:
                processString(q2aCommands[cmdidx].datapoint, gi.argv(startarg), 255, 0);
                break;
        }
    }

	// show value
    switch (q2aCommands[cmdidx].cmdtype) {
        case CMDTYPE_LOGICAL:
            cprintf_internal(ent, PRINT_HIGH, "%s = %s\n", q2aCommands[cmdidx].cmdname, *((bool *) q2aCommands[cmdidx].datapoint) ? "Yes" : "No");
            break;
        case CMDTYPE_NUMBER:
            cprintf_internal(ent, PRINT_HIGH, "%s = %d\n", q2aCommands[cmdidx].cmdname, *((int *) q2aCommands[cmdidx].datapoint));
            break;
        case CMDTYPE_STRING:
            cprintf_internal(ent, PRINT_HIGH, "%s = \"%s\"\n", q2aCommands[cmdidx].cmdname, (char *) q2aCommands[cmdidx].datapoint);
            break;
    }
}

/**
 * Open, read and parse a q2admin config file. Only commands configured for
 * CFGFILE access will be parsed. If the command has an INITFUNC registered,
 * it will be run at the time the value is parsed instead of simply casting and
 * assigning the value. The value will be supplied to the initfunc as a
 * parameter. Improperly formatted values (like ones missing the closed quote
 * at the end) will be silently ignored and the default value for that key
 * used.
 *
 * Only returns false if the file doesn't exist.
 */
bool readCfgFile(char *cfgfilename) {
    FILE *cfgfile;
    char buff1[256];
    char buff2[256];

    cfgfile = fopen(cfgfilename, "rt");
    if (!cfgfile) {
        return false;
    }

    while (fgets(buffer, 256, cfgfile) != NULL) {
        char *cp = buffer;
        SKIPBLANK(cp);
        if (!(cp[0] == ';' || cp[0] == '\n' || isBlank(cp))) {
            if (breakLine(cp, buff1, buff2, sizeof(buff2) - 1)) {
                unsigned int i;

                for (i = 0; i < lengthof(q2aCommands); i++) {
                    if ((q2aCommands[i].cmdwhere & CMDCTX_CFGFILE) && startContains(q2aCommands[i].cmdname, buff1)) {
                        if (q2aCommands[i].initfunc) {
                            (*q2aCommands[i].initfunc)(buff2);
                        } else {
                            switch (q2aCommands[i].cmdtype) {
                                case CMDTYPE_LOGICAL:
                                    *((bool *) q2aCommands[i].datapoint) = getLogicalValue(buff2);
                                    break;
                                case CMDTYPE_NUMBER:
                                    *((int *) q2aCommands[i].datapoint) = q2a_atoi(buff2);
                                    break;
                                case CMDTYPE_STRING:
                                    q2a_strcpy(q2aCommands[i].datapoint, buff2);
                                    break;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
    fclose(cfgfile);
    return true;
}

/**
 * Reads the main config file. First from the q2 directory, then from the mod.
 * This way you can have general stuff at the top and mod specific stuff, assuming
 * you're running more than one server.
 *
 * Called in GetGameAPI() when the library is loaded
 *
 */
void readCfgFiles(void) {
    bool ret;

    ret = readCfgFile(q2aconfig->string);
    Q_snprintf(buffer, sizeof(buffer), "%s/%s", moddir, q2aconfig->string);
    if (readCfgFile(buffer)) {
        ret = true;
    }
    if (!ret) {
        Q_printf("%s could not be found\n", q2aconfig->string);
    }
}

/**
 * Parse players out of command arguments. Can be player index or name,
 * multiple indexes are supported.
 *
 * Returns the number of players selected
 *
 * Actual players that have been selected have the CCMD_SELECTED bit set
 * on their clientcommand.
 *
 * Examples
 *   {some_command} CL {playernum1} [+ playernum2 [+ playernumN]] {other args}
 *   {some_command} {player_name} {other args}
 *   {some_command} "{player_name}" {other args}
 * {player_name} can be partial or wildcard (glob) matched, case insensitive.
 *
 * client   = index of player who issued the command
 * ent      = edict of the player who issued the command
 * cp       = the complete set of args from the command
 * text     = pointer to name parsed if not using CL
 *
 * Called from sayGroupCmd, sayGroupRun, kickRun
 */
int getClientsFromArg(int client, edict_t *ent, char *cp, char **text) {
    int8_t clienti;
    uint8_t like, numfound;
    char strbuffer[sizeof(buffer)];
    char strbuffer2[sizeof(buffer)];
    re_t r = {0};
    int matchlen;

    numfound = 0;

    if (startContains(cp, "LIKE ")) {
        like = 1;
        cp += 4;
        SKIPBLANK(cp);
        if (*cp == '\"') {
            cp++;
            cp = processString(strbuffer, cp, sizeof(strbuffer), '\"');
            cp++;
        } else {
            cp = processString(strbuffer, cp, sizeof(strbuffer), ' ');
        }
        SKIPBLANK(cp);
    } else if (startContains(cp, "RE ")) {
        like = 2;
        cp += 3;
        SKIPBLANK(cp);
        if (*cp == '\"') {
            cp++;
            cp = processString(strbuffer, cp, sizeof(strbuffer), '\"');
            cp++;
        } else {
            cp = processString(strbuffer, cp, sizeof(strbuffer), ' ');
        }
        SKIPBLANK(cp);
        upperCase(strbuffer);
        r = re_compile(strbuffer);
        if (r == NULL) {
            cprintf_internal(ent, PRINT_HIGH, "invalid regex pattern\n");
            return numfound;
        }
    } else if (startContains(cp, "CL")) {
        like = 3;
        cp += 2;
        SKIPBLANK(cp);
        if (!isdigit(*cp)) {
            cprintf_internal(ent, PRINT_HIGH, "invalid client ID, integers only\n");
            return 0;
        }
        // un-select all players in case they were left from some other cmd
        for (clienti = 0; clienti < maxclients->value; clienti++) {
            proxyinfo[clienti].clientcommand &= ~CCMD_SELECTED;
        }
        if (isdigit(*cp)) {
            while (*cp) {
                clienti = q2a_atoi(cp);
                if (clienti >= 0 && clienti < maxclients->value && proxyinfo[clienti].inuse) {
                    proxyinfo[clienti].clientcommand |= CCMD_SELECTED;
                    numfound++;
                }
                while (isdigit(*cp)) {
                    cp++;
                }
                SKIPBLANK(cp);
                if (*cp && *cp != '+') {
                    break;
                }
                if (*cp == '+') {
                    cp++;
                }
                SKIPBLANK(cp);
                if (*cp && !isdigit(*cp)) {
                    break;
                }
            }
        }
        SKIPBLANK(cp);
    } else {
        like = 0;

        if (*cp == '\"') {
            cp++;
            cp = processString(strbuffer, cp, sizeof (strbuffer), '\"');
            cp++;
        } else {
            cp = processString(strbuffer, cp, sizeof (strbuffer), ' ');
        }
        SKIPBLANK(cp);
    }

    if (like < 3) {
        for (clienti = 0; clienti < maxclients->value; clienti++) {
            proxyinfo[clienti].clientcommand &= ~CCMD_SELECTED;

            if (proxyinfo[clienti].inuse) {
                switch (like) {
                    case 0: // name
                        Q_strlcpy(strbuffer2, strbuffer, sizeof(strbuffer2));
                        if (wildcardMatch(strbuffer2, NAME(clienti))) {
                            numfound++;
                            proxyinfo[clienti].clientcommand |= CCMD_SELECTED;
                        } else if (Q_stricmp(NAME(clienti), strbuffer) == 0) {
                            numfound++;
                            proxyinfo[clienti].clientcommand |= CCMD_SELECTED;
                        }
                        break;

                    case 1: // LIKE
                        if (stringContains(NAME(clienti), strbuffer)) {
                            numfound++;
                            proxyinfo[clienti].clientcommand |= CCMD_SELECTED;
                        }
                        break;
                    case 2: // RE
                        q2a_strcpy(strbuffer, NAME(clienti));
                        upperCase(strbuffer);
                        if (re_matchp(r, strbuffer, &matchlen) == 0) {
                            numfound++;
                            proxyinfo[clienti].clientcommand |= CCMD_SELECTED;
                        }
                        break;
                }
            }
        }
    }
    if (numfound) {
        *text = cp;
        return numfound;
    } else {
        cprintf_internal(ent, PRINT_HIGH, "no player name matches found.\n");
    }
    return 0;
}

/**
 * Resolve a single player edict from command args. This supports resolving
 * player ID to name directly, contains, regular expressions, globbing, or
 * exact matching. You can wrap the lookup string in quotes or not and it is
 * case-insensitive.
 *
 * PlayerSpec:
 * [CL #] | [[LIKE | RE] "namepattern"]
 *
 * Examples of matching player named "snootersmith" with ID 2:
 *   CL 2
 *   LIKE snoot
 *   LIKE "oters"
 *   snootersm* (globbing only works when NOT using LIKE or RE)
 *   snootersmith
 *   RE "^sno+ter.*$"
 *   RE snooters.*
 */
edict_t *getClientFromArg(int client, edict_t *ent, int *clientret, char *cp, char **text) {
    int8_t clienti, foundclienti;
    uint8_t like, matchcount;
    char strbuffer[sizeof(buffer)];
    char strbuffer2[sizeof(buffer)];
    re_t r = {0};
    int matchlen;

    foundclienti = -1;
    matchcount = 0;

    if (startContains(cp, "LIKE ")) {
        like = 1;
        cp += 4;
        SKIPBLANK(cp);
        if (*cp == '\"') {
            cp++;
            cp = processString(strbuffer, cp, sizeof(strbuffer), '\"');
            cp++;
        } else {
            cp = processString(strbuffer, cp, sizeof(strbuffer), ' ');
        }
        SKIPBLANK(cp);
    } else if (startContains(cp, "RE ")) {
        like = 2;
        cp += 3;
        SKIPBLANK(cp);
        if (*cp == '\"') {
            cp++;
            cp = processString(strbuffer, cp, sizeof(strbuffer), '\"');
            cp++;
        } else {
            cp = processString(strbuffer, cp, sizeof(strbuffer), ' ');
        }
        SKIPBLANK(cp);
        upperCase(strbuffer);
        r = re_compile(strbuffer);
        if (r == NULL) {
            cprintf_internal(ent, PRINT_HIGH, "invalid regex pattern\n");
            return NULL;
        }
    } else if (startContains(cp, "CL ")) {
        like = 3;
        cp += 2;
        SKIPBLANK(cp);
        if (!isdigit(*cp)) {
            return NULL;
        }
        foundclienti = q2a_atoi(cp);
        while (isdigit(*cp)) {
            cp++;
        }
        SKIPBLANK(cp);
        if (foundclienti < 0 || foundclienti > maxclients->value || !proxyinfo[foundclienti].inuse) {
            foundclienti = -1;
        }
    } else {
        like = 0;
        if (*cp == '\"') {
            cp++;
            cp = processString(strbuffer, cp, sizeof (strbuffer), '\"');
            cp++;
        } else {
            cp = processString(strbuffer, cp, sizeof (strbuffer), ' ');
        }
        SKIPBLANK(cp);
    }

    if (like < 3) { // anything other than "CL #"
        for (clienti = 0; clienti < maxclients->value; clienti++) {
            if (proxyinfo[clienti].inuse) {
                switch (like) {
                    case 0: // name
                        Q_strlcpy(strbuffer2, strbuffer, sizeof(strbuffer2));
                        if (wildcardMatch(strbuffer2, NAME(clienti))) {
                            foundclienti = clienti;
                            matchcount++;
                            if (matchcount > 1) {
                                cprintf_internal(ent, PRINT_HIGH, "error: 2 or more player names matched\n");
                                return NULL;
                            }
                        } else if (Q_stricmp(NAME(clienti), strbuffer) == 0) {
                            if (foundclienti != -1) {
                                cprintf_internal(ent, PRINT_HIGH, "error: 2 or more player names matched\n");
                                return NULL;
                            }
                            foundclienti = clienti;
                        }
                        break;
                    case 1: // LIKE
                        if (stringContains(NAME(clienti), strbuffer)) {
                            if (foundclienti != -1) {
                                cprintf_internal(ent, PRINT_HIGH, "error: 2 or more player names matched\n");
                                return NULL;
                            }
                            foundclienti = clienti;
                        }
                        break;
                    case 2: // RE
                        q2a_strcpy(strbuffer, NAME(clienti));
                        upperCase(strbuffer);
                        if (re_matchp(r, strbuffer, &matchlen) == 0) {
                            if (foundclienti != -1) {
                                cprintf_internal(ent, PRINT_HIGH, "error: 2 or more player names matched regex pattern\n");
                                return NULL;
                            }
                            foundclienti = clienti;
                        }
                        break;
                }
            }
        }
    }
    if (foundclienti != -1) {
        *text = cp;
        *clientret = foundclienti;
        return getEnt((foundclienti + 1));
    } else {
        cprintf_internal(ent, PRINT_HIGH, "no player name matches found.\n");
    }
    return NULL;
}

/**
 * Called when a player issues "say_person" command if extendedsay_enabled is true
 *
 */
bool sayPersonCmd(edict_t *ent, int client, char *args) {
    char *cp = args, *text;
    edict_t *enti;
    int clienti;
    char tmptext[2100];

    SKIPBLANK(cp);
    enti = getClientFromArg(client, ent, &clienti, cp, &text);
    if (enti) {
        // make sure the text doesn't overflow the internal buffer...
        if (q2a_strlen(text) > 2000) {
            text[2000] = 0;
        }

        // check for banned chat words
        if (checkIfChatBanned(text)) {
            cprintf_internal(NULL, PRINT_HIGH, "%s: %s\n", NAME(client), currentBanMsg);
            cprintf_internal(ent, PRINT_HIGH, "%s\n", currentBanMsg);
            logEvent(LT_CHATBAN, getEntOffset(ent) - 1, ent, text, 0, 0.0, false);
            return false;
        }

        Q_snprintf(
                tmptext,
                sizeof(tmptext),
                "(%s)(private message to: %s) %s\n",
                NAME(client),
                NAME(clienti),
                text
        );
        gi.cprintf(NULL, PRINT_CHAT, "%s", tmptext);
        gi.cprintf(ent, PRINT_CHAT, "%s", tmptext);

        Q_snprintf(
                tmptext,
                sizeof(tmptext),
                "(%s)(private message) %s\n",
                NAME(client),
                text
        );
        gi.cprintf(enti, PRINT_CHAT, "%s", tmptext);
        return false;
    }
    return true;
}

/**
 * Send a message to a particular player as a PRINT_LOW, like a pickup message.
 * Doesn't highlight or play a sound
 */
void sayPersonLowRun(int startarg, edict_t *ent, int client) {
    char *text;
    edict_t *enti;
    int clienti;
    char tmptext[MAX_STRING_CHARS];

    // skip the first part (!say_xxx)
    text = getArgs();

    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    enti = getClientFromArg(client, ent, &clienti, text, &text);

    // make sure the text doesn't overflow the internal buffer...
    if (enti) {
        text[MAX_STRING_CHARS - 40] = 0;

        // for server console
        Q_snprintf(tmptext, sizeof(tmptext), "%s-> %s\n", NAME(clienti), text);
        cprintf_internal(NULL, PRINT_LOW, "%s", tmptext);

        // for client
        Q_snprintf(tmptext, sizeof(tmptext), "%s\n", text);
        cprintf_internal(enti, PRINT_LOW, "%s", tmptext);
    } else {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !say_person_low [CL <id>]|name message\n");
    }
}

/**
 * Sends a private message from one player to several at once - the
 * multi-recipient counterpart to sayPersonCmd(). Quake 2 itself only
 * offers "say" to everyone and "say_team" to your team, so this fills
 * the gap when the people you want to talk to aren't a team: a couple of
 * specific players, or everyone whose name matches a pattern.
 *
 * Recipients are resolved by getClientsFromArg(), which accepts the
 * PLAYERSPECMULTI forms - "CL 3 + 5 + 7", or a LIKE/RE name pattern -
 * and flags each match with CCMD_SELECTED; this then walks the client
 * list sending to whoever carries that flag, so one message can go to an
 * arbitrary set of players.
 *
 * Each recipient is told only that it's a private message, while the
 * sender and the server console see who it actually went to. That
 * asymmetry is deliberate: the sender needs confirmation of who received
 * it, and an admin reading the console needs the full picture, but a
 * recipient has no business knowing who else was included.
 *
 * Message text is truncated at 2000 characters to fit the local buffer,
 * and is run through the chat-ban filter first, so a private message
 * can't be used to get banned wording past the filter that covers public
 * chat.
 *
 * ent:    the sending player's edict, used for replies and the sender's
 *         own copy of the message.
 * client: the sender's client index, used for their name and to resolve
 *         the recipient list.
 * args:   the argument text - the recipient spec followed by the
 *         message. Callers reaching this via the "!g" shorthand pass the
 *         text already advanced past that prefix.
 *
 * Returns true if no recipients could be resolved, which the callers
 * treat as a syntax error and answer with the usage line. Returns false
 * when the message was handled - including when the chat-ban filter
 * rejected it, since that's a refusal rather than a malformed command
 * and shouldn't print usage.
 *
 * Called from doClientCommand() (below) on two paths, both gated on
 * say_group_enable: the "say_group" command, and the "!g" prefix inside
 * a normal say when extendedsay_enable is set - the latter being how a
 * player uses it without their client needing to know the command
 * exists.
 */
bool sayGroupCmd(edict_t *ent, int client, char *args) {
    char *cp = args, *text;
    edict_t *enti;
    int clienti;
    char tmptext[2100];
    int max;

    SKIPBLANK(cp);
    max = getClientsFromArg(client, ent, cp, &text);
    if (max) {
        // make sure the text doesn't overflow the internal buffer...
        if (q2a_strlen(text) > 2000) {
            text[2000] = 0;
        }

        // check for banned chat words
        if (checkIfChatBanned(text)) {
            // cprintf_internal(NULL, PRINT_HIGH, "%s: %s\n", NAME(client), currentBanMsg);
            cprintf_internal(ent, PRINT_HIGH, "%s\n", currentBanMsg);
            logEvent(LT_CHATBAN, getEntOffset(ent) - 1, ent, text, 0, 0.0, true);
            return false;
        }

        for (clienti = 0; clienti < maxclients->value; clienti++) {
            if (proxyinfo[clienti].clientcommand & CCMD_SELECTED) {
                enti = getEnt((clienti + 1));

                Q_snprintf(
                        tmptext,
                        sizeof(tmptext),
                        "(%s)(private message to: %s) %s\n",
                        NAME(client),
                        NAME(clienti),
                        text
                );
                gi.cprintf(NULL, PRINT_CHAT, "%s", tmptext);
                gi.cprintf(ent, PRINT_CHAT, "%s", tmptext);

                Q_snprintf(
                        tmptext,
                        sizeof(tmptext),
                        "(%s)(private message) %s\n",
                        NAME(client),
                        text
                );
                gi.cprintf(enti, PRINT_CHAT, "%s", tmptext);
            }
        }
        return false;
    }
    return true;
}

/**
 * Marks a client as running a client-side proxy and does everything that
 * follows from that: records the reason, abandons any detection probes
 * still in flight, logs it, announces it, and raises the corresponding
 * signal.
 *
 * Client-side proxies sit between the player's client and the server and
 * can feed the player information they shouldn't have, so q2admin treats
 * one as a cheat. Some announce themselves in chat, which is the cheap
 * detection this serves - no probing needed, the proxy gives itself away.
 *
 * The pending QCMD_TESTRATBOT2/QCMD_ZPROXYCHECK2 commands are dropped
 * and their flags cleared because those probes exist to answer a
 * question that's now settled; leaving them queued would later fire as
 * "client failed to respond" against a client already judged. The -6 the
 * log line carries is ZR_PROXY; the sibling detectors pass their own
 * distinct codes.
 *
 * The announcement is repeated numofdisplays times deliberately: it's
 * meant to stay visible in players' consoles rather than scroll away
 * unnoticed.
 *
 * ent:    the detected client's edict, passed through to the logging.
 * client: the detected client's index, whose proxyinfo is updated.
 *
 * Returns nothing.
 *
 * Called from doClientCommand() (below) when a player's say/say_team
 * text carries the tell-tale string a Nitro2/XANIA proxy emits, and only
 * when proxy_nitro2 is off - with it on, those clients are merely
 * flagged CCMD_NITRO2PROXY and allowed.
 *
 * Note this doesn't disconnect anyone itself. It raises
 * SIGNAL_PROXY_DETECTED, which carries the kick-level weight, but doesn't
 * call evaluateSignalScore(), so removal waits until something else
 * evaluates that client's score.
 */
void proxyDetected(edict_t *ent, int client) {
    removeClientCommand(client, QCMD_TESTRATBOT2);
    removeClientCommand(client, QCMD_ZPROXYCHECK2);
    serverLogZBot(ent, client, ZR_PROXY);

    proxyinfo[client].clientcommand &= ~(CCMD_RATBOTDETECT | CCMD_ZPROXYCHECK2);
    proxyinfo[client].clientcommand |= CCMD_PROBINGDONE;
    if (displayzbotuser) {
        q2a_strncpy(buffer, zbotuserdisplay, sizeof(buffer)-1);
        q2a_strcat(buffer, "\n");
        for (unsigned int i = 0; i < numofdisplays; i++) {
            gi.bprintf(PRINT_HIGH, buffer, NAME(client));
        }
    }
    if (customClientCmd[0]) {
        addCmdQueue(client, QCMD_CUSTOM, 0, 0, 0);
    }
    raiseSignal(client, SIGNAL_PROXY_DETECTED);
}

/**
 * Marks a client as a confirmed ratbot and does everything that follows:
 * records the reason, abandons any detection probes still in flight,
 * logs it, announces it, and raises the corresponding signal. The
 * ratbot counterpart to proxyDetected() above, and identical in shape -
 * only the reason code and the signal differ.
 *
 * A ratbot is a client-side bot that watches chat and auto-replies to
 * certain phrases, which is exactly what gives it away: q2admin prints
 * bait text at the client (the QCMD_TESTRATBOT probe in G_RunFrame) and
 * a bot answers it with one of a couple of canned responses no human
 * would ever type. By the time this is called that answer has arrived,
 * so there's nothing left to establish.
 *
 * The pending QCMD_TESTRATBOT2/QCMD_ZPROXYCHECK2 commands are dropped
 * and their flags cleared because those probes exist to answer a
 * question that's now settled; leaving them queued would later fire as
 * "client failed to respond" against a client already judged. The -3 the
 * log line carries is ZR_RATBOT, distinct from the codes the sibling
 * detectors pass.
 *
 * The announcement is repeated numofdisplays times deliberately, so it
 * stays visible in players' consoles rather than scrolling away.
 *
 * ent:    the detected client's edict, passed through to the logging.
 * client: the detected client's index, whose proxyinfo is updated.
 *
 * Returns nothing.
 *
 * Called from doClientCommand() (below) from two places, both guarded on
 * CCMD_RATBOTDETECT being set - i.e. only while a probe is outstanding -
 * one for each of the two canned replies a ratbot gives.
 *
 * Note this doesn't disconnect anyone itself. It raises
 * SIGNAL_RATBOT_DETECTED, which carries the kick-level weight, but
 * doesn't call evaluateSignalScore(), so removal waits until something
 * else evaluates that client's score.
 */
void ratbotDetected(edict_t *ent, int client) {
    removeClientCommand(client, QCMD_TESTRATBOT2);
    removeClientCommand(client, QCMD_ZPROXYCHECK2);
    serverLogZBot(ent, client, ZR_RATBOT);

    proxyinfo[client].clientcommand &= ~(CCMD_RATBOTDETECT | CCMD_ZPROXYCHECK2);
    proxyinfo[client].clientcommand |= CCMD_PROBINGDONE;
    if (displayzbotuser) {
        q2a_strncpy(buffer, zbotuserdisplay, sizeof(buffer)-1);
        q2a_strcat(buffer, "\n");
        for (unsigned int i = 0; i < numofdisplays; i++) {
            gi.bprintf(PRINT_HIGH, buffer, NAME(client));
        }
    }
    if (customClientCmd[0]) {
        addCmdQueue(client, QCMD_CUSTOM, 0, 0, 0);
    }
    raiseSignal(client, SIGNAL_RATBOT_DETECTED);
}

/**
 * Marks a client as running a modified timescale and does everything
 * that follows: records the reason, abandons any detection probes still
 * in flight, logs it, announces it, and raises the corresponding signal.
 * Structurally the same as proxyDetected()/ratbotDetected() above, with
 * its own reason code, its own announcement text and its own signal.
 *
 * timescale is a speed cheat: raising it above 1 makes the client's
 * whole game run faster, so the player moves, fires and reloads quicker
 * than everyone else. It can't be detected from movement alone reliably,
 * so q2admin asks instead - the QCMD_TESTTIMESCALE probe in G_RunFrame
 * stuffs a command that makes the client echo back its own timescale
 * cvar, and the reply is checked by the caller. By the time this is
 * called that check has already failed.
 *
 * The pending QCMD_TESTRATBOT2/QCMD_ZPROXYCHECK2 commands are dropped
 * and their flags cleared because those probes exist to answer a
 * question that's now settled; leaving them queued would later fire as
 * "client failed to respond" against a client already judged. The -5 the
 * log line carries is ZR_TIMESCALE, distinct from the codes the sibling
 * detectors pass.
 *
 * Unlike its siblings this announces with timescaleuserdisplay rather
 * than the generic zbot text, so players are told what was actually
 * caught - though it's still gated on the same displayzbotuser setting.
 *
 * ent:    the detected client's edict, passed through to the logging.
 * client: the detected client's index, whose proxyinfo is updated.
 *
 * Returns nothing.
 *
 * Called from doClientCommand() (below) from two places, both on the
 * client's reply to the timescale probe: once when the value isn't 1 at
 * all, and once for a value that begins "1." - the second check existing
 * because atoi() truncates, so something like "1.5" would otherwise pass
 * the first test.
 *
 * Note this doesn't disconnect anyone itself. It raises
 * SIGNAL_TIMESCALE_MODIFIED, which carries the kick-level weight, but
 * doesn't call evaluateSignalScore(), so removal waits until something
 * else evaluates that client's score.
 */
void timescaleDetected(edict_t *ent, int client) {
    removeClientCommand(client, QCMD_TESTRATBOT2);
    removeClientCommand(client, QCMD_ZPROXYCHECK2);
    serverLogZBot(ent, client, ZR_TIMESCALE);

    proxyinfo[client].clientcommand &= ~(CCMD_RATBOTDETECT | CCMD_ZPROXYCHECK2);
    proxyinfo[client].clientcommand |= CCMD_PROBINGDONE;
    if (displayzbotuser) {
        q2a_strncpy(buffer, timescaleuserdisplay, sizeof(buffer)-1);
        q2a_strcat(buffer, "\n");

        for (unsigned int i = 0; i < numofdisplays; i++){
            gi.bprintf(PRINT_HIGH, buffer, NAME(client));
        }
    }
    if (customClientCmd[0]) {
        addCmdQueue(client, QCMD_CUSTOM, 0, 0, 0);
    }
    raiseSignal(client, SIGNAL_TIMESCALE_MODIFIED);
}

/**
 * A client has been determined to be illegitimate.
 *
 * The shared "we've caught this one" handler for the checks that don't
 * have a detector of their own, the way proxyDetected()/ratbotDetected()/
 * timescaleDetected() above do. It settles the client's detection state:
 * records the reason code, abandons every probe still in flight, marks
 * them detected, optionally runs the configured client command, and
 * raises whichever signal the caller decided fits.
 *
 * Cancelling the outstanding probes is the important part. All four
 * callers fire while at least one handshake is mid-flight, and those
 * probes have deadlines attached - left queued they'd later fire as
 * "client failed to respond" against a client already judged for
 * something else, muddying both the log and the signal list. The same
 * goes for the CCMD_WAITFOR* flags, which would otherwise keep matching
 * replies to tests that no longer matter.
 *
 * Unlike its three siblings the severity isn't fixed here - it's
 * whatever the caller passes. That's deliberate, since the four
 * situations aren't equally damning: a client that can't do aliases at
 * all, or one that tripped the connect-proxy trap, gets a kick-weight
 * signal, while a client merely missing a userinfo key gets a soft one
 * that only contributes towards the threshold.
 *
 * ent:    the detected client's edict. Currently unused - the body works
 *         entirely from the client index - but kept for symmetry with
 *         the sibling detectors.
 * client: the detected client's index, whose proxyinfo is updated.
 * signal: which signal to raise, chosen by the caller to match what was
 *         actually caught.
 *
 * Returns nothing.
 *
 * Called from doClientCommand() (below) in four places, all inside the
 * alias-probe windows:
 *   - the client echoed back the literal "alias" command, so it has no
 *     alias support at all (CCMD_WAITFORALIASREPLY1),
 *   - the client echoed back the alias *name* rather than its expansion,
 *     so the definition never took (CCMD_WAITFORALIASREPLY2),
 *   - a deferred hit from the connect-proxy trap is being cashed in,
 *     once its recorded address has been confirmed still to match,
 *   - the client's userinfo has no "rate" key, which a stock executable
 *     always sends.
 *
 * Two asymmetries with the sibling detectors are worth knowing: this one
 * doesn't call serverLogZBot(), so a detection here produces no LT_ZBOT
 * log entry and doesn't fire the customservercmd hook. Callers also still
 * set pi->hack.type before calling, but nothing reads it any more now that
 * the signal is passed in directly.
 */
void hackDetected(edict_t *ent, int client, unsigned int signal) {
    proxyinfo_t *pi = &proxyinfo[client];

    removeClientCommand(client, QCMD_TESTRATBOT2);
    removeClientCommand(client, QCMD_ZPROXYCHECK2);
    removeClientCommand(client, QCMD_TESTALIASCMD2);

    pi->clientcommand &= ~(CCMD_RATBOTDETECT | CCMD_ZPROXYCHECK2 | CCMD_WAITFORALIASREPLY1 | CCMD_WAITFORALIASREPLY2 | CCMD_WAITFORCONNECTREPLY);
    pi->clientcommand |= CCMD_PROBINGDONE;

    if (customClientCmd[0]) {
        addCmdQueue(client, QCMD_CUSTOM, 0, 0, 0);
    }
    raiseSignal(client, signal);
}

/**
 * doClientCommand is called from ClientComand() for every command from
 * clients. The primary purpose of this func is to catch text from the client
 * and process it as part of the detection and control functionality.
 *
 * Q2admin does much of its work by stuffing commands to clients and then
 * processing the text responses here. If the response is part of the program's
 * logic, it will be handled here and not forwarded along to the real mod's
 * ClientCommand() function. Everything else gets passed along.
 *
 * Returns value:
 *   true  = pass the command along to the forward game library
 *   false = do not pass along
 */
bool doClientCommand(edict_t *ent, int client, bool *checkforfloodafter) {
    unsigned int i, cnt, sameip;
    char abuffer[256];
    char stemp[MAX_STRING_CHARS];
    char response[MAX_STRING_CHARS * 2];
    int alevel, slen;
    int q2a_admin_command = 0;
    char *cmd;
    char text[2048];

    if (client >= maxclients->value) {
        return false;
    }

    cmd = gi.argv(0);

    if (gi.argc() > 1) {
        q2a_strcpy(response, "");
        q2a_strcat(response, gi.args());
    } else {
        q2a_strncpy(response, cmd, sizeof(response)-1);
    }

    if (*(rcon_password->string) && q2a_strstr(response, rcon_password->string)) {
        Q_snprintf(abuffer, sizeof(abuffer), "EXPLOIT - %s", response);
        logEvent(LT_ADMINLOG, client, ent, abuffer, 0, 0.0, true);
        return false;
    }

    if (Q_stricmp(cmd, zbot_str_q2start) == 0) {
        if (proxyinfo[client].inuse && (proxyinfo[client].clientcommand & CCMD_STARTUPTEST)) {
            proxyinfo[client].clientcommand &= ~CCMD_STARTUPTEST;
            removeClientCommand(client, QCMD_STARTUPTEST);
            proxyinfo[client].retries = 0;
            proxyinfo[client].rbotretries = 0;

            if (zbotdetect) {
                addCmdQueue(client, QCMD_RESTART, 1, 0, 0);
                addCmdQueue(client, QCMD_LETRATBOTQUIT, 1, 0, 0);
                if (!(proxyinfo[client].clientcommand & CCMD_RBOTCLEAR)) {
                    addCmdQueue(client, QCMD_TESTRATBOT, 12, 0, 0);
                }
                if (!(proxyinfo[client].clientcommand & CCMD_NITRO2PROXY)) {
                    addCmdQueue(client, QCMD_TESTSTANDARDPROXY, 10, 0, 0);
                }
                if (!(proxyinfo[client].clientcommand & CCMD_ALIASCHECKSTARTED)) {
                    addCmdQueue(client, QCMD_TESTALIASCMD1, 1, 0, 0);
                }
            }
        }
        return false;
    } else if (proxyinfo[client].clientcommand & CCMD_WAITFORVERSION) {
        if (gi.argc() > 1) {
            if (Q_stricmp(cmd, proxyinfo[client].version_test) == 0) {
                proxyinfo[client].clientcommand &= ~CCMD_WAITFORVERSION;
                q2a_strncpy(
                        proxyinfo[client].client_version,
                        gi.args(),
                        sizeof(proxyinfo[client].client_version)-1
                );
                proxyinfo[client].version_deadline = 0;
                logEvent(LT_CLIENTVERSION, client, proxyinfo[client].ent, proxyinfo[client].client_version, 0, 0.0, false);
                checkProtocolDowngrade(client);

                bantype_t res = checkBanList(ent, client, false); // allows first
                if (res == BT_NOTFOUND) {
                    res = checkBanList(ent, client, true); // denies next
                    if (res == BT_DENYLISTED) {
                        cprintf_internal(ent, PRINT_HIGH, "\n*** %s ***\n\n", currentBanMsg);
                        logEvent(LT_INTERNALWARN, client, ent, "denylisted once their client version was known", 0, 0.0, true);
                        addCmdQueue(client, QCMD_DISCONNECT, 1, 0, currentBanMsg);
                        return false;
                    }
                }
                cloudPlayerConnect(ent);
                return false;
            }
        }
    } else if (proxyinfo[client].clientcommand & CCMD_ZPROXYCHECK2) { // check for proxy string
        if (!zbotdetect || !proxyinfo[client].inuse) {
            return false;
        }

        if (proxyinfo[client].teststr[0] && Q_stricmp(cmd, proxyinfo[client].teststr) == 0) {
            if (!proxyinfo[client].inuse) {
                return false;
            }

            // we have passed the test!!
            // get next char to test
            proxyinfo[client].charindex++;

            // check if it's a NITRO2 proxy client and skip the test for the '.' or ',' characters.
            // The index bound has to be tested first: without it this walks off
            // the end of testchars[] and only stops because the array happens to
            // be a string literal, so index testcharslength lands on its NUL.
            while (proxyinfo[client].charindex < testcharslength &&
                    (proxy_bwproxy == 2 || proxy_nitro2 == 2 || (proxyinfo[client].clientcommand & CCMD_NITRO2PROXY)) &&
                    (testchars[proxyinfo[client].charindex] == '.' || testchars[proxyinfo[client].charindex] == ',')) {
                proxyinfo[client].charindex++;
            }

            proxyinfo[client].clientcommand &= ~CCMD_ZPROXYCHECK2;
            removeClientCommand(client, QCMD_ZPROXYCHECK2);
            return false;
        } else if (Q_stricmp(cmd, zbot_str_please_disconnect) == 0) {
            // normal clients will "say" the disconnect request, just swallow it.
            return false;
        } else if (Q_stricmp(cmd, zbot_str_q2e) == 0) {
            if (!zbotdetect || !proxyinfo[client].inuse || (proxyinfo[client].clientcommand & CCMD_PROBINGDONE)) {
                return false;
            }

            if (proxyinfo[client].retries < MAXDETECTRETRIES) {
                // try and get "unknown command" off the screen as fast as possible
                cprintf_internal(ent, PRINT_HIGH, "\n\n\n\n\n\n");

                proxyinfo[client].clientcommand &= ~CCMD_ZPROXYCHECK2;
                removeClientCommand(client, QCMD_ZPROXYCHECK2);
                addCmdQueue(client, QCMD_CLEAR, 0, 0, 0);
                addCmdQueue(client, QCMD_RESTART, 2 + (3 * random()), 0, 0);
                proxyinfo[client].retries++;
                return false;
            }

            // Out of retries on the console test, so log where it got to.
            serverLogZBot(ent, client, proxyinfo[client].charindex);

            removeClientCommand(client, QCMD_ZPROXYCHECK2);
            addCmdQueue(client, QCMD_CLEAR, 0, 0, 0);
            proxyinfo[client].clientcommand |= CCMD_ZPROXYCHECK2;
            addCmdQueue(client, QCMD_ZPROXYCHECK2, (zbotdetectactivetimeout < 0) ? 5 + (randomwaitreporttime * random()) : zbotdetectactivetimeout, IW_ZBOTDETECT, 0);
            proxyinfo[client].clientcommand |= CCMD_PROBINGDONE;

            // try and get "unknown command" off the screen as fast as possible
            cprintf_internal(ent, PRINT_HIGH, "\n\n\n\n\n\n");
            return false;
        }
    } else if (Q_stricmp(cmd, zbot_str_please_disconnect) == 0) {
        return false;
    } else if (Q_stricmp(cmd, zbot_str_q2e) == 0) { // check for end proxy string
        if (!proxyinfo[client].inuse) {
            return false;
        }

        // do we have more char's to check?
        if (zbotdetect && proxyinfo[client].charindex < testcharslength) {
            addCmdQueue(client, QCMD_ZPROXYCHECK1, 0, 0, 0);
        } else {
            proxyinfo[client].clientcommand |= CCMD_ZBOTCLEAR;
        }
        return false;
    }

    if (q2a_strcmp(cmd, proxyinfo[client].timescale_test_str) == 0) {
        if (!proxyinfo[client].inuse) {
            // The reply is in hand, so the probe was answered; it is only the
            // value check below that needs a set-up record.  Clear the
            // deadline before returning, or checkClientDeadlines() later kicks
            // this client for "no response to timescale request" when it did
            // respond.  QCMD_TESTTIMESCALE re-queues every 15s, so the value
            // check still runs once inuse is set.
            proxyinfo[client].timescale_deadline = 0;
            return false;
        }
        proxyinfo[client].timescale_deadline = 0;
        if (atoi(gi.argv(1)) != 1) {
            timescaleDetected(ent, client);
        } else {
            if (gi.argv(1)[1] == '.') {
                timescaleDetected(ent, client);
            }
        }
        return false;
    }

    if (q2a_strcmp(cmd, proxyinfo[client].hack_checkvar) == 0) {
        if (!proxyinfo[client].inuse) {
            // Same as the timescale reply above: the answer is in hand, so
            // clear the deadline or checkClientDeadlines() kicks this client
            // for "no response to checkvar request" when it did respond.
            // checkVariableTest() clamps checkvar_idx below maxcheckvars, so
            // the index is in range.  Only checkVariableValid() below needs a
            // set-up record, and the next test re-arms its own deadline.
            proxyinfo[client].checkvar_deadline[proxyinfo[client].checkvar_idx] = 0;
            return false;
        }
        int idx = proxyinfo[client].checkvar_idx;
        proxyinfo[client].checkvar_deadline[idx] = 0;
        checkVariableValid(ent, client, gi.argv(1));
        return false;
    }

    if (proxyinfo[client].clientcommand & CCMD_RATBOTDETECT) {
        if (Q_stricmp(cmd, "Please") == 0) {
            char *args = getArgs();

            if (Q_stricmp(args, "help me : What is a Bot ??") == 0) {
                ratbotDetected(ent, client);
                return false;
            }
        } else if (Q_stricmp(cmd, "Yeah") == 0) {
            char *args = getArgs();

            if (Q_stricmp(args, "!!! I am a R A T B O T !!!!! ??") == 0) {
                ratbotDetected(ent, client);
                return false;
            }
        }
    }

    // cmd ~= "q2start[0-9][0-9]" or
    // cmd ~= "q2e[0-9][0]9" or
    // cmd ~= ".FU[0-9][0-9]."
    if ((startContains(cmd, ZBOT_TESTSTRING_TEST1_OLD) && isdigit(cmd[7]) && isdigit(cmd[8]) && cmd[9] == 0) ||
            (startContains(cmd, ZBOT_TESTSTRING_TEST2_OLD) && isdigit(cmd[3]) && isdigit(cmd[4]) && cmd[5] == 0) ||
            (cmd[1] == BOTDETECT_CHAR1 && cmd[2] == BOTDETECT_CHAR2 && isdigit(cmd[3]) && isdigit(cmd[4]) && (cmd[7] == 0 || cmd[8] == 0))) {
        // clear retries just in case...
        proxyinfo[client].retries = 0;
        return false; //ignore because it's from a older level or something
    } else if (startContains(cmd, ZBOT_TESTSTRING_TEST1_OLD) || startContains(cmd, ZBOT_TESTSTRING_TEST2_OLD) ||
            (cmd[1] == BOTDETECT_CHAR1 && cmd[2] == BOTDETECT_CHAR2 && (cmd[7] == 0 || cmd[8] == 0))) {
        if (!zbotdetect || !proxyinfo[client].inuse) {
            return false;
        }

        Q_snprintf(
            text,
            sizeof(text),
            "I(%d) Cmd(%s) Exp(%s) (unexcepted cmd)",
            proxyinfo[client].charindex,
            cmd,
            proxyinfo[client].teststr
        );
        logEvent(LT_INTERNALWARN, client, ent, text, IW_UNEXCEPTEDCMD, 0.0, true);

        // clear retries just in case...
        proxyinfo[client].retries = 0;
        return false;
    } else if (cmd[1] == BOTDETECT_CHAR1 && cmd[2] == BOTDETECT_CHAR2) {
        if (!zbotdetect || !proxyinfo[client].inuse) {
            return false;
        }

        Q_snprintf(
            text,
            sizeof(text),
            "I(%d) Cmd(%s) Exp(%s) (unknown cmd)",
            proxyinfo[client].charindex,
            cmd,
            proxyinfo[client].teststr
        );
        logEvent(LT_INTERNALWARN, client, ent, text, IW_UNKNOWNCMD, 0.0, true);
    }

    // Client was told to set an alias to a specific random string. A normal
    // client will not respond to this, it'll quietly just set the alias. A
    // custom client that doesn't know how to handle a "alias" command will
    // probably send the string "alias" back as a chat print.
    if (proxyinfo[client].clientcommand & CCMD_WAITFORALIASREPLY1) {
        // client doesn't support "alias" command, it just printed
        if (Q_stricmp(cmd, "alias") == 0) {
            proxyinfo[client].clientcommand |= CCMD_ALIASCHECKSTARTED;
            proxyinfo[client].hack.type = HT_ALIAS;
            hackDetected(ent, client, SIGNAL_ALIAS_UNSUPPORTED);
            return false;
        }

        // A previous connection attempt was instructed to reconnect, testing
        // the evaluation order of CVARs vs aliases. CVARs should be first
        // resulting in a successful reconnect, otherwise client is marked as
        // modified (or non-legit) and handled here. 
        if (proxyinfo[client].hack.disconnect) {
            sameip = 1;
            // Just in case someone else grabbed this slot before the offender
            // could reconnect. If the IPs are different, it's a different player
            // so don't raise the signal.
            if (!net_addressesMatch(&proxyinfo[client].hack.addr, &proxyinfo[client].address)) {
                sameip = 0;
            }
            if (sameip == 1) {
                proxyinfo[client].hack.disconnect = false;
                proxyinfo[client].hack.type = HT_UNKNOWN;
                hackDetected(ent, client, SIGNAL_BAD_CLIENT);
                return false;
            }
            proxyinfo[client].hack.disconnect = false;
        }

        // client doesn't send "rate" with userinfo
        //
        // Only meaningful while a userinfo record is actually held.  A level
        // change zeroes userinfo for every client not yet marked inuse (see
        // SpawnEntities), so a client that connects shortly before one is left
        // with an empty raw[] through no fault of its own, and testing that
        // empty string reads as "no rate key" -- kicking a legitimate player
        // as a hacked executable.  checked_hacked_exe is deliberately left
        // clear here so the test still runs once ClientUserinfoChanged
        // repopulates the record.
        if (proxyinfo[client].checked_hacked_exe == 0 && proxyinfo[client].userinfo.raw[0]) {
            char *ratte = Info_ValueForKey(proxyinfo[client].userinfo.raw, "rate");
            proxyinfo[client].checked_hacked_exe = 1;
            if (*ratte == 0) {
                proxyinfo[client].hack.type = HT_USERINFO;
                hackDetected(ent, client, SIGNAL_WONKY_USERINFO);
                return false;
            }
        }

    }

    // Test the alias we set in stage 1. A normal client will respond with the
    // string we set. No response is bad and receiving the key we ask for is
    // bad and means the client isn't properly resolving the alias. 
    if (proxyinfo[client].clientcommand & CCMD_WAITFORALIASREPLY2) {
        // alias cmd unsupported, it just printed the requested alias name
        if (Q_stricmp(cmd, proxyinfo[client].alias_test_str1) == 0) {
            proxyinfo[client].hack.type = HT_ALIAS;
            hackDetected(ent, client, SIGNAL_ALIAS_UNSUPPORTED);
            return false;
        }
        // client sent back the value of the alias, normal behavior.
        if (Q_stricmp(cmd, proxyinfo[client].alias_test_str2) == 0) {
            proxyinfo[client].clientcommand &= ~CCMD_WAITFORALIASREPLY2;
            proxyinfo[client].alias_deadline = 0;
            return false;
        }
    }

    // only if reconnect_address is set
    if ((proxyinfo[client].clientcommand & CCMD_WAITFORCONNECTREPLY) &&
            Q_stricmp(cmd, proxyinfo[client].connect_test_str) == 0) {
        proxyinfo[client].clientcommand &= ~CCMD_WAITFORCONNECTREPLY;
        
        // save info for when the reconnect, then you raise the signal
        proxyinfo[client].hack.disconnect = true;
        proxyinfo[client].hack.addr = proxyinfo[client].address;
        return false;
    }

    if (gi.argc() > 1) {
        q2a_strncpy(proxyinfo[client].lastcmd, cmd, sizeof(proxyinfo[client].lastcmd)-1);
        q2a_strcat(proxyinfo[client].lastcmd, " ");
        q2a_strcat(proxyinfo[client].lastcmd, gi.args());
    } else {
        q2a_strncpy(proxyinfo[client].lastcmd, cmd, sizeof(proxyinfo[client].lastcmd)-1);
    }

    if (disablecmds_enable && checkDisabledCommand(proxyinfo[client].lastcmd)) {
        cprintf_internal(NULL, PRINT_HIGH, "%s: Tried to run disabled command: %s\n", NAME(client), proxyinfo[client].lastcmd);
        logEvent(LT_DISABLECMD, getEntOffset(ent) - 1, ent, proxyinfo[client].lastcmd, 0, 0.0, true);
        return false;
    }

    if (Q_stricmp(cmd, "admin") == 0 || Q_stricmp(cmd, "referee") == 0 || Q_stricmp(cmd, "ref") == 0 || stringContains(cmd, "r_") == 1) {
        snprintf(abuffer, sizeof (abuffer) - 1, "REFEREE - %s: %s", cmd, gi.argv(1));
        abuffer[sizeof (abuffer) - 1] = 0;
        logEvent(LT_ADMINLOG, client, ent, abuffer, 0, 0.0, true);
    }

    if (proxyinfo[client].private_command > ltime) {
        for (i = 0; i < PRIVATE_COMMANDS; i++) {
            if (private_commands[i].command[0]) {
                if (Q_stricmp(proxyinfo[client].lastcmd, private_commands[i].command) == 0) {
                    proxyinfo[client].private_command_got[i] = true;
                    return false;
                }
            }
        }
    }

    if (Q_stricmp(cmd, "say") == 0 || Q_stricmp(cmd, "say_team") == 0 || Q_stricmp(cmd, "say_world") == 0) {
        q2a_strncpy(stemp, gi.args(), sizeof(stemp)-1);
        slen = strlen(stemp);
        cnt = 0;

        for (i = 0; i < slen; i++) {
            if (stemp[i] == '%') {
                cnt++;
            }
        }

        if (cnt > 5) {
            return false;
        }

        // this check is for non standard p_Ver/p_mod replies. check return
        // string to match q2ace response
        if (proxyinfo[client].cmdlist_timeout > ltime) {
            if (q2a_strstr(gi.args(), "BLOCKED_MODEL")) {
                i = atoi(gi.argv(5));
                if (i != proxyinfo[client].blocklist) {
                    gi.bprintf(PRINT_HIGH, MOD_KICK_MSG, NAME(client), i);
                    logEvent(LT_INTERNALWARN, client, ent, "blocked model count does not match the server", 0, 0.0, true);
                    addCmdQueue(client, QCMD_DISCONNECT, 1, 0, Q2A_MOD_KICK_MSG);
                } else {
                    if (i < 0 || i >= MAX_BLOCK_MODELS) {
                        gi.bprintf(PRINT_HIGH, MOD_KICK_MSG, NAME(client), i);
                        logEvent(LT_INTERNALWARN, client, ent, "blocked model index out of range", 0, 0.0, true);
                        addCmdQueue(client, QCMD_DISCONNECT, 1, 0, Q2A_MOD_KICK_MSG);
                    } else {
                        if (q2a_strcmp(block_models[i].model_name, gi.argv(6))) {
                            gi.bprintf(PRINT_HIGH, MOD_KICK_MSG, NAME(client), 256);
                            logEvent(LT_INTERNALWARN, client, ent, "blocked model name does not match the server", 0, 0.0, true);
                            addCmdQueue(client, QCMD_DISCONNECT, 1, 0, Q2A_MOD_KICK_MSG);
                        } else {
                            proxyinfo[client].cmdlist |= 2;
                        }
                    }
                }
                return false;
            } else if (q2a_strstr(gi.args(), "SERVERIP")) {
                if (!*serverip) {
                    proxyinfo[client].cmdlist |= 4;
                    return false;
                }
                if (strcmp(gi.argv(5), proxyinfo[client].serverip) == 0) {
                    if (strcmp(gi.argv(6), serverip) == 0) {
                        proxyinfo[client].cmdlist |= 4;
                    } else {
                        gi.bprintf(PRINT_HIGH, MOD_KICK_MSG, NAME(client), 1);
                        logEvent(LT_INTERNALWARN, client, ent, "reported a server IP this server does not have", 0, 0.0, true);
                        addCmdQueue(client, QCMD_DISCONNECT, 1, 0, Q2A_MOD_KICK_MSG);
                    }
                } else {
                    gi.bprintf(PRINT_HIGH, MOD_KICK_MSG, NAME(client), proxyinfo[client].pmod);
                    logEvent(LT_INTERNALWARN, client, ent, "reported a server IP that changed mid-session", 0, 0.0, true);
                    addCmdQueue(client, QCMD_DISCONNECT, 1, 0, Q2A_MOD_KICK_MSG);
                }
                return false;
            }
        }

        if (proxyinfo[client].pmodver > ltime) {
            if (gl_driver_check & 1) {
                if (q2a_strstr(gi.args(), "Q2ADMIN_GL_DRIVER_CHECK")) {
                    if (strlen(proxyinfo[client].gl_driver)) {
                        if (strcmp(proxyinfo[client].gl_driver, gi.args()) == 0) {
                            // they match, ignore
                        } else {
                            q2a_strncpy(proxyinfo[client].gl_driver, gi.args(), sizeof(proxyinfo[client].gl_driver)-1);
                            proxyinfo[client].gl_driver_changes++;
                            cprintf_internal(NULL, PRINT_HIGH, "%s %s\n", NAME(client), gi.args());
                        }
                    } else {
                        q2a_strncpy(proxyinfo[client].gl_driver, gi.args(), sizeof(proxyinfo[client].gl_driver)-1);
                        proxyinfo[client].gl_driver_changes++;
                        cprintf_internal(NULL, PRINT_HIGH, "%s %s\n", NAME(client), gi.args());
                    }

                    if (gl_driver_max_changes) {
                        if (proxyinfo[client].gl_driver_changes > gl_driver_max_changes) {
                            logEvent(LT_INTERNALWARN, client, ent, "changed gl_driver too many times", 0, 0.0, true);
                            addCmdQueue(client, QCMD_DISCONNECT, 1, 0, "Too many gl_driver changes.");
                        }
                    }
                    return false;
                }
            }
        }
    }

    if (Q_stricmp(cmd, "say") == 0 || Q_stricmp(cmd, "say_team") == 0) {
        if (strcmp(gi.argv(1), "XANIA") == 0 || strcmp(gi.argv(1), "Nitro2") == 0) {
            if (proxy_nitro2) {
                proxyinfo[client].clientcommand |= CCMD_NITRO2PROXY;
            } else {
                proxyDetected(ent, client);
                return false;
            }
        }

        if (checkForMute(client, ent, true)) {
            return false;
        }

        if (extendedsay_enable) {
            char *args = getArgs();

            if (say_person_enable && startContains(args, "!p")) { // say_person
                if (sayPersonCmd(ent, client, args + 2)) {
                    cprintf_internal(ent, PRINT_HIGH, "say !p %s message\n", PLAYERSPEC);
                }
                return false;
            } else if (say_group_enable && startContains(args, "!g")) { // say_group
                if (sayGroupCmd(ent, client, args + 2)) {
                    cprintf_internal(ent, PRINT_HIGH, "say !g %s message\n", PLAYERSPECMULTI);
                }
                return false;
            }
        }
    } else if (checkforfloodcmds(cmd)) {
        if (checkForMute(client, ent, true)) {
            return false;
        }
        *checkforfloodafter = true;
    }

    // cloud admin commands are runtime configurable (and might not start with
    // "!") so they can't be handled in the normal q2Command struct.
    if (Q_stricmp(cmd, cloud_config.cmd_teleport) == 0) {
        Cmd_Teleport_f(ent);
        return false;
    }
    if (Q_stricmp(cmd, cloud_config.cmd_invite) == 0) {
        Cmd_Invite_f(ent);
        return false;
    }
    if (Q_stricmp(cmd, cloud_config.cmd_seen) == 0) {
        // not implemented yet
        return false;
    }
    if (Q_stricmp(cmd, cloud_config.cmd_whois) == 0) {
        // not implemented yet
        return false;
    }

    if (cmd[0] == '!') {
        if (proxyinfo[client].admin_level) {
            q2a_admin_command = doAdminCommand(ent, client);
            if (q2a_admin_command) {
                return false;
            }
        }

        if (Q_stricmp(cmd, "!admin") == 0) {
            if (num_admins) {
                if (gi.argc() != 3) {
                    return false;
                }
                alevel = getAdminLevel(gi.argv(2), gi.argv(1));
                if (alevel) {
                    Q_snprintf(abuffer, sizeof(abuffer), "ADMIN - %s %s %d", gi.argv(2), gi.argv(1), alevel);
                    logEvent(LT_ADMINLOG, client, ent, abuffer, 0, 0.0, true);
                    proxyinfo[client].admin_level = alevel;
                    cprintf_internal(ent, PRINT_HIGH, "\nAdmin mode actived:\n");
                    listAdminCommands(ent, client);
                }
            }
            return false;
        } else if (Q_stricmp(cmd, "!bypass") == 0) {
            if (num_bypasses) {
                if (gi.argc() != 3) {
                    return false;
                }
                alevel = getBypassLevel(gi.argv(2), gi.argv(1));
                if (alevel) {
                    Q_snprintf(abuffer, sizeof(abuffer), "CLIENT BYPASS - %s %s %d", gi.argv(2), gi.argv(1), alevel);
                    logEvent(LT_ADMINLOG, client, ent, abuffer, 0, 0.0, true);
                    proxyinfo[client].bypass_level = alevel;
                }
            }
            return false;
        } else if (!proxyinfo[client].admin) {
            if (Q_stricmp(cmd, "!version") == 0) {
                cprintf_internal(ent, PRINT_HIGH, "Q2Admin Version %s\n", version);
                return false;
            } else if (adminpassword[0] && Q_stricmp(cmd, "!setadmin") == 0) {
                if (gi.argc() != 2) {
                    return false;
                }
                if (q2a_strcmp(gi.argv(1), adminpassword) == 0) {
                    proxyinfo[client].admin = 1;
                    cprintf_internal(ent, PRINT_HIGH, "\nAdmin password set.\n");
                }
                return false;
            }
        } else if (adminpassword[0] && proxyinfo[client].admin) {
            for (i = 0; i < lengthof(q2aCommands); i++) {
                if ((q2aCommands[i].cmdwhere & CMDCTX_CLIENTCONSOLE) && startContains(q2aCommands[i].cmdname, cmd + 1)) {
                    if (q2aCommands[i].runfunc) {
                        (*q2aCommands[i].runfunc)(1, ent, client);
                    } else {
                        processCommand(i, 1, ent);  // show or set a config value
                    }
                    return false;
                }
            }

            cprintf_internal(ent, PRINT_HIGH, "Unknown q2admin command!\n");
            return false;
        }
    } else if (say_person_enable && Q_stricmp(cmd, "say_person") == 0) {
        if (checkForMute(client, ent, true)) {
            return false;
        }
        if (sayPersonCmd(ent, client, getArgs())) {
            cprintf_internal(ent, PRINT_HIGH, "say_person [CL <id>]|name message\n");
        }
        return false;
    } else if (say_group_enable && Q_stricmp(cmd, "say_group") == 0) {
        if (checkForMute(client, ent, true)) {
            return false;
        }
        if (sayGroupCmd(ent, client, getArgs())) {
            cprintf_internal(ent, PRINT_HIGH, "say_group [CL <id>]|name message\n");
        }
        return false;
    } else if (maxlrcon_cmds && rconpassword->string[0] && Q_stricmp(cmd, "lrcon") == 0) {
        run_lrcon(ent, client);
        return false;
    } else if (vote_enable && Q_stricmp(cmd, clientVoteCommand) == 0) {
        runVote(ent, client);
        return false;
    } else if (Q_stricmp(cmd, "showfps") == 0) {
        proxyinfo[client].show_fps = !proxyinfo[client].show_fps;
        cprintf_internal(ent, PRINT_HIGH, "FPS Display %s\n", proxyinfo[client].show_fps ? "on" : "off");
        return false;
    } else if (Q_stricmp(cmd, "whois") == 0) {
        if (whois_active) {
            whois(client, ent);
            return false;
        }
    } else if (Q_stricmp(cmd, "timer_start") == 0) {
        if (timers_active) {
            timerStart(client, ent);
            return false;
        }
    } else if (Q_stricmp(cmd, "timer_stop") == 0) {
        if (timers_active) {
            timerStop(client, ent);
            return false;
        }
    } else if (motdFilename[0] && Q_stricmp(cmd, "motd") == 0) {
        gi.centerprintf(ent, "%s", motd);
        return false;
    }

    if (checkIfChatBanned(proxyinfo[client].lastcmd)) {
        cprintf_internal(ent, PRINT_HIGH, "%s\n", currentBanMsg);
        logEvent(LT_CHATBAN, getEntOffset(ent) - 1, ent, proxyinfo[client].lastcmd, 0, 0.0, true);
        return false;
    }
    logEvent(LT_CLIENTCMDS, client, ent, proxyinfo[client].lastcmd, 0, 0.0, true);
    return true;
}

/**
 *
 */
void cl_pitchspeed_enableRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        bool newcl_pitchspeed_enable = getLogicalValue(gi.argv(startarg));
        int clienti;

        if (newcl_pitchspeed_enable && !cl_pitchspeed_enable) {
            cl_pitchspeed_enable = newcl_pitchspeed_enable;

            // check and set each client...
            for (clienti = 0; clienti < maxclients->value; clienti++) {
                if (proxyinfo[clienti].userinfo.rate > maxrateallowed) {
                    addCmdQueue(client, QCMD_SETUPCL_PITCHSPEED, 0, 0, 0);
                }
            }
        } else {
            cl_pitchspeed_enable = newcl_pitchspeed_enable;
        }
    }
    cprintf_internal(ent, PRINT_HIGH, "cl_pitchspeed_enable = %s\n", cl_pitchspeed_enable ? "Yes" : "No");
}

/**
 *
 */
void ClientCommand(edict_t *ent) {
    char *cmd;
    cmd = gi.argv(0);

    int clientnum = getEntOffset(ent) - 1;
    bool checkforfloodafter = false;
    char stemp[MAX_STRING_CHARS];

    profile_init(1);
    profile_init(2);

    if (!dllloaded) {
        return;
    }

    if (runmode == 0) {
        ge_mod->ClientCommand(ent);
        G_MergeEdicts();
        return;
    }

    profile_start(1);

    q2a_strcpy(stemp, "");
    q2a_strcat(stemp, gi.args());

    //Custom frkq2 check
    if ((do_franck_check) && (
            (stringContains(stemp, "riconnect")) ||
            (stringContains(cmd, "riconnect")) ||
            (stringContains(stemp, "roconnect")) || //Extra check for zgh-frk patch
            (stringContains(cmd, "roconnect")))) {
        return;
    }

    lastClientCmd = clientnum;
    if (doClientCommand(ent, clientnum, &checkforfloodafter)) {
        if (!(proxyinfo[clientnum].clientcommand & BANCHECK)) {
            profile_start(2);
            ge_mod->ClientCommand(ent);
            profile_stop(2, "mod->ClientCommand", 0, NULL);

            G_MergeEdicts();
        }
    }

    if (checkforfloodafter) {
        checkForFlood(clientnum);
    }
    lastClientCmd = -1;
    profile_stop(1, "q2admin->ClientCommand", 0, NULL);
}

/**
 *
 */
bool doServerCommand(void) {
    char *cmd;
    uint8_t i;

    cmd = gi.argv(1);
    if (*cmd == '!') {
        for (i = 0; i < lengthof(q2aCommands); i++) {
            if ((q2aCommands[i].cmdwhere & CMDCTX_SERVERCONSOLE) && startContains(q2aCommands[i].cmdname, cmd + 1)) {
                if (q2aCommands[i].runfunc) {
                    (*q2aCommands[i].runfunc)(2, NULL, -1);
                } else {
                    processCommand(i, 2, NULL);
                }
                return false;
            }
        }
        cprintf_internal(NULL, PRINT_HIGH, "Unknown q2admin command!\n");
        return false;
    }
    return true;
}

/**
 *
 */
void ServerCommand(void) {
    profile_init(1);
    profile_init(2);

    if (!dllloaded) {
        return;
    }

    if (runmode == 0) {
        ge_mod->ServerCommand();
        G_MergeEdicts();
        return;
    }

    profile_start(1);

    if (doServerCommand()) {
        profile_start(2);
        inServerCommand = true;
        ge_mod->ServerCommand();
        inServerCommand = false;
        profile_stop(2, "mod->ServerCommand", 0, NULL);

        G_MergeEdicts();
    }

    profile_stop(1, "q2admin->ServerCommand", 0, NULL);
}

/**
 *
 */
void clientsidetimeoutInit(char *arg) {
    clientsidetimeout = q2a_atoi(arg);
    if (clientsidetimeout < MINIMUMTIMEOUT) {
        clientsidetimeout = MINIMUMTIMEOUT;
    }
}

/**
 * Display q2admin's version
 */
void versionRun(int startarg, edict_t *ent, int client) {
    cprintf_internal(ent, PRINT_HIGH, "Q2Admin version %s\n", version);
}

/**
 *
 */
void clientsidetimeoutRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        clientsidetimeout = q2a_atoi(gi.argv(startarg));
        if (clientsidetimeout < MINIMUMTIMEOUT) {
            clientsidetimeout = MINIMUMTIMEOUT;
        }
    }
    cprintf_internal(ent, PRINT_HIGH, "clientsidetimeout = %d\n", clientsidetimeout);
}

/**
 *
 */
void setadminRun(int startarg, edict_t *ent, int client) {
    cprintf_internal(ent, PRINT_HIGH, "You are already in q2admin's admin mode.\n");
}

/**
 *
 */
void maxrateallowedRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        int newmaxrate = q2a_atoi(gi.argv(startarg));
        int clienti;

        if (newmaxrate && (!maxrateallowed || maxrateallowed > newmaxrate)) {
            maxrateallowed = newmaxrate;

            // check and set each client...
            for (clienti = 0; clienti < maxclients->value; clienti++) {
                if (proxyinfo[clienti].userinfo.rate > maxrateallowed) {
                    addCmdQueue(client, QCMD_CLIPTOMAXRATE, 0, 0, 0);
                }
            }
        } else {
            maxrateallowed = newmaxrate;
        }
    }

    if (maxrateallowed == 0) {
        cprintf_internal(ent, PRINT_HIGH, "maxrate disabled\n");
    } else {
        cprintf_internal(ent, PRINT_HIGH, "maxrate = %d\n", maxrateallowed);
    }
}

/**
 *
 */
void minrateallowedRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        int newminrate = q2a_atoi(gi.argv(startarg));
        int clienti;

        if (newminrate && (!minrateallowed || minrateallowed > newminrate)) {
            minrateallowed = newminrate;

            // check and set each client...
            for (clienti = 0; clienti < maxclients->value; clienti++) {
                if (proxyinfo[clienti].userinfo.rate < minrateallowed) {
                    addCmdQueue(client, QCMD_CLIPTOMINRATE, 0, 0, 0);
                }
            }
        } else {
            minrateallowed = newminrate;
        }
    }

    if (minrateallowed == 0) {
        cprintf_internal(ent, PRINT_HIGH, "minrate disabled\n");
    } else {
        cprintf_internal(ent, PRINT_HIGH, "minrate = %d\n", minrateallowed);
    }
}

void cl_anglespeedkey_enableRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        bool newcl_anglespeedkey_enable = getLogicalValue(gi.argv(startarg));
        int clienti;

        if (newcl_anglespeedkey_enable && !cl_anglespeedkey_enable) {
            cl_anglespeedkey_enable = newcl_anglespeedkey_enable;

            // check and set each client...
            for (clienti = 0; clienti < maxclients->value; clienti++) {
                if (proxyinfo[clienti].userinfo.rate > maxrateallowed) {
                    addCmdQueue(client, QCMD_SETUPCL_ANGLESPEEDKEY, 0, 0, 0);
                }
            }
        } else {
            cl_anglespeedkey_enable = newcl_anglespeedkey_enable;
        }
    }

    cprintf_internal(ent, PRINT_HIGH, "cl_anglespeedkey_enable = %s\n", cl_anglespeedkey_enable ? "Yes" : "No");
}

/**
 *
 */
void maxfpsallowedRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        int oldmaxfps = maxfpsallowed;
        int clienti;

        maxfpsallowed = q2a_atoi(gi.argv(startarg));

        if (maxfpsallowed && (!oldmaxfps || oldmaxfps > maxfpsallowed)) {
            // check is greater than the maxfps setting...
            if (minfpsallowed && minfpsallowed > maxfpsallowed) {
                cprintf_internal(ent, PRINT_HIGH, "maxfps can't be less then minfps\n");
                maxfpsallowed = oldmaxfps;
                return;
            }

            // check and set each client...
            for (clienti = 0; clienti < maxclients->value; clienti++) {
                if (proxyinfo[clienti].userinfo.maxfps == 0) {
                    addCmdQueue(client, QCMD_SETUPMAXFPS, 0, 0, 0);
                } else if (proxyinfo[clienti].userinfo.maxfps > maxfpsallowed) {
                    addCmdQueue(client, QCMD_SETMAXFPS, 0, 0, 0);
                }
            }
        }
    }

    if (maxfpsallowed == 0) {
        cprintf_internal(ent, PRINT_HIGH, "maxfps disabled\n");
    } else {
        cprintf_internal(ent, PRINT_HIGH, "maxfps = %d\n", maxfpsallowed);
    }
}

/**
 *
 */
void minfpsallowedRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        int oldminfps = minfpsallowed;
        int clienti;

        minfpsallowed = q2a_atoi(gi.argv(startarg));

        if (minfpsallowed && (!oldminfps || oldminfps > minfpsallowed)) {
            // check is greater than the maxfps setting...
            if (maxfpsallowed && minfpsallowed > maxfpsallowed) {
                cprintf_internal(ent, PRINT_HIGH, "minfps can't be greater then maxfps\n");
                minfpsallowed = oldminfps;
                return;
            }

            // check and set each client...
            for (clienti = 0; clienti < maxclients->value; clienti++) {
                if (proxyinfo[clienti].userinfo.maxfps == 0) {
                    addCmdQueue(client, QCMD_SETUPMAXFPS, 0, 0, 0);
                } else if (proxyinfo[clienti].userinfo.maxfps < minfpsallowed) {
                    addCmdQueue(client, QCMD_SETMINFPS, 0, 0, 0);
                }
            }
        }
    }

    if (minfpsallowed == 0) {
        cprintf_internal(ent, PRINT_HIGH, "minfps disabled\n");
    } else {
        cprintf_internal(ent, PRINT_HIGH, "minfps = %d\n", minfpsallowed);
    }
}

/**
 * Shared setter for ip_limit and ip_limit_vpn. Both are a count of players,
 * so only 0 (no limit) or a positive number makes sense. A negative value
 * is refused rather than clamped, so a stale config using the old
 * "negative means VPN only" convention gets noticed instead of silently
 * turning the limit off.
 *
 * Returns false (leaving *limit untouched) if the value was negative.
 */
static bool setIPLimit(int *limit, const char *name, char *arg) {
    int value = q2a_atoi(arg);

    if (value < 0) {
        Q_printf("%s must be 0 (no limit) or a positive number, ignoring \"%s\"\n", name, arg);
        return false;
    }
    *limit = value;
    return true;
}

/**
 * "ip_limit [n]" from a console: set (if given) and show the max number of
 * players allowed from the same IP address.
 */
void ipLimitRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg && !setIPLimit(&ip_limit, "ip_limit", gi.argv(startarg))) {
        cprintf_internal(ent, PRINT_HIGH, "ip_limit must be 0 (no limit) or a positive number\n");
    }
    cprintf_internal(ent, PRINT_HIGH, "ip_limit = %d\n", ip_limit);
}

/**
 * ip_limit from a config file.
 */
void ipLimitInit(char *arg) {
    setIPLimit(&ip_limit, "ip_limit", arg);
}

/**
 * "ip_limit_vpn [n]" from a console: set (if given) and show the max number
 * of VPN players allowed from the same VPN provider (ASN).
 */
void ipLimitVPNRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg && !setIPLimit(&ip_limit_vpn, "ip_limit_vpn", gi.argv(startarg))) {
        cprintf_internal(ent, PRINT_HIGH, "ip_limit_vpn must be 0 (no limit) or a positive number\n");
    }
    cprintf_internal(ent, PRINT_HIGH, "ip_limit_vpn = %d\n", ip_limit_vpn);
}

/**
 * ip_limit_vpn from a config file.
 */
void ipLimitVPNInit(char *arg) {
    setIPLimit(&ip_limit_vpn, "ip_limit_vpn", arg);
}

/**
 *
 */
void maxfpsallowedInit(char *arg) {
    maxfpsallowed = q2a_atoi(arg);
    if (minfpsallowed && maxfpsallowed && maxfpsallowed < minfpsallowed) {
        maxfpsallowed = minfpsallowed;
    }
}

/**
 *
 */
void minfpsallowedInit(char *arg) {
    minfpsallowed = q2a_atoi(arg);
    if (minfpsallowed && maxfpsallowed && maxfpsallowed < minfpsallowed) {
        minfpsallowed = maxfpsallowed;
    }
}

/**
 *
 */
void impulsesToKickOnRun(int startarg, edict_t *ent, int client) {
    unsigned int i = 0;
    int impulses = 0;
    char *cp = gi.argv(startarg);

    impulses = maxImpulses;
    if (Q_stricmp(cp, "ADD") == 0) {
        startarg++;
    } else if (Q_stricmp(cp, "RESET") == 0) {
        impulses = 0;
        startarg++;
    }

    while (startarg < gi.argc() && impulses < MAXIMPULSESTOTEST) {
        impulsesToKickOn[impulses] = q2a_atoi(gi.argv(startarg));
        impulses++;
        startarg++;
    }
    cprintf_internal(ent, PRINT_HIGH, "impulsestokickon = ");
    if (impulses) {
        cprintf_internal(ent, PRINT_HIGH, "%d", impulsesToKickOn[0]);
        for (i = 1; i < impulses; i++) {
            cprintf_internal(ent, PRINT_HIGH, ", %d", impulsesToKickOn[i]);
        }
        cprintf_internal(ent, PRINT_HIGH, "\n");
    } else {
        cprintf_internal(ent, PRINT_HIGH, "ALL\n");
    }
    maxImpulses = impulses;
}

/**
 *
 */
void impulsesToKickOnInit(char *arg) {
    while (*arg && maxImpulses < MAXIMPULSESTOTEST) {
        impulsesToKickOn[maxImpulses] = q2a_atoi(arg);
        maxImpulses++;
        while (*arg && *arg != ' ') {
            arg++;
        }
        SKIPBLANK(arg);
    }
}

/**
 * Load the MOTD content from disk
 */
void motdRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        FILE *fp;
        int len, currentlen;

        processString(motdFilename, gi.argv(startarg), sizeof(motdFilename), 0);
        fp = fopen(motdFilename, "rt");
        if (!fp) {
            cprintf_internal(ent, PRINT_HIGH, "MOTD file could not be opened\n");
        } else {
            motd[0] = 0;
            len = 0;
            while (fgets(buffer, 256, fp)) {
                currentlen = q2a_strlen(buffer);
                if (len + currentlen > sizeof(motd)) {
                    break;
                }
                len += currentlen;
                q2a_strcat(motd, buffer);
            }
            fclose(fp);
            cprintf_internal(ent, PRINT_HIGH, "MOTD Loaded\n");
        }
    } else {
        motdFilename[0] = 0;
        cprintf_internal(ent, PRINT_HIGH, "MOTD Cleared\n");
    }
}

/**
 *
 */
void stuffClientRun(int startarg, edict_t *ent, int client) {
    char *text;
    edict_t *enti;
    int clienti;

    // skip the first part (!stuff)
    text = getArgs();

    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    enti = getClientFromArg(client, ent, &clienti, text, &text);

    if (enti) {
        SKIPBLANK(text);
        if (startContains(text, "FILE")) {
            text += 4;
            SKIPBLANK(text);
            if (proxyinfo[clienti].stuffFile) {
                cprintf_internal(ent, PRINT_HIGH, "Client already being stuffed... please wait\n");
                return;
            }
            processString(buffer, text, sizeof (buffer) - 1, 0);
            proxyinfo[clienti].stuffFile = fopen(buffer, "rt");
            if (proxyinfo[clienti].stuffFile) {
                addCmdQueue(clienti, QCMD_STUFFCLIENT, 0, 0, 0);
                cprintf_internal(ent, PRINT_HIGH, "Stuffing client %d (%s)\n", clienti, NAME(clienti));
            } else {
                cprintf_internal(ent, PRINT_HIGH, "Can't find stuff file\n");
            }
        } else {
            if (*text == '\"') {
                text++;
                processString(buffer, text, sizeof (buffer) - 2, '\"');
            } else {
                processString(buffer, text, sizeof (buffer) - 2, 0);
            }
            q2a_strcat(buffer, "\n");
            stuffPlayer(enti, buffer);
            cprintf_internal(ent, PRINT_HIGH, "Command sent to client!\n");
        }
    } else {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !stuff %s [client commands | FILE <filename>]\n", PLAYERSPEC);
    }
}

/**
 *
 */
void stuffNextLine(edict_t *ent, int client) {
    if (!proxyinfo[client].stuffFile) {
        return;
    }

    if (fgets(buffer, sizeof (buffer), proxyinfo[client].stuffFile)) {
        q2a_strcat(buffer, "\n");
        stuffPlayer(ent, buffer);
        addCmdQueue(client, QCMD_STUFFCLIENT, 0, 0, 0);
    } else {
        fclose(proxyinfo[client].stuffFile);
        proxyinfo[client].stuffFile = 0;
    }
}

/**
 *
 */
void sayGroupRun(int startarg, edict_t *ent, int client) {
    char *text;
    char tmptext[MAX_STRING_CHARS];
    edict_t *enti;
    int8_t clienti, max;

    // skip the first part (!say_xxx)
    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    max = getClientsFromArg(client, ent, text, &text);
    if (max) {
        if (q2a_strlen(text) > MAX_STRING_CHARS - 40) {
            text[MAX_STRING_CHARS - 40] = 0;
        }
        for (clienti = 0; clienti < maxclients->value; clienti++) {
            if (proxyinfo[clienti].clientcommand & CCMD_SELECTED) {
                enti = getEnt((clienti + 1));

                Q_snprintf(tmptext, sizeof(tmptext), "(private message to: %s) %s\n", NAME(clienti), text);
                gi.cprintf(NULL, PRINT_CHAT, "%s", tmptext);
                if (ent) {
                    gi.cprintf(ent, PRINT_CHAT, "%s", tmptext);
                }

                Q_snprintf(tmptext, sizeof(tmptext), "(private message) %s\n", text);
                gi.cprintf(enti, PRINT_CHAT, "%s", tmptext);
            }
        }
    } else {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !say_group %s message\n", PLAYERSPECMULTI);
    }
}

/**
 *
 */
void sayPersonRun(int startarg, edict_t *ent, int client) {
    char *text;
    edict_t *enti;
    int clienti;
    char tmptext[MAX_STRING_CHARS];

    // skip the first part (!say_xxx)
    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    enti = getClientFromArg(client, ent, &clienti, text, &text);

    // make sure the text doesn't overflow the internal buffer...
    if (enti) {
        Q_snprintf(tmptext, sizeof(tmptext), "(private message to: %s) %s\n", NAME(clienti), text);
        gi.cprintf(NULL, PRINT_CHAT, "%s", tmptext);

        if (ent) {
            gi.cprintf(ent, PRINT_CHAT, "%s", tmptext);
        }

        Q_snprintf(tmptext, sizeof(tmptext), "(private message) %s\n", text);
        gi.cprintf(enti, PRINT_CHAT, "%s", tmptext);
    } else {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !say_person %s message\n", PLAYERSPEC);
    }
}

/**
 *
 */
void ipRun(int startarg, edict_t *ent, int client) {
    char *text;
    edict_t *enti;
    int clienti;
    char tmptext[100];

    // skip the first part (!ip)
    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    enti = getClientFromArg(client, ent, &clienti, text, &text);

    // make sure the text doesn't overflow the internal buffer...
    if (enti) {
        Q_snprintf(tmptext, sizeof(tmptext), "%s ip: %s\n", NAME(clienti), IP(clienti));
        cprintf_internal(ent, PRINT_HIGH, "%s", tmptext);
    } else {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !ip %s\n", PLAYERSPEC);
    }
}

/**
 *
 */
void kickRun(int startarg, edict_t *ent, int client) {
    char *text;
    char tmptext[100];
    int clienti;
    int max;

    // skip the first part (!say_xxx)
    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    max = getClientsFromArg(client, ent, text, &text);
    if (max) {
        gi.AddCommandString("\n");
        for (clienti = 0; clienti < maxclients->value; clienti++) {
            if (proxyinfo[clienti].clientcommand & CCMD_SELECTED) {
                Q_snprintf(tmptext, sizeof(tmptext), "kick %d\n", clienti);
                gi.AddCommandString(tmptext);
            }
        }
    } else {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !kick %s\n", PLAYERSPECMULTI);
    }
}

/**
 * Set a cvar on the server
 */
void cvarsetRun(int startarg, edict_t *ent, int client) {
    char cbuffer[256];
    char *cvar = gi.argv(startarg);

    if (gi.argc() < startarg + 1) {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !cvarset <cvarname> <value>\n");
    }
    processString(cbuffer, gi.argv(startarg + 1), 255, 0);
    if (Q_stricmp(cbuffer, "none") == 0) {
        cbuffer[0] = 0;
    }
    gi.cvar_set(cvar, cbuffer);
    cprintf_internal(ent, PRINT_HIGH, "%s = %s\n", cvar, cbuffer);
}

/**
 *
 */
void lockDownServerRun(int startarg, edict_t *ent, int client) {
    if (gi.argc() > startarg) {
        lockDownServer = getLogicalValue(gi.argv(startarg));
    }
    cprintf_internal(ent, PRINT_HIGH, "lock = %s\n", lockDownServer ? "Yes" : "No");
    // clear all the reconnect user info...
    q2a_memset(reconnectproxyinfo, 0x0, maxclients->value * sizeof (proxyreconnectinfo_t));
}

/**
 * Lock a player in place. They'll still be able to change their angles, shoot,
 * talk shit, etc. They will not be able to move though.
 *
 * If an expiration is set, the player will automatically thaw at that time.
 */
void freezeRun(int startarg, edict_t *ent, int client) {
    int targeti, secs = 0;
    char *text;
    edict_t *target;

    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    target = getClientFromArg(client, ent, &targeti, text, &text);
    if (isdigit(*text)) {
        secs = q2a_atoi(text);
    }

    if (target == NULL || Q_stricmp(text, "help") == 0) {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !freeze %s <seconds>\n", PLAYERSPEC);
        return;
    }
    if (proxyinfo[targeti].freeze.frozen) {
        cprintf_internal(NULL, PRINT_HIGH, "%s is already frozen\n", NAME(targeti));
        return;
    }
    addCmdQueue(targeti, QCMD_FREEZEPLAYER, 0.0, secs, "You're frozen\n");
}

/**
 * Unlock a frozen player.
 *
 * If an expiration is set when freezing a player they will automatically thaw
 * without needing to call this function.
 */
void unfreezeRun(int startarg, edict_t *ent, int client) {
    int targeti;
    char *text;
    edict_t *target;

    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    target = getClientFromArg(client, ent, &targeti, text, &text);
    if (target == NULL) {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !unfreeze %s\n", PLAYERSPEC);
        return;
    }
    if (!proxyinfo[targeti].freeze.frozen) {
        cprintf_internal(NULL, PRINT_HIGH, "%s is not frozen\n", NAME(targeti));
        return;
    }
    addCmdQueue(targeti, QCMD_UNFREEZEPLAYER, 0.0, 0, "You thawed\n");
}

/**
 * For testing the getPlayerFromArg func
 */
void testPlayerRun(int startarg, edict_t *ent, int client) {
    char *text;
    edict_t *enti;
    int clienti;

    text = getArgs();
    if (!ent) {
        while (*text != ' ') {
            text++;
        }
    }
    SKIPBLANK(text);
    enti = getClientFromArg(client, ent, &clienti, text, &text);

    if (enti) {
        cprintf_internal(ent, PRINT_HIGH, "%s\n", NAME(clienti));
    } else {
        cprintf_internal(ent, PRINT_HIGH, "[sv] !testplayer %s\n", PLAYERSPEC);
    }

}
