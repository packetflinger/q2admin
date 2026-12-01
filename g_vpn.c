/**
 * Basic VPN detection. Sadly, as VPN services have become
 * mainstream, some abusive players have started using them
 * to hide their identities to enable abuse.
 *
 * The feature will query an API for the player's IP address
 * to find out if it's from a VPN provider. If so, q2admin
 * can be configured to kick this player or just identity them.
 *
 * The default provider is https://vpnapi.io. There is a free
 * account option that allows for up to 1000 queries per day.
 * You'll need to register on that site and add the API key
 * to your config.
 *
 * Set vpn_provider to "vpndetection" to use https://vpndetection.io
 * instead, which answers without a key too; vpn_api_key then takes
 * its free key.
 */

#include "g_local.h"

char vpn_host[50] = VPNAPIHOST;

static void FinishVPNDetectionLookup(int i, const json_t *root);

/**
 * Initiates a lookup for the VPN status of a player edict using CURL. This is
 * a non-blocking call that will finish on a later framerun.
 */
void LookupVPNStatus(edict_t *ent) {
    char *request;
    proxyinfo_t *pi;
    char *addr;

    int i = getEntOffset(ent) - 1;
    if (!vpn_enable) {
        return;
    }
    pi = &proxyinfo[i];

    // already checking or already checked
    if (pi->vpn.state >= VPN_CHECKING) {
        return;
    }

    addr = net_addressToString(&pi->address, false, false, false);
    if (Q_stricmp(vpn_provider, "vpndetection") == 0) {
        Q_strncpy(vpn_host, VPNDETECTIONHOST, sizeof(vpn_host)-1);
        request = vpn_api_key[0] ? va("/%s?apikey=%s", addr, vpn_api_key) : va("/%s", addr);
    } else {
        Q_strncpy(vpn_host, VPNAPIHOST, sizeof(vpn_host)-1);
        request = va("/api/%s?key=%s", addr, vpn_api_key);
    }
    proxyinfo[i].vpn.state = VPN_CHECKING;
    proxyinfo[i].dl.initiator = ent;
    proxyinfo[i].dl.onFinish = FinishVPNLookup;
    Q_strncpy(pi->dl.path, request, sizeof(pi->dl.path)-1);

    HTTP_QueueDownload(&proxyinfo[i].dl);
}

/**
 * Callback when CURL finishes download. Parse resulting JSON
 */
void FinishVPNLookup(download_t *download, int code, byte *buff, int len) {
    vpn_t *v;
    json_t mem[128];
    const json_t *root, *security, *net;
    int i = getEntOffset(download->initiator) - 1;

    if (buff) {
        v = &proxyinfo[i].vpn;
        root = json_create(buff, mem, sizeof(mem)/sizeof(*mem));
        if (!root) {
            gi.dprintf("json parsing error\n");
            return;
        }

        if (Q_stricmp(vpn_provider, "vpndetection") == 0) {
            FinishVPNDetectionLookup(i, root);
        }

        security = json_getProperty(root, "security");
        if (security) {
            v->is_vpn = Q_stricmp((char *)json_getPropertyValue(security, "vpn"), "true") == 0;
            v->is_proxy = Q_stricmp((char *)json_getPropertyValue(security, "proxy"), "true") == 0;
            v->is_tor = Q_stricmp((char *)json_getPropertyValue(security, "tor"), "true") == 0;
            v->is_relay = Q_stricmp((char *)json_getPropertyValue(security, "relay"), "true") == 0;
            if (v->is_vpn || v->is_proxy || v->is_tor || v->is_relay) {
                v->state = VPN_POSITIVE;
            }
        }
        net = json_getProperty(root, "network");
        if (net) {
            proxyinfo[i].network = net_parseIPAddressMask(json_getPropertyValue(net, "network"));
            q2a_strncpy(proxyinfo[i].auton_sys_num, json_getPropertyValue(net, "autonomous_system_number"), sizeof(proxyinfo[i].auton_sys_num)-1);
        }

        if (v->state == VPN_POSITIVE && vpn_kick) {
            Q_snprintf(buffer, sizeof(buffer), "VPN connections not allowed, please reconnect without it\n");
            gi.cprintf(download->initiator, PRINT_HIGH, buffer);
            addCmdQueue(i, QCMD_DISCONNECT, 1, 0, buffer);
        }
        if (ip_limit_vpn > 0 && proxyinfo[i].vpn.state == VPN_POSITIVE) {
            int sameasn = 1;
            for (int j = 0; j < (int)maxclients->value; j++) {
               if (!proxyinfo[j].inuse || i == j) {
                   continue;
               }
               if (Q_stricmp(proxyinfo[j].auton_sys_num, proxyinfo[i].auton_sys_num) == 0) {
                   sameasn++;
               }
           }
           if (sameasn > ip_limit_vpn) {
               Q_snprintf(buffer, sizeof(buffer), "Too many connections from the same VPN provider\n");
               gi.cprintf(proxyinfo[i].ent, PRINT_HIGH, buffer);
               addCmdQueue(i, QCMD_DISCONNECT, 1, 0, buffer);
           }
        }
        gi.cprintf(NULL, PRINT_HIGH, "%s %s %s%s\n", NAME(i), net_addressToString(&proxyinfo[i].network, false, false, true), proxyinfo[i].auton_sys_num, (isVPN(i) ? " (VPN)" : ""));
    }
}

