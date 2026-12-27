/*
 * ps3recomp - Calypso Moddable: full Steam P2P backend for np_vlan.h, built with the Steamworks SDK headers
 * (CMake: -DCALYPSO_STEAM_SDK=ON). Spacewar App ID 480. Only when the game runs with PS3_NET_STEAM=1.
 *
 * What it does:
 *   - np_vlan's 10.77.x.y addresses come from a hash of the player's SteamID64.
 *   - Each room host puts its room answer ("what our title says about its room") in a Steam Lobby (lobby data:
 *     game=CalypsoModdable, vip, owner, room=hex answer, peers=vip:steamid,...). A room search becomes a Steam lobby
 *     list request; each room in the answer is written a fake host IPv4 and given to the title, as the LAN server does.
 *   - Title packets go player to player over SteamNetworkingSockets (ConnectP2P, which also relays when two players
 *     cannot reach each other directly). Side packets are a second message type on the same connections.
 *   - Connection quality: connected = 5 bars; connecting = unknown; failed = no way. RTT is not measured (-1).
 *   - Host change: np_steam_set_host drops our lobby or creates one; title handles the rest.
 *
 * Limits: Steam must run and be signed in; steam_api64.dll must be beside the exe; loopback LAN still works.
 */
#if defined(_WIN32) && defined(NP_STEAM_SDK)
#include "np_steam.h"
#include "np_vlan.h"
#include <steam/steam_api.h>
#include <steam/isteamnetworkingsockets.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <thread>
#include <atomic>
#include <chrono>
#include <algorithm>

namespace {

const uint32_t ROOM_MAX = 476;
const uint32_t DATA_MAX = 2048;
const int MAX_LOBBIES = 64;
const char* GAME_TAG = "CalypsoModdable";
const uint8_t ASKER[4] = { 10, 77, 255, 254 };

static uint64_t now_ms(void)
{
    return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
static uint16_t be16(const uint8_t* p) { return (uint16_t)((p[0] << 8) | p[1]); }
static void wbe16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static int find_kind(const void* data, uint32_t n)
{
    const uint8_t* b = (const uint8_t*)data;
    return b && n > 8 && b[0] == 0xC3 && b[1] == 0x81 && !b[4] && (b[5] == 0x19 || b[5] == 0x1A) ? b[5] : 0;
}
static int is_room_blob(const uint8_t* b, uint32_t n)
{
    if (!(n > 176 && n <= ROOM_MAX && find_kind(b, n) == 0x1A)) return 0;
    #define IS(at, v) (b[at] == ((v) & 255) && b[(at) + 1] == (uint8_t)((v) >> 8))
    return IS(2, n - 4) && IS(6, n - 6) && IS(8, 0x8001u) && IS(10, 160u) && IS(172, 0x8002u) && IS(174, n - 176);
    #undef IS
}
static int is_lan_ip(const uint8_t ip[4]) { return ip && ip[0] == 10 && ip[1] == 77; }
static uint16_t vip_of_ip(const uint8_t ip[4]) { return (uint16_t)((ip[2] << 8) | ip[3]); }
static void ip_of_vip(uint8_t ip[4], uint16_t vip) { ip[0] = 10; ip[1] = 77; ip[2] = (uint8_t)(vip >> 8); ip[3] = (uint8_t)vip; }
static uint16_t vip_of_steamid(uint64_t id)
{
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < 8; i++) { h ^= (id >> (i * 8)) & 0xFF; h *= 1099511628211ull; }
    return (uint16_t)(1 + (uint32_t)(h % 0xFC00u));     // 0x0001..0xFC00: never x.0, never x.254/x.255
}
static std::string hex_enc(const uint8_t* b, size_t n)
{
    static const char* d = "0123456789abcdef"; std::string s; s.reserve(n * 2);
    for (size_t i = 0; i < n; i++) { s += d[b[i] >> 4]; s += d[b[i] & 15]; }
    return s;
}
static int hex_dec(const std::string& s, std::vector<uint8_t>& out)
{
    if (s.empty() || (s.size() & 1) || s.size() > ROOM_MAX * 2) return 0;
    out.resize(s.size() / 2);
    for (size_t i = 0; i < out.size(); i++) {
        int a = -1, b = -1;
        char c = s[i * 2], d = s[i * 2 + 1];
        if (c >= '0' && c <= '9') a = c - '0'; else if (c >= 'a' && c <= 'f') a = c - 'a' + 10; else if (c >= 'A' && c <= 'F') a = c - 'A' + 10;
        if (d >= '0' && d <= '9') b = d - '0'; else if (d >= 'a' && d <= 'f') b = d - 'a' + 10; else if (d >= 'A' && d <= 'F') b = d - 'A' + 10;
        if (a < 0 || b < 0) return 0;
        out[i] = (uint8_t)((a << 4) | b);
    }
    return 1;
}
static uint64_t parse_u64(const char* s)
{
    if (!s || !*s) return 0;
    uint64_t v = 0;
    for (; *s; s++) { if (*s < '0' || *s > '9') return 0; v = v * 10 + (uint64_t)(*s - '0'); }
    return v;
}
static int parse_ip(const char* s, uint8_t ip[4])
{
    if (!s) return 0;
    unsigned a, b, c, d;
    if (sscanf(s, "%u.%u.%u.%u", &a, &b, &c, &d) != 4) return 0;
    if (a > 255 || b > 255 || c > 255 || d > 255) return 0;
    ip[0] = (uint8_t)a; ip[1] = (uint8_t)b; ip[2] = (uint8_t)c; ip[3] = (uint8_t)d;
    return 1;
}

struct Peer {
    uint64_t sid = 0;
    uint16_t vip = 0;
    HSteamNetConnection conn = k_HSteamNetConnection_Invalid;
    int state = 0;                          // 0 none, 1 connecting, 2 up, 4 failed
    std::vector<std::vector<uint8_t>> pending;
    bool ever_up = false;
};

struct Backend {
    std::mutex m;
    bool started = false, up = false, off = false;
    np_vlan_packet_fn packet = nullptr;
    np_vlan_side_fn side = nullptr;
    HSteamPipe pipe = 0;
    uint64_t self_id = 0;
    uint16_t self_vip = 0;
    uint8_t self_ip[4] = { 10, 77, 0, 1 };
    uint8_t host_ip[4] = { 0, 0, 0, 0 };
    bool is_host = false;
    HSteamListenSocket listen = k_HSteamListenSocket_Invalid;
    uint64_t lobby = 0;
    bool creating = false;
    std::thread th;
    std::atomic<bool> running{ false };

