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

#ifndef G_REMOTE_H
#define G_REMOTE_H

#include <sys/types.h>
#include <sys/time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <fcntl.h>
#include <openssl/rsa.h>
#include <openssl/bn.h>
#include <openssl/pem.h>
#include <openssl/rand.h>
#include <openssl/err.h>

#define CLOUDFILE       "q2a_cloud.cfg"
#define MAGIC_CLIENT    (('C' << 24) + ('A' << 16) + ('2' << 8) + 'Q')
#define MAGIC_PEER      (('P' << 24) + ('A' << 16) + ('2' << 8) + 'Q')

#define NS_INT16SZ      2
#define NS_INADDRSZ     4
#define NS_IN6ADDRSZ    16

#define QUEUE_SIZE      0x55FF

/**
 * Framing. Everything sent over the connection, in both directions and
 * from the very first byte, is a series of frames:
 *
 *     length   4 bytes, little-endian: how many payload bytes follow
 *     payload  length bytes
 *
 * The payload is one or more whole commands (a command byte and its
 * data), as before. Once the connection is trusted and encryption is on,
 * the payload is those commands sealed with AES-128-GCM instead: the
 * ciphertext, then a GCM_TAG_LEN-byte tag. The length is never encrypted
 * and counts the ciphertext and tag. Each frame is sealed and opened on its
 * own, and a command never spans frames.
 *
 * Every frame gets its own GCM nonce, built as NIST SP 800-38D section
 * 8.2.1 describes (the same way as TLS 1.3 and SSH): 4 bytes for the
 * direction (CLOUD_DIR_*), then a 64-bit count of the frames already sent
 * that way under the current key, both big-endian. The nonce is never
 * sent; TCP keeps frames in order, so both ends count them. That way a
 * nonce can never repeat under one key, which GCM depends on. Both
 * directions share one key, and the direction keeps their nonces apart. A
 * new key (the handshake, or SCMD_KEY) starts the count at zero again.
 *
 * A frame that fails to open (altered, replayed, out of order or under the
 * wrong key) drops the connection: once the counts disagree, nothing after
 * it would open either.
 *
 * TCP delivers a stream, not messages, so without the length a receiver
 * can't tell where one batch of commands (or one block of ciphertext)
 * ends: a single recv() can return part of one, or several at once.
 *
 * A frame's payload can be at most CLOUD_FRAME_MAX bytes. A receiver that
 * gets a longer length treats it as a protocol error and drops the
 * connection, since it can't find the next frame. An empty frame is
 * allowed and ignored.
 */
#define CLOUD_FRAME_HEADER  4
#define CLOUD_FRAME_MAX     (QUEUE_SIZE - CLOUD_FRAME_HEADER)

// Most the cloudWrite*() functions will fill the outgoing queue to. The gap
// leaves room for the frame header and the tag encryption adds, so a full
// queue still makes a frame within CLOUD_FRAME_MAX. One more byte is kept
// back for CMD_KEYACK, which can't be dropped (see cloudRotateKeys()).
#define QUEUE_WRITE_MAX (QUEUE_SIZE - CLOUD_FRAME_HEADER - GCM_TAG_LEN - 1)

#define CA_FRAME        (cloud.frame_number)

// arg in seconds
#define FUTURE_CA_FRAME(t) (CA_FRAME + SECS_TO_FRAMES(t))

#define CLOUDCMD_LAYOUT "sv !cloud <status|(dis|en)able|rule>"


// Cloud Admin flags, enabled features
#define CFL_FRAGS       BIT(0)
#define CFL_CHAT        BIT(1)
#define CFL_TELEPORT    BIT(2)
#define CFL_INVITE      BIT(3)
#define CFL_FIND        BIT(4)
#define CFL_WHOIS       BIT(5)
#define CFL_SIGNALS     BIT(6)       // 64
#define CFL_DEBUG       BIT(11)      // 1024
#define CFL(f)          ((cloud.flags & CFL_##f) != 0)

#define MAX_MSG_LEN     1000

#define PING_FREQ_SECS  40
#define PING_MISS_MAX   3

#define RSA_LEN         256          // bytes, 2048 bits
#define CHALLENGE_LEN   16           // bytes
#define AESKEY_LEN      16           // bytes, 128 bits
#define GCM_NONCE_LEN   12           // bytes, 96 bits, the size GCM is made for
#define GCM_TAG_LEN     16           // bytes, 128 bits, on the end of every encrypted frame
#define CLOUD_DIR_TO_BACKEND   1     // GCM nonce prefix for frames we send
#define CLOUD_DIR_TO_FRONTEND  2     // and for frames the backend sends
#define AUTH_FAIL_LIMIT 3            // stop trying after
#define DIGEST_LEN      (SHA256_DIGEST_LENGTH)

#define TELE_NAME_MAX   20


/**
 * The various states of the cloud admin connection. A normal connection will
 * hang out in the TRUSTED state most of the time (unless disabled).
 */