/**
 * Reads a vpndetection.io answer: its flags are top-level booleans, and an
 * answer can leave one out (the proxy flags need a key), which reads as false.
 */
static bool VPNDetectionFlag(const json_t *root, const char *name) {
    const json_t *flag = json_getProperty(root, name);
    return flag && json_getType(flag) == JSON_BOOLEAN && json_getBoolean(flag);
}

static void FinishVPNDetectionLookup(int i, const json_t *root) {
    vpn_t *v = &proxyinfo[i].vpn;
    const json_t *asn;
    const char *prefix, *number;

    v->is_vpn = VPNDetectionFlag(root, "is_vpn");
    v->is_tor = VPNDetectionFlag(root, "is_tor");
    v->is_relay = VPNDetectionFlag(root, "is_relay");
    v->is_proxy = VPNDetectionFlag(root, "is_resproxy") || VPNDetectionFlag(root, "is_dcproxy")
        || VPNDetectionFlag(root, "is_pubproxy");
    if (v->is_vpn || v->is_proxy || v->is_tor || v->is_relay) {
        v->state = VPN_POSITIVE;
    }

    asn = json_getProperty(root, "asn");
    if (asn) {
        prefix = json_getPropertyValue(asn, "prefix");
        number = json_getPropertyValue(asn, "asn");
        if (prefix) {
            proxyinfo[i].network = net_parseIPAddressMask(prefix);
        }
        if (number) {
            q2a_strncpy(proxyinfo[i].auton_sys_num, number, sizeof(proxyinfo[i].auton_sys_num)-1);
        }
    }
}

/**
 * Whether the client is coming from a VPN connection or not.
 */
bool isVPN(int clientnum) {
    if (!VALIDCLIENT(clientnum)) {
        return false;
    }
    if (!vpn_enable) {
        return false;
    }
    return proxyinfo[clientnum].vpn.state == VPN_POSITIVE;
}

/**
 * Display any players currently connected via a VPN
 */
void vpnUsersRun(int startarg, edict_t *ent, int client) {
    if (!vpn_enable) {
        gi.cprintf(NULL, PRINT_HIGH, "VPN tracking is currently disabled\n");
        return;
    }
    for (int i = 0; i < (int)maxclients->value; i++) {
        if (!proxyinfo[i].inuse) {
            continue;
        }

        if (proxyinfo[i].vpn.state == VPN_POSITIVE) {
            gi.cprintf(NULL, PRINT_HIGH, "  %s [%s - %s]\n", proxyinfo[i].name, net_addressToString(&proxyinfo[i].network, false, false, true), proxyinfo[i].auton_sys_num);
        }
    }
}
