/*
 * ps3recomp - what names this PC to the server of the players' network (np_vlan.c, HELLO), so that somebody who is kept out does not come back under another name.
 *
 * Only fingerprints (SHA-256) leave the PC, and only to that server: nothing of it goes into a log, a file or to another player.
 */
#ifndef PS3RECOMP_NP_PCID_H
#define PS3RECOMP_NP_PCID_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

int np_pcid(uint8_t out[4][16]);      /* how many there are, 0 to 4. Takes some milliseconds: not on the title's thread */

#ifdef __cplusplus
}
#endif
#endif