typedef enum {
    CLOUD_STATE_DISABLED,            // not using CA at all
    CLOUD_STATE_DISCONNECTED,        // will try to connect when possible
    CLOUD_STATE_CONNECTING,          // mid connection
    CLOUD_STATE_CONNECTED,           // connected, but still authenticating
    CLOUD_STATE_TRUSTED              // authenticated and ready to go
} cloud_state_t;

#define CLOUD_OK    (cloud.state == CLOUD_STATE_TRUSTED)
#define STATE(s)    (cloud.state == CLOUD_STATE_##s)

typedef struct {
    byte      data[QUEUE_SIZE];
    size_t    length;
    uint32_t  index;                 // for reading
    size_t    framed;                // outgoing: bytes at the front already framed (and encrypted)
    bool      overrun;               // incoming: a read went past the data received
} message_queue_t;

/**
 * For pinging the server, if no reply after x frames, assuming connection is
 * broken and reconnect.
 */
typedef struct {
    bool  waiting;                   // we sent a ping, waiting for a pong
    uint32_t  frame_sent;            // when it was sent
    uint32_t  frame_next;            // when to send the next one
    uint8_t   miss_count;            // how many sent without a reply
} cloud_ping_t;

/**
 * Authenticating with a Cloud Admin server is a 4-way handshake. These
 * describe those levels.
 */
typedef enum {
    CLOUD_AUTH_SENT_CL_NONCE,
    CLOUD_AUTH_REC_KEY,
    CLOUD_AUTH_SENT_SV_NONCE,
    CLOUD_AUTH_REC_ACK,
} cloud_auth_t;

/**
 * Connection specific stuff. Also holds the asymmetric and symmetric
 * encryption keys and nonces.
 */
typedef struct {
    uint32_t socket;
    bool trusted;                    // is the server trusted?
    bool encrypted;                  // should we encrypt?
    bool have_keys;                  // do we have the shared keys?
    cloud_auth_t authstage;
    uint8_t auth_fail_count;

    // auth and encryption stuff
    byte cl_nonce[CHALLENGE_LEN];    // random data
    byte sv_nonce[CHALLENGE_LEN];    // random data
    // AES-128-GCM session keys, one per direction. They start out the same
    // and only differ for a moment during a key rotation (SCMD_KEY).
    byte send_key[AESKEY_LEN];       // seals frames we send
    uint64_t send_count;             // frames sealed with send_key so far
    byte recv_key[AESKEY_LEN];       // opens frames the backend sends
    uint64_t recv_count;             // frames opened with recv_key so far
    byte next_send_key[AESKEY_LEN];  // replaces send_key after the CMD_KEYACK frame
    bool send_key_pending;           // next_send_key is waiting to take over

    EVP_PKEY *public_key;            // our public key
    EVP_PKEY *private_key;           // our private key
    EVP_PKEY *server_key;            // CA server's public key

    EVP_CIPHER_CTX *e_ctx;           // encryption context
    EVP_CIPHER_CTX *d_ctx;           // decryption context

    fd_set set_r;                    // read
    fd_set set_w;                    // write
    fd_set set_e;                    // error
} cloud_connection_t;

/**
 * Where a background DNS lookup is up to. Changed only with atomic
 * operations, because the lookup thread and the game thread both change it.
 */
typedef enum {
    CLOUD_LOOKUP_PENDING,            // the thread is still looking up
    CLOUD_LOOKUP_DONE,               // finished, waiting for the game thread
    CLOUD_LOOKUP_ABANDONED           // no longer wanted, the thread frees it
} cloud_lookup_status_t;

/**
 * Hands a DNS lookup between the game thread and the lookup thread. The
 * thread only ever touches this, never cloud or cloud_config, so nothing
 * the game thread does while a lookup runs can race with it.
 */
typedef struct {
    int status;                      // a cloud_lookup_status_t
    char address[256];               // copy of cloud_addr
    char port[8];                    // cloud_port as text
    int err;                         // getaddrinfo()'s return value
    struct addrinfo *res;            // getaddrinfo()'s results
} cloud_lookup_t;

/**
 * Holds all info and state about the cloud admin connection
 */
typedef struct {
    cloud_state_t state;
    cloud_connection_t connection;
    uint32_t connect_retry_frame;
    uint32_t connection_attempts;
    uint32_t disconnect_count;
    uint32_t connected_frame;        // the frame when we connected
    struct addrinfo *addr;           // the address being tried, from addr_list
    struct addrinfo *addr_alt;       // the other family's address, tried if addr won't connect
    struct addrinfo *addr_list;      // everything getaddrinfo() returned, for freeaddrinfo()
    cloud_lookup_t *lookup;          // the DNS lookup in progress, if any
    uint32_t flags;
    uint32_t frame_number;
    char mapname[32];
    uint8_t maxclients;
    uint16_t port;
    message_queue_t queue_out;       // messages outgoing to central server
    message_queue_t queue_in;        // messages incoming from central server
    message_queue_t queue_recv;      // raw bytes received, not yet a whole frame
    cloud_ping_t ping;
} cloud_t;

