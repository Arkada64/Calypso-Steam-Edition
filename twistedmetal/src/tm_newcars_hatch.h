#pragma once
/* Minion in the menus: where he and his driver stand, and from where one sees them. our notes 10 and 11: the hatch wide open, the chosen driver stands in it, hips up, 1 : 1, hands on its ring.
 * The numbers: a tool of ours (STAND, driver = place + it) and a tool of ours (cameras 1 2 3 B 9 A 7 4: as near as car, both barrels, open lid, driver and the flame on his head fit beside the page's words). */
#include <cstdint>
#include "ppu_recomp.h"

constexpr float k_minion_place[3] = { -16.35f, 23.f, -.9f }, k_minion_driver[3] = { -16.38f, 21.255f, 5.4f };
constexpr float k_minion_cams[8][3] = { { 14.01f, 55.97f, 12.13f }, { 1.20f, 66.77f, 7.53f }, { -46.12f, 44.08f, 27.59f }, { 20.42f, 55.04f, 17.52f }, { -22.56f, 67.24f, 7.81f }, { -22.36f, 70.50f, 7.86f }, { -7.60f, 34.10f, 2.10f }, { 19.57f, 11.32f, 1.83f } };
constexpr uint8_t MINION_ARM = 0x21;      /* how he holds a side arm: Axel's way, upright, clip 33 */
constexpr uint32_t MINION_FACE = 21;      /* camera 0, before the driver's face, as for the game's car of this row (Axel, who stands upright, too) */

void tm_newcar_hatch(ppu_context* ctx, const bool (&stands)[4]);      /* every frame of the menus, before their people are moved: does player n look at a car whose driver stands in the hatch? */
void tm_newcar_hatch_new();                                          /* the world of the menus is new */
