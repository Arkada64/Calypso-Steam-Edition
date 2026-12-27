/*
 * ps3recomp - Calypso Moddable: Steam P2P prototype backend (PS3_NET_STEAM=1)
 *
 * Spacewar (App ID 480). It loads steam_api64.dll (Steamworks SDK) at run time, writes steam_appid.txt=480,
 * calls SteamAPI_Init and pumps SteamAPI_RunCallbacks on a thread. The master server is not used.
 *
 * This is the no-SDK stub: it starts Steam and sends nothing. The full backend is np_steam_sdk.cpp
 * (build with -DCALYPSO_STEAM_SDK=ON). This file still provides np_steam_active and the non-Windows stubs.
 */
#include "np_steam.h"
#include <stdlib.h>
#include <string.h>

int np_steam_active(void)
{
    const char* e = getenv("PS3_NET_STEAM");
    return e && e[0] == '1' && e[1] == 0;
}

#ifndef NP_STEAM_SDK      /* NP_STEAM_SDK: the full backend is np_steam_sdk.cpp (Steamworks SDK headers) */
#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile LONG s_state = NP_VLAN_CONNECTING, s_up, s_off, s_started, s_stop;
static HMODULE s_dll;
static int (*s_init)(void);
static void (*s_shutdown)(void);
static void (*s_callbacks)(void);
static np_vlan_packet_fn volatile s_packet;
static np_vlan_side_fn volatile s_side;
static uint8_t s_ip[4] = { 10, 77, 0, 1 };      /* TODO: from the SteamID, not the same for everybody */
static HANDLE s_thread;
static int s_told_send;

static void appid(void)
{
    FILE* f = fopen("steam_appid.txt", "rb");
    if (f) { fclose(f); return; }
    f = fopen("steam_appid.txt", "wb"); if (f) { fputs("480\n", f); fclose(f); }
}
static DWORD WINAPI pump(LPVOID unused)
{
    (void)unused;
    while (!InterlockedCompareExchange(&s_stop, 0, 0)) { if (s_callbacks) s_callbacks(); Sleep(10); }
    return 0;
}
int np_steam_on(void)
{
    static INIT_ONCE once = INIT_ONCE_STATIC_INIT; BOOL pending;
    if (InitOnceBeginInitialize(&once, 0, &pending, NULL) && pending) {
        InterlockedExchange(&s_started, 1);
        if (s_off) InterlockedExchange(&s_state, NP_VLAN_OFF);
        else {
            appid(); s_dll = LoadLibraryA("steam_api64.dll");
            if (!s_dll) fprintf(stderr, "[steam] steam_api64.dll is not beside the program: Steam backend off\n");
            else {
                s_init = (int (*)(void))(void*)GetProcAddress(s_dll, "SteamAPI_Init");
                s_shutdown = (void (*)(void))(void*)GetProcAddress(s_dll, "SteamAPI_Shutdown");
                s_callbacks = (void (*)(void))(void*)GetProcAddress(s_dll, "SteamAPI_RunCallbacks");
                if (!s_init || !s_callbacks) fprintf(stderr, "[steam] steam_api64.dll has no flat SteamAPI exports\n");
                else if (!s_init()) fprintf(stderr, "[steam] SteamAPI_Init failed: is Steam running and signed in? (Spacewar 480)\n");
                else {
                    InterlockedExchange(&s_up, 1); InterlockedExchange(&s_state, NP_VLAN_JOINED);
                    fprintf(stderr, "[steam] SteamAPI_Init ok, Spacewar 480; prototype: packets and room list are not wired yet\n");
                    s_thread = CreateThread(NULL, 0, pump, NULL, 0, NULL); if (s_thread) CloseHandle(s_thread);
                }
            }
            if (!s_up && !s_off) InterlockedExchange(&s_state, NP_VLAN_NO_SERVER);
        }
        InitOnceComplete(&once, 0, NULL);
    }
    return s_started ? 1 : 0;
}
int np_steam_state(void) { return s_up ? NP_VLAN_JOINED : (int)s_state; }
void np_steam_ip(uint8_t ip[4], int wait_ms) { (void)wait_ms; memcpy(ip, s_ip, 4); }
void np_steam_keep_off(void) { InterlockedExchange(&s_off, 1); InterlockedExchange(&s_state, NP_VLAN_OFF); }
void np_steam_stop(void)
{
    if (InterlockedExchange(&s_started, 0)) { InterlockedExchange(&s_stop, 1); if (s_shutdown && s_up) s_shutdown(); }
    InterlockedExchange(&s_up, 0); InterlockedExchange(&s_state, NP_VLAN_OFF);
}
void np_steam_handlers(np_vlan_packet_fn packet) { s_packet = packet; }
void np_steam_side_handler(np_vlan_side_fn fn) { s_side = fn; }
int np_steam_send(const uint8_t ip[4], const uint16_t from[2], const uint16_t to[2], const void* data, uint32_t len)
{
    (void)ip; (void)from; (void)to; (void)data; (void)len;
    if (!s_told_send++) fprintf(stderr, "[steam] send: TODO SteamNetworkingSockets P2P\n");
    return 0;
}
int np_steam_side(const uint8_t ip[4], const void* data, uint32_t len) { (void)ip; (void)data; (void)len; return 0; }
int np_steam_quality(const uint8_t ip[4], np_vlan_quality_t* q)
{
    (void)ip;
    if (q) { memset(q, 0, sizeof *q); q->state = 0; q->bars = q->rtt_ms = q->jitter_ms = -1; q->loss_pm = 0; }
    return 0;
}
void np_steam_look(const uint8_t ip[4]) { (void)ip; }
void np_steam_set_host(const uint8_t ip[4]) { (void)ip; }
uint32_t np_steam_lists(void) { return 0; }
int np_steam_listed(const uint8_t ip[4]) { (void)ip; return -1; }
#else
int np_steam_active(void) { return 0; }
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
#endif
#endif /* NP_STEAM_SDK */