/**
 * Major client (q2server) to server (q2admin server) commands.
 */
typedef enum {
    CMD_NULL,
    CMD_HELLO,
    CMD_QUIT,                        // server quit
    CMD_CONNECT,                     // player
    CMD_DISCONNECT,                  // player
    CMD_PLAYERLIST,
    CMD_PLAYERUPDATE,
    CMD_PRINT,
    CMD_COMMAND,                     // teleport, invite, etc
    CMD_PLAYERS,
    CMD_FRAG,                        // someone fragged someone else
    CMD_MAP,                         // map changed
    CMD_PING,
    CMD_AUTH,
    CMD_KEYACK,                      // switched to the key from SCMD_KEY
    CMD_SIGNAL                       // a player's signals changed, see cloudSignal()
} cloud_client_cmd_t;

/**
 * What happened in a CMD_SIGNAL.
 */
typedef enum {
    CLOUD_SIGNAL_RAISED,             // a signal started matching, or its score changed
    CLOUD_SIGNAL_CLEARED,            // a signal stopped matching
    CLOUD_SIGNAL_REMOVED             // the player's score reached the threshold, they're being removed
} cloud_signal_event_t;

/**
 * Server to client commands
 */
typedef enum {
    SCMD_NULL,
    SCMD_HELLOACK,
    SCMD_ERROR,
    SCMD_PONG,
    SCMD_COMMAND,
    SCMD_SAYCLIENT,
    SCMD_SAYALL,
    SCMD_AUTH,
    SCMD_TRUSTED,
    SCMD_KEY,
    SCMD_GETPLAYERS,
} cloud_server_cmd_t;

/**
 * Sub commands. These are initiated by players
 */
typedef enum {
    CMD_COMMAND_TELEPORT,
    CMD_COMMAND_INVITE,
    CMD_COMMAND_WHOIS
} cloud_cl_command_t;

/**
 * Cloud admin configuration
 */
typedef struct {
    char address[256];
    char cmd_invite[25];
    char cmd_seen[25];
    char cmd_teleport[25];
    char cmd_whois[25];
    char dns[3];
    bool enabled;
    bool encryption;
    int flags;
    int port;
    char private[256];
    char public[256];
    char serverkey[256];
    char uuid[37];
} cloud_config_t;

void        cloudInit(void);
void        cloudShutdown(void);
void        cloudFrame(void);
void        cloudPlayerConnect(edict_t *ent);
uint16_t    cloudPlayerPing(uint8_t cl);
void        cloudPlayerDisconnect(edict_t *ent);
uint8_t     cloudReadByte(void);
uint16_t    cloudReadShort(void);
int32_t     cloudReadLong(void);
char        *cloudReadString(void);
void        cloudReadData(void *out, size_t len);
#if defined(__GNUC__) || defined(__clang__)
void        cloudWriteString(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#else
void        cloudWriteString(const char *fmt, ...);
#endif
void        cloudWriteByte(uint8_t b);
void        cloudWriteLong(uint32_t i);
void        cloudWriteShort(uint16_t s);
void        cloudWriteData(const void *data, size_t length);
uint16_t    getport(void);

void        cloudPrint(uint8_t level, char *text);
void        cloudEchoCvar(const char *cmd);
void        cloudTeleport(uint8_t client_id, char *where);
void        cloudFrag(uint8_t victim, uint8_t attacker);
void        cloudPlayerUpdate(uint8_t cl, const char *ui);
void        cloudInvite(uint8_t cl, const char *text);
void        cloudWhois(uint8_t cl, const char *name);
void        cloudMap(const char *mapname);
void        cloudSignal(uint8_t cl, uint8_t event, uint32_t signal, const char *name, int32_t points, int32_t score);
void        cloudConnect(void);
void        cloudDisconnect(void);
void        cloudCheckConnection(void);
void        cloudSendMessages(void);
void        cloudReadMessages(void);
void        cloudParseMessage(void);
void        cloudParseCommand(void);
void        cloudPeerDisconnected(void);
void        cloudPing(void);
void        cloudPlayerList(void);
void        cloudSayHello(void);
void        cloudParsePong(void);
void        cloudParseError(void);
void        cloudSayClient(void);
void        cloudSayAll(void);
bool        cloudVerifyServerAuth(void);
void        cloudRotateKeys(void);
void        cloudDebugPrint(char *str);
void        cloudRun(int startarg, edict_t *ent, int client);
void        cloudConnectRun(int startarg, edict_t *ent, int client);
void        cloudDisconnectRun(int startarg, edict_t *ent, int client);
void        cloudReconnectRun(int startarg, edict_t *ent, int client);
void        cloudPrintf(char *fmt, ...);
void        cloudDPrintf(char *fmt, ...);
void        cloudReadConfigFile(void);
void        Cmd_Invite_f(edict_t *ent);
void        Cmd_Teleport_f(edict_t *ent);

extern cloud_t cloud;
extern cloud_config_t cloud_config;
extern cvar_t *gamelib;

#endif