    // title search (from broadcast) and host's room answer (to ASKER)
    uint8_t search[ROOM_MAX]; uint32_t search_len = 0;
    uint16_t search_from[2] = { 0, 0 }, search_to[2] = { 0, 0 };
    uint8_t room[ROOM_MAX]; uint32_t room_len = 0; uint64_t room_at = 0;

    // lobby list
    uint32_t lists = 0;
    bool want_list = false, have_list = false;
    uint64_t last_list_ms = 0;
    std::vector<uint16_t> listed;
    std::vector<uint64_t> last_lobbies;     // lobbies from the last LobbyMatchList result
    std::vector<uint64_t> asked_data;       // lobbies for which RequestLobbyData was sent

    // publisher
    std::string sent_room_hex, sent_roster;
    uint64_t last_ask_ms = 0, last_pub_ms = 0;

    std::vector<Peer> peers;
    std::unordered_map<uint16_t, uint64_t> known;   // vip -> SteamID64 (from rosters)

    // helpers (lock held unless noted)
    Peer* peer_by_vip(uint16_t vip);
    Peer* peer_by_conn(HSteamNetConnection c);
    Peer* peer_by_sid(uint64_t sid);
    Peer* add_peer(uint64_t sid);
    uint64_t sid_of_vip(uint16_t vip);
    void start_connect_l(uint16_t vip);
    std::string roster_l();
    std::string room_hex_l();

