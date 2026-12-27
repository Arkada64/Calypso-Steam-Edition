/*
 * ps3recomp - Calypso Moddable: Steam P2P backend for np_vlan.h (PS3_NET_STEAM=1)
 *
 * np_vlan.c hands every public call here while PS3_NET_STEAM=1. App ID 480 (Spacewar).
 * With CMake -DCALYPSO_STEAM_SDK=ON the real backend is np_steam_sdk.cpp (Steamworks SDK headers + dll).
 * Without it, np_steam.c is a stub that only starts Steam and sends nothing.
 */
#ifndef PS3RECOMP_NP_STEAM_H
#define PS3RECOMP_NP_STEAM_H
#include <stdint.h>
#include "np_vlan.h"
#ifdef __cplusplus
extern "C" {
#endif
int      np_steam_active(void);              /* PS3_NET_STEAM=1 */
int      np_steam_on(void);
int      np_steam_state(void);
void     np_steam_ip(uint8_t ip[4], int wait_ms);
void     np_steam_keep_off(void);
void     np_steam_stop(void);
void     np_steam_handlers(np_vlan_packet_fn packet);
int      np_steam_send(const uint8_t ip[4], const uint16_t from[2], const uint16_t to[2], const void* data, uint32_t len);
void     np_steam_side_handler(np_vlan_side_fn fn);
int      np_steam_side(const uint8_t ip[4], const void* data, uint32_t len);
int      np_steam_quality(const uint8_t ip[4], np_vlan_quality_t* q);
void     np_steam_look(const uint8_t ip[4]);
void     np_steam_set_host(const uint8_t ip[4]);
uint32_t np_steam_lists(void);
int      np_steam_listed(const uint8_t ip[4]);
#ifdef __cplusplus
}
#endif
#endif