    // Steam API calls: only on the pump thread (except send_raw / ConnectP2P)
    void pump();
    void handle_msg(const CallbackMsg_t& msg);
    void handle_result(int id, const void* p);
    void handle_callback(int id, const void* p, uint32_t n);
    void on_created(const LobbyCreated_t* p);
    void on_lobby_list(int n);
    void on_conn_status(const SteamNetConnectionStatusChangedCallback_t* p);
    void on_lobby_data(const LobbyDataUpdate_t* p);
    void deliver_one(uint64_t lid, bool collect);
    void tick();
    void publish_lobby(bool force);
    void create_lobby();
    void leave_lobby();
    bool send_envelope(uint16_t vip, const std::vector<uint8_t>& env, bool queue);
    void receive_all();
    void dispatch(const uint8_t from_ip[4], const uint8_t* msg, uint32_t n);
    void init();
    void stop();
};

static Backend g;

Peer* Backend::peer_by_vip(uint16_t vip)
{
    for (auto& p : peers) if (p.vip == vip) return &p;
    return nullptr;
}
Peer* Backend::peer_by_conn(HSteamNetConnection c)
{
    if (c == k_HSteamNetConnection_Invalid) return nullptr;
    for (auto& p : peers) if (p.conn == c) return &p;
    return nullptr;
}
Peer* Backend::peer_by_sid(uint64_t sid)
{
    for (auto& p : peers) if (p.sid == sid) return &p;
    return nullptr;
}
Peer* Backend::add_peer(uint64_t sid)
{
    Peer* p = peer_by_sid(sid);
    if (p) return p;
    Peer q; q.sid = sid; q.vip = vip_of_steamid(sid);
    peers.push_back(q); return &peers.back();
}
uint64_t Backend::sid_of_vip(uint16_t vip)
{
    if (vip == self_vip) return self_id;
    auto it = known.find(vip);
    return it == known.end() ? 0 : it->second;
}
std::string Backend::roster_l()
{
    std::string s;
    auto add = [&s](uint16_t vip, uint64_t sid) {
        char b[64]; snprintf(b, sizeof b, "%04x:%llu", (unsigned)vip, (unsigned long long)sid);
        if (!s.empty()) s += ','; s += b;
    };
    add(self_vip, self_id);
    for (auto& p : peers) if (p.state == 2 && p.ever_up) add(p.vip, p.sid);
    if (s.size() > 9000) s.resize(9000);
    return s;
}
std::string Backend::room_hex_l()
{
    if (!room_len) return std::string();
    if (room_at && now_ms() > room_at + 90000) { room_len = 0; return std::string(); }
    return hex_enc(room, room_len);
}

void Backend::start_connect_l(uint16_t vip)
{
    if (!up || !vip || vip == self_vip) return;
    Peer* p = peer_by_vip(vip);
    if (p && (p->state == 1 || p->state == 2) && p->conn != k_HSteamNetConnection_Invalid) return;
    const uint64_t sid = sid_of_vip(vip);
    if (!sid || sid == self_id) return;
    if (!p) p = add_peer(sid);
    p->vip = vip;
    SteamNetworkingIdentity id; id.Clear(); id.SetSteamID(CSteamID(sid));
    const HSteamNetConnection c = SteamNetworkingSockets()->ConnectP2P(id, 0, 0, nullptr);
    if (c == k_HSteamNetConnection_Invalid) {
        p->state = 4;
        fprintf(stderr, "[steam] ConnectP2P failed for %llu\n", (unsigned long long)sid);
        return;
    }
    p->conn = c; p->state = 1; p->ever_up = false;
}

/* lock held */
bool Backend::send_envelope(uint16_t vip, const std::vector<uint8_t>& env, bool queue)
{
    if (!up || !vip || vip == self_vip) return false;
    Peer* p = peer_by_vip(vip);
    if (!p || (p->state != 1 && p->state != 2)) {
        if (!sid_of_vip(vip)) { want_list = true; return false; }     /* ask Steam for a fresh roster */
        start_connect_l(vip); p = peer_by_vip(vip);
    }
    if (!p) return false;
    if (p->state == 2 && p->conn != k_HSteamNetConnection_Invalid) {
        const EResult r = SteamNetworkingSockets()->SendMessageToConnection(p->conn, env.data(), (uint32_t)env.size(),
            k_nSteamNetworkingSend_Unreliable | k_nSteamNetworkingSend_NoDelay, nullptr);
        if (r == k_EResultOK) return true;
    }
    if (!queue) return false;
    if (p->pending.size() >= 64) p->pending.erase(p->pending.begin());
    p->pending.push_back(env);
    return true;
}

void Backend::dispatch(const uint8_t from_ip[4], const uint8_t* msg, uint32_t n)
{
    if (n < 1) return;
    if (msg[0] == 1) {
        if (n < 9) return;
        const uint16_t f[2] = { be16(msg + 1), be16(msg + 3) };
        const uint16_t t[2] = { be16(msg + 5), be16(msg + 7) };
        np_vlan_packet_fn fn = packet;
        if (fn) fn(from_ip, f, t, msg + 9, n - 9);
    } else if (msg[0] == 2) {
        np_vlan_side_fn fn = side;
        if (fn) fn(from_ip, msg + 1, n - 1);
    }
}

struct Got { uint8_t ip[4]; std::vector<uint8_t> data; };

void Backend::receive_all()
{
    std::vector<Got> got;
    {
        std::lock_guard<std::mutex> lk(m);
        if (!up) return;
        SteamNetworkingMessage_t* msgs[32];
        for (auto& p : peers) {
            if (p.state != 2 || p.conn == k_HSteamNetConnection_Invalid) continue;
            const int n = SteamNetworkingSockets()->ReceiveMessagesOnConnection(p.conn, msgs, 32);
            for (int i = 0; i < n; i++) {
                Got x; ip_of_vip(x.ip, p.vip);
                x.data.assign((const uint8_t*)msgs[i]->m_pData, (const uint8_t*)msgs[i]->m_pData + msgs[i]->m_cbSize);
                msgs[i]->Release();
                got.push_back(std::move(x));
            }
        }
    }
    for (auto& x : got) {
        if (!x.data.empty()) dispatch(x.ip, x.data.data(), (uint32_t)x.data.size());
    }
}

void Backend::on_conn_status(const SteamNetConnectionStatusChangedCallback_t* p)
{
    if (!p) return;
    const HSteamNetConnection c = p->m_hConn;
    const ESteamNetworkingConnectionState st = p->m_info.m_eState;
    if (st == k_ESteamNetworkingConnectionState_Connecting) {
        if (p->m_info.m_hListenSocket != k_HSteamListenSocket_Invalid)
            SteamNetworkingSockets()->AcceptConnection(c);
        return;
    }
    if (st == k_ESteamNetworkingConnectionState_Connected) {
        const uint64_t sid = p->m_info.m_identityRemote.GetSteamID64();
        if (!sid) return;
        std::lock_guard<std::mutex> lk(m);
        Peer* q = add_peer(sid);
        q->conn = c; q->state = 2; q->ever_up = true;
        for (auto& e : q->pending)
            SteamNetworkingSockets()->SendMessageToConnection(c, e.data(), (uint32_t)e.size(),
                k_nSteamNetworkingSend_Unreliable | k_nSteamNetworkingSend_NoDelay, nullptr);
        q->pending.clear();
        return;
    }
    if (st == k_ESteamNetworkingConnectionState_ClosedByPeer || st == k_ESteamNetworkingConnectionState_ProblemDetectedLocally) {
        std::lock_guard<std::mutex> lk(m);
        Peer* q = peer_by_conn(c);
        if (q) { q->conn = k_HSteamNetConnection_Invalid; q->state = 4; q->pending.clear(); }
        SteamNetworkingSockets()->CloseConnection(c, 0, nullptr, false);
    }
}

void Backend::on_created(const LobbyCreated_t* p)
{
    if (!p) return;
    uint64_t lid = 0;
    {
        std::lock_guard<std::mutex> lk(m);
        creating = false;
        if (p->m_eResult == k_EResultOK && p->m_ulSteamIDLobby) {
            lobby = p->m_ulSteamIDLobby; lid = lobby;
            sent_room_hex.clear(); sent_roster.clear();
        }
    }
    if (lid) {
        fprintf(stderr, "[steam] room lobby created: %llu\n", (unsigned long long)lid);
        publish_lobby(true);
    } else {
        fprintf(stderr, "[steam] CreateLobby failed: %d\n", (int)p->m_eResult);
    }
}

void Backend::publish_lobby(bool force)
{
    std::lock_guard<std::mutex> lk(m);
    if (!up || !is_host || !lobby) return;
    CSteamID id((uint64_t)lobby);
    if (force) {
        SteamMatchmaking()->SetLobbyData(id, "game", GAME_TAG);
        char b[32]; snprintf(b, sizeof b, "%u.%u.%u.%u", self_ip[0], self_ip[1], self_ip[2], self_ip[3]);
        SteamMatchmaking()->SetLobbyData(id, "vip", b);
        char o[32]; snprintf(o, sizeof o, "%llu", (unsigned long long)self_id);
        SteamMatchmaking()->SetLobbyData(id, "owner", o);
        sent_room_hex = "\x01"; sent_roster = "\x01";
    }
    const std::string rh = room_hex_l(), rs = roster_l();
    if (rh != sent_room_hex) {
        const bool had_room = sent_room_hex.size() > 1;
        if (SteamMatchmaking()->SetLobbyData(id, "room", rh.c_str())) {
            sent_room_hex = rh;
            if (!rh.empty() && !had_room) want_list = true;   /* room data just became available: ask for a fresh list */
        }
    }
    if (rs != sent_roster) { if (SteamMatchmaking()->SetLobbyData(id, "peers", rs.c_str())) sent_roster = rs; }
}

void Backend::create_lobby()
{
    {
        std::lock_guard<std::mutex> lk(m);
        if (!up || !is_host || lobby || creating) return;
        creating = true;
    }
    const SteamAPICall_t call = SteamMatchmaking()->CreateLobby(k_ELobbyTypePublic, 16);
    if (call == k_uAPICallInvalid) {
        std::lock_guard<std::mutex> lk(m); creating = false;
        fprintf(stderr, "[steam] CreateLobby call failed\n");
    }
}

void Backend::leave_lobby()
{
    uint64_t l = 0;
    {
        std::lock_guard<std::mutex> lk(m);
        l = lobby; lobby = 0; creating = false; sent_room_hex.clear(); sent_roster.clear();
    }
    if (l) { SteamMatchmaking()->LeaveLobby(CSteamID((uint64_t)l)); fprintf(stderr, "[steam] room lobby left\n"); }
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

void Backend::deliver_one(uint64_t lid, bool collect)
{
    if (!lid) return;
    CSteamID id((uint64_t)lid);
    const char* game = SteamMatchmaking()->GetLobbyData(id, "game");
    if (!game || strcmp(game, GAME_TAG)) return;
    const char* vipS = SteamMatchmaking()->GetLobbyData(id, "vip");
    const char* ownerS = SteamMatchmaking()->GetLobbyData(id, "owner");
    const char* roomS = SteamMatchmaking()->GetLobbyData(id, "room");
    const char* peersS = SteamMatchmaking()->GetLobbyData(id, "peers");
    if (!vipS || !ownerS) {
        bool ask = false;
        { std::lock_guard<std::mutex> lk(m);
          if (std::find(asked_data.begin(), asked_data.end(), lid) == asked_data.end()) { asked_data.push_back(lid); ask = true; } }
        if (ask) SteamMatchmaking()->RequestLobbyData(id);
        return;
    }
    uint8_t hip[4];
    if (!parse_ip(vipS, hip) || !is_lan_ip(hip)) return;
    const uint64_t owner = parse_u64(ownerS);
    if (!owner) return;
    const uint16_t hvip = vip_of_ip(hip);
    {
        std::lock_guard<std::mutex> lk(m);
        if (!self_id || !self_vip) return;          /* not identified yet: no lobby can be ours or theirs */
        if (owner == self_id || hvip == self_vip) return;   /* our own room lobby is not a room to list */
    }
    np_vlan_packet_fn fn = nullptr;
    uint16_t qfrom[2] = { 0, 0 }, qto[2] = { 0, 0 };
    {
        std::lock_guard<std::mutex> lk(m);
        known[hvip] = owner;
        if (peersS) {
            const char* p = peersS;
            while (*p) {
                const char* c = strchr(p, ',');
                const size_t len = c ? (size_t)(c - p) : strlen(p);
                const char* colon = (const char*)memchr(p, ':', len);
                if (colon && colon - p == 4) {
                    int a = hexval(p[0]), b = hexval(p[1]), d = hexval(p[2]), e = hexval(p[3]);
                    uint64_t sid = parse_u64(colon + 1);
                    if (a >= 0 && b >= 0 && d >= 0 && e >= 0 && sid)
                        known[(uint16_t)((a << 12) | (b << 8) | (d << 4) | e)] = sid;
                }
                p += len; if (*p == ',') p++;
            }
        }
        if (collect) listed.push_back(hvip);
        fn = packet;
        if (search_len) { memcpy(qfrom, search_from, 4); memcpy(qto, search_to, 4); }
    }
    if (!roomS || !*roomS || !fn || !search_len) return;
    std::vector<uint8_t> blob;
    if (!hex_dec(roomS, blob) || !is_room_blob(blob.data(), (uint32_t)blob.size())) return;
    uint8_t d[ROOM_MAX];
    const uint32_t dn = (uint32_t)blob.size();
    memcpy(d, blob.data(), dn); memcpy(d + 112, hip, 4);
    fn(hip, qto, qfrom, d, dn);
}

void Backend::on_lobby_list(int n)
{
    if (n < 0) return;
    std::vector<uint64_t> lids;
    for (int i = 0; i < n && i < 100; i++) {
        CSteamID l = SteamMatchmaking()->GetLobbyByIndex(i);
        const char* game = SteamMatchmaking()->GetLobbyData(l, "game");
        if (!game || !*game) { SteamMatchmaking()->RequestLobbyData(l); continue; }
        if (strcmp(game, GAME_TAG)) continue;
        lids.push_back(l.ConvertToUint64());
        if (lids.size() >= (size_t)MAX_LOBBIES) break;
    }
    {
        std::lock_guard<std::mutex> lk(m);
        last_lobbies = lids;
        listed.clear();
    }
    for (auto id : lids) deliver_one(id, true);
    {
        std::lock_guard<std::mutex> lk(m);
        lists++; have_list = true;
    }
}

void Backend::on_lobby_data(const LobbyDataUpdate_t* p)
{
    if (!p || !p->m_bSuccess || !p->m_ulSteamIDLobby) return;
    const uint64_t lid = p->m_ulSteamIDLobby;
    {
        std::lock_guard<std::mutex> lk(m);
        if (lid == lobby) return;
    }
    deliver_one(lid, false);
}

void Backend::tick()
{
    bool do_leave = false, do_create = false, do_list = false, do_ask = false, do_pub = false;
    uint8_t sq[ROOM_MAX]; uint32_t sn = 0; uint16_t sf[2] = { 0, 0 }, st[2] = { 0, 0 };
    np_vlan_packet_fn fn = nullptr;
    {
        std::lock_guard<std::mutex> lk(m);
        if (!up) return;
        const uint64_t now = now_ms();
        if (!is_host && lobby) do_leave = true;
        if (is_host && !lobby && !creating) do_create = true;
        if (is_host && lobby) do_pub = true;
        if (is_host && (last_ask_ms == 0 || now >= last_ask_ms + 1000) && search_len && packet) {
            last_ask_ms = now; sn = search_len; memcpy(sq, search, sn);
            memcpy(sf, search_from, 4); memcpy(st, search_to, 4);
            fn = packet; do_ask = true;
        }
        if (want_list && (last_list_ms == 0 || now >= last_list_ms + 1000)) { want_list = false; last_list_ms = now; do_list = true; }
    }
    if (do_leave) leave_lobby();
    if (do_create) create_lobby();
    if (do_pub) publish_lobby(false);
    if (do_ask && fn) {
        uint8_t asker[4] = { ASKER[0], ASKER[1], ASKER[2], ASKER[3] };
        fn(asker, sf, st, sq, sn);      /* to_title(ASKER, q.from, q.to, q.b, q.len) */
    }
    if (do_list) {
        SteamMatchmaking()->AddRequestLobbyListStringFilter("game", GAME_TAG, k_ELobbyComparisonEqual);
        SteamMatchmaking()->AddRequestLobbyListResultCountFilter(MAX_LOBBIES);
        SteamMatchmaking()->AddRequestLobbyListDistanceFilter(k_ELobbyDistanceFilterWorldwide);
        const SteamAPICall_t call = SteamMatchmaking()->RequestLobbyList();
        if (call == k_uAPICallInvalid) fprintf(stderr, "[steam] RequestLobbyList failed\n");
    }
}

void Backend::handle_result(int id, const void* p)
{
    if (id == LobbyCreated_t::k_iCallback) on_created((const LobbyCreated_t*)p);
    else if (id == LobbyMatchList_t::k_iCallback) on_lobby_list(((const LobbyMatchList_t*)p)->m_nLobbiesMatching);
}

void Backend::handle_callback(int id, const void* p, uint32_t n)
{
    if (id == SteamNetConnectionStatusChangedCallback_t::k_iCallback) {
        if (n >= sizeof(SteamNetConnectionStatusChangedCallback_t)) on_conn_status((const SteamNetConnectionStatusChangedCallback_t*)p);
    } else if (id == LobbyDataUpdate_t::k_iCallback) {
        if (n >= sizeof(LobbyDataUpdate_t)) on_lobby_data((const LobbyDataUpdate_t*)p);
    }
}

void Backend::handle_msg(const CallbackMsg_t& msg)
{
    if (msg.m_iCallback == SteamAPICallCompleted_t::k_iCallback) {
        if (msg.m_cubParam < (int)sizeof(SteamAPICallCompleted_t)) return;
        const SteamAPICallCompleted_t* c = (const SteamAPICallCompleted_t*)msg.m_pubParam;
        void* buf = malloc(c->m_cubParam ? c->m_cubParam : 1);
        bool failed = false;
        if (buf) {
            if (SteamAPI_ManualDispatch_GetAPICallResult(pipe, c->m_hAsyncCall, buf, c->m_cubParam, c->m_iCallback, &failed) && !failed)
                handle_result(c->m_iCallback, buf);
            free(buf);
        }
        return;
    }
    handle_callback(msg.m_iCallback, msg.m_pubParam, msg.m_cubParam);
}

void Backend::pump()
{
    while (running.load()) {
        if (pipe) {
            SteamAPI_ManualDispatch_RunFrame(pipe);
            CallbackMsg_t msg;
            while (pipe && SteamAPI_ManualDispatch_GetNextCallback(pipe, &msg)) {
                handle_msg(msg);
                SteamAPI_ManualDispatch_FreeLastCallback(pipe);
            }
        }
        tick();
        receive_all();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void Backend::init()
{
    {
        std::lock_guard<std::mutex> lk(m);
        if (off || started) return;
        started = true;
    }
    {
        FILE* f = fopen("steam_appid.txt", "rb");
        if (f) fclose(f);
        else { f = fopen("steam_appid.txt", "wb"); if (f) { fputs("480\n", f); fclose(f); } }
    }
    if (!SteamAPI_Init()) {
        fprintf(stderr, "[steam] SteamAPI_Init failed: is Steam running and signed in? (Spacewar 480)\n");
        return;
    }
    pipe = SteamAPI_GetHSteamPipe();
    SteamAPI_ManualDispatch_Init();
    self_id = SteamUser()->GetSteamID().ConvertToUint64();
    self_vip = vip_of_steamid(self_id);
    ip_of_vip(self_ip, self_vip);
    {
        std::lock_guard<std::mutex> lk(m);
        known[self_vip] = self_id;
        listen = SteamNetworkingSockets()->CreateListenSocketP2P(0, 0, nullptr);
        if (listen == k_HSteamListenSocket_Invalid) fprintf(stderr, "[steam] CreateListenSocketP2P failed\n");
        up = true;
        running = true;
    }
    th = std::thread(&Backend::pump, this);
    fprintf(stderr, "[steam] Spacewar 480 up: SteamID %llu, virtual address %u.%u.%u.%u\n",
        (unsigned long long)self_id, self_ip[0], self_ip[1], self_ip[2], self_ip[3]);
}

void Backend::stop()
{
    {
        std::lock_guard<std::mutex> lk(m);
        if (!started) return;
    }
    running = false;
    if (th.joinable()) th.join();
    leave_lobby();
    {
        std::lock_guard<std::mutex> lk(m);
        up = false; started = false;
    }
    for (auto& p : peers)
        if (p.conn != k_HSteamNetConnection_Invalid) SteamNetworkingSockets()->CloseConnection(p.conn, 0, nullptr, false);
    if (listen != k_HSteamListenSocket_Invalid) {
        SteamNetworkingSockets()->CloseListenSocket(listen);
        listen = k_HSteamListenSocket_Invalid;
    }
    SteamAPI_Shutdown();
    pipe = 0;
    {
        std::lock_guard<std::mutex> lk(m);
        peers.clear(); known.clear(); lobby = 0; creating = false;
        search_len = 0; room_len = 0; listed.clear(); last_lobbies.clear(); asked_data.clear();
        sent_room_hex.clear(); sent_roster.clear(); want_list = false; have_list = false;
        is_host = false; host_ip[0] = host_ip[1] = host_ip[2] = host_ip[3] = 0;
    }
    fprintf(stderr, "[steam] stopped\n");
}

} // namespace

extern "C" {

int np_steam_on(void)
{
    static std::once_flag once;
    std::call_once(once, [] { g.init(); });
    return 1;
}

int np_steam_state(void)
{
    std::lock_guard<std::mutex> lk(g.m);
    if (g.off) return NP_VLAN_OFF;
    if (g.up) return NP_VLAN_JOINED;
    return g.started ? NP_VLAN_NO_SERVER : NP_VLAN_CONNECTING;
}

void np_steam_ip(uint8_t ip[4], int wait_ms)
{
    (void)wait_ms;
    std::lock_guard<std::mutex> lk(g.m);
    if (g.up) memcpy(ip, g.self_ip, 4);
    else { ip[0] = 10; ip[1] = 77; ip[2] = 254; ip[3] = 1; }
}

void np_steam_keep_off(void)
{
    std::lock_guard<std::mutex> lk(g.m);
    g.off = true;
}

void np_steam_stop(void) { g.stop(); }

void np_steam_handlers(np_vlan_packet_fn packet)
{
    std::lock_guard<std::mutex> lk(g.m);
    g.packet = packet;
}

void np_steam_side_handler(np_vlan_side_fn fn)
{
    std::lock_guard<std::mutex> lk(g.m);
    g.side = fn;
}

int np_steam_send(const uint8_t ip[4], const uint16_t from[2], const uint16_t to[2], const void* data, uint32_t len)
{
    if (!ip || !from || !to || !data || !len || len > DATA_MAX) return 0;
    const uint8_t* b = (const uint8_t*)data;
    const int kind = find_kind(data, len);
    if (kind == 0x19) {
        if (len > ROOM_MAX) return 0;
        std::lock_guard<std::mutex> lk(g.m);
        memcpy(g.search, data, len); g.search_len = len;
        memcpy(g.search_from, from, 4); memcpy(g.search_to, to, 4);
        g.want_list = true;
        return 1;
    }
    if (is_lan_ip(ip) && ip[2] == ASKER[2] && ip[3] == ASKER[3]) {
        if (kind == 0x1A && is_room_blob(b, len)) {
            std::lock_guard<std::mutex> lk(g.m);
            const int changed = g.room_len != len || memcmp(g.room, data, len) != 0;
            memcpy(g.room, data, len); g.room_len = len; g.room_at = now_ms();
            if (changed) g.want_list = true;   /* a search that came before this capture gets a fresh list now */
        }
        return 1;
    }
    if (!is_lan_ip(ip)) return 0;
    std::vector<uint8_t> env;
    env.reserve(9 + len);
    env.push_back(1);
    uint8_t p[8]; wbe16(p, from[0]); wbe16(p + 2, from[1]); wbe16(p + 4, to[0]); wbe16(p + 6, to[1]);
    env.insert(env.end(), p, p + 8);
    env.insert(env.end(), b, b + len);
    std::lock_guard<std::mutex> lk(g.m);
    return g.send_envelope(vip_of_ip(ip), env, true) ? 1 : 0;
}

int np_steam_side(const uint8_t ip[4], const void* data, uint32_t len)
{
    if (!ip || !data || len < 1 || len > 1200 || !is_lan_ip(ip)) return 0;
    std::vector<uint8_t> env;
    env.reserve(1 + len);
    env.push_back(2);
    const uint8_t* b = (const uint8_t*)data;
    env.insert(env.end(), b, b + len);
    std::lock_guard<std::mutex> lk(g.m);
    return g.send_envelope(vip_of_ip(ip), env, false) ? 1 : 0;
}

int np_steam_quality(const uint8_t ip[4], np_vlan_quality_t* q)
{
    if (!ip || !is_lan_ip(ip)) return 0;
    std::lock_guard<std::mutex> lk(g.m);
    Peer* p = g.peer_by_vip(vip_of_ip(ip));
    if (!p) return 0;
    if (q) {
        memset(q, 0, sizeof *q);
        q->state = p->state;
        q->rtt_ms = q->jitter_ms = -1;
        q->loss_pm = 0;
        q->bars = p->state == 2 ? 5 : (p->state == 1 ? -1 : 0);
    }
    return 1;
}

void np_steam_look(const uint8_t ip[4])
{
    if (!ip || !is_lan_ip(ip)) return;
    std::lock_guard<std::mutex> lk(g.m);
    g.start_connect_l(vip_of_ip(ip));
}

void np_steam_set_host(const uint8_t ip[4])
{
    std::lock_guard<std::mutex> lk(g.m);
    if (ip && is_lan_ip(ip) && vip_of_ip(ip) == g.self_vip) {
        g.is_host = true;
        /* Keep the host we had as guest in host_ip, and keep or make that connection: we may go back to it. */
        if (is_lan_ip(g.host_ip) && vip_of_ip(g.host_ip) != g.self_vip)
            g.start_connect_l(vip_of_ip(g.host_ip));
    } else {
        g.is_host = false;
        if (ip && is_lan_ip(ip)) {
            memcpy(g.host_ip, ip, 4);
            g.start_connect_l(vip_of_ip(ip));
        }
        /* NULL keeps the last host_ip, so a later switch back can reconnect. */
    }
}

uint32_t np_steam_lists(void)
{
    std::lock_guard<std::mutex> lk(g.m);
    return g.lists;
}

int np_steam_listed(const uint8_t ip[4])
{
    if (!ip || !is_lan_ip(ip)) return -1;
    std::lock_guard<std::mutex> lk(g.m);
    if (!g.have_list) return -1;
    const uint16_t v = vip_of_ip(ip);
    for (uint16_t x : g.listed) if (x == v) return 1;
    return 0;
}

} // extern "C"

#elif defined(NP_STEAM_SDK)
/* not Windows: no Steam backend, but the symbols must link if this file is built */
extern "C" {
int np_steam_on(void) { return 0; }
int np_steam_state(void) { return NP_VLAN_NO_SERVER; }
void np_steam_ip(uint8_t ip[4], int wait_ms) { (void)wait_ms; ip[0] = 10; ip[1] = 77; ip[2] = 254; ip[3] = 1; }
void np_steam_keep_off(void) {}
void np_steam_stop(void) {}
void np_steam_handlers(np_vlan_packet_fn packet) { (void)packet; }
int np_steam_send(const uint8_t ip[4], const uint16_t from[2], const uint16_t to[2], const void* data, uint32_t len) { (void)ip; (void)from; (void)to; (void)data; (void)len; return 0; }
void np_steam_side_handler(np_vlan_side_fn fn) { (void)fn; }
int np_steam_side(const uint8_t ip[4], const void* data, uint32_t len) { (void)ip; (void)data; (void)len; return 0; }
int np_steam_quality(const uint8_t ip[4], np_vlan_quality_t* q) { (void)ip; if (q) { memset(q, 0, sizeof *q); q->bars = q->rtt_ms = q->jitter_ms = -1; } return 0; }
void np_steam_look(const uint8_t ip[4]) { (void)ip; }
void np_steam_set_host(const uint8_t ip[4]) { (void)ip; }
uint32_t np_steam_lists(void) { return 0; }
int np_steam_listed(const uint8_t ip[4]) { (void)ip; return -1; }
}
#endif
