#pragma once
/*
 * The added cars, one entry a car: THE place where a car is added. BCUS98106 1.06, a tool of ours.
 *
 * A new car: a new entry AT THE END (the order is the order in the menus and in the ring of the pages; numbers never change again: saves, messages and paint know a car by them), then, if he has them, his own numbers in
 * tm_newcars_rows.inc and his drawings, the text of his specials and his tips in tm_newcars_art.h; without these the lender's stay. Everything else goes by this list. What is left out has a default that works.
 * number: 925..1027 (a row of the menus is a signed byte: 0..127), or 906 and 916, which the game never used. Next free: 929.
 */
#include <cstdint>
#include "tm_newcars_hatch.h"      /* where Minion and his driver stand in the menus */

struct TmNewCarFactory { uint32_t car, skin; uint8_t wheel; };      /* colours RRGGBB, wheel = number in the game's palette */
constexpr uint32_t TM_NEWCAR_WHITE = 0xFFFFFFu;
/* The rows of the game's car that is most like him: cameras, light. Then his own place, wheels on the road (z -4.4) and his middle where the other's is, and his driver's: on the seat of the match.
 * Numbers found with stand_view.py (our notes): the nine cameras drawn with the finished cars and the menus' driver.
 * arm: how he holds the side arm, 0x1E before his face, 0x1F out of the window. away: how much further away the cameras stand than for the car he is like (a long car would stick out of the picture).
 * cams: own places for the cameras, same directions: he is twice as high as the car he is like, no distance alone brings cab, lamps and bucket into the picture. 1 2 3 B 9 A 7 4 as in k_table (tm_newcars_menu.cpp) without FACE */
struct TmNewCarStand { uint32_t like; float place[3], driver[3], driver_size; uint8_t arm; float away = 1.f; const float (*cams)[3] = nullptr; };
/* engine: the car it is lent from, for the player's own car, split screen and everybody else's (bank and .xfx of rcars/ belong together). fold: whose folding launchers the car's file carries, 8 letters at most. semis: semitones, may have fractions.
 * Loudness needs no hand: measured over idle, gears, top, rev and air, all three stay inside the range of the game's sixteen (our notes).
 * without: what the donor's .xfx holds besides the engine and ours must not have. The Outlaw is a police car: his siren wails as long as another player or the computer drives him; a taxi has none. */
struct TmNewCarSound { const char *engine, *fold; float semis; const char* without; };
/* His special attacks. LENDERS: he has the lender's own ones. A kind of its own is built in tm_newcars_special.cpp; the first ones are numbered like the entries here. */
enum TmNewCarSpecial : int { TM_SPECIAL_LENDERS = -1, TM_SPECIAL_CRAZY8, TM_SPECIAL_YELLOW, TM_SPECIAL_TWISTER, TM_SPECIAL_DRAGULA, TM_SPECIAL_SLAM, TM_SPECIAL_MINION };
struct TmNewCarPad { double hz; uint8_t a[3], b[3]; };      /* how his special shakes in the hand, and the two colours of the pad's light (tm_pad_feel.h) */

struct TmNewCarEntry {
    uint32_t number;
    uint32_t show;                       /* his place in the 3D world of the menus, 0 = none: the lender's model stands there. Its tables have 25 rows; free are 3 6 7 11 16 22 23, and his menu model carries 900 + this number. Seven cars at most fit into the memory */
    uint32_t lender;                     /* the number in the car's files (vehicle+0x68): the SAME on every PC, messages go by it */
    const char *file, *pre;              /* name of the files (8 letters at most) and of the paint files */
    const char16_t* name;                /* 15 letters at most */
    const char *balance, *balance_small; /* in a mod's balance.csv: <balance>_INITIAL_HEALTH, "<balance_small> - HackTime" .. */
    TmNewCarSpecial special = TM_SPECIAL_LENDERS;
    TmNewCarFactory paint[5] = { { 0x151618, TM_NEWCAR_WHITE, 5 }, { 0x3A0A0C, TM_NEWCAR_WHITE, 5 }, { 0x1C2549, TM_NEWCAR_WHITE, 2 }, { 0x151618, TM_NEWCAR_WHITE, 0 }, { 0x444728, 0x232C1B, 1 } };      /* the five factory looks: number = skin. The first car colour is that of the factory paint: paint_final.py KEY has the same */
    const char16_t* paints[2] = { u"Factory", u"Second Coat" };      /* the names of the first two; the other three are the game's own words */
    TmNewCarSound sound = { "muscle", "muscle", 0, nullptr };
    TmNewCarPad pad = { 20, { 255, 130, 0 }, { 255, 40, 0 } };
    bool one_seat = false, tiny_driver = false;      /* nobody beside the driver | the car is shut all round: his driver is .001 big and sits before the left slit, where his side arms start. He must be there: guns, voices and launchers ask for him */
    TmNewCarStand stand = {};            /* only with a place of his own in the menus */
};

/* Mr. Slam, 24.5 x 10.5 x 11.9 ft: as near as his boxes (cab with lamps, hood, bucket, wheels, guns) fit beside the words of the page: runs/j8s_u_fit.py. 7 looks at the front wheel, from 2.3 times as far for a wheel 2.3 times as large. 21:9 and wider show more at the sides, never less above */
/* B is the online room: its header covers the upper quarter of the picture */
constexpr float k_slam_cams[8][3] = { { 14.02f, 51.f, 10.22f }, { 2.9f, 57.22f, 5.88f }, { -45.73f, 44.45f, 27.72f }, { 18.8f, 55.9f, 16.78f }, { -15.73f, 59.25f, 6.61f }, { -15.77f, 62.29f, 6.52f }, { -7.6f, 34.1f, 2.1f }, { 20.12f, 13.26f, 1.24f } };

constexpr TmNewCarEntry k_newcar_list[] = {
    { .number = 925, .show = 3, .lender = 914, .file = "crazy8", .pre = "c8", .name = u"Crazy 8", .balance = "CRAZY8", .balance_small = "crazy8", .special = TM_SPECIAL_CRAZY8,
      .paint = { { 0xAE905A, TM_NEWCAR_WHITE, 5 }, { 0x12442C, TM_NEWCAR_WHITE, 5 }, { 0x1C2549, TM_NEWCAR_WHITE, 2 }, { 0x151618, TM_NEWCAR_WHITE, 0 }, { 0x444728, 0x232C1B, 1 } }, .paints = { u"Old Number 8", u"Pool Hall" },      /* .., Union Jack, Flames, Camo */
      .sound = { "roadboat", "classic", 0.0f, nullptr },            /* lumpy old hot rod */
      .pad = { 50, { 120, 170, 255 }, { 255, 255, 255 } },          /* electricity */
      .stand = { 10, { -16.67f, 23.f, -2.02f }, { -17.01f, 22.71f, -1.32f }, .925f, 0x1F } },
    { .number = 926, .show = 11, .lender = 910, .file = "yjacket", .pre = "yj", .name = u"Yellow Jacket", .balance = "YELLOWJACKET", .balance_small = "yellowjacket", .special = TM_SPECIAL_YELLOW,
      .paint = { { 0x9E8F72, TM_NEWCAR_WHITE, 5 }, { 0xB89316, 0x121214, 1 }, { 0x1C2549, TM_NEWCAR_WHITE, 2 }, { 0x151618, TM_NEWCAR_WHITE, 0 }, { 0x6E6045, 0x4A3C2A, 1 } }, .paints = { u"City Cab", u"Wasp" },
      .sound = { "suv", "muscle", -2.5f, "siren_outlaw" },          /* big lazy V8 */
      .pad = { 18, { 255, 190, 0 }, { 255, 90, 0 } },
      .stand = { 10, { -16.35f, 23.f, -2.04f }, { -14.97f, 22.82f, -1.75f }, .9f, 0x1E } },
    { .number = 927, .show = 7, .lender = 901, .file = "twister", .pre = "twi", .name = u"Twister", .balance = "TWISTER", .balance_small = "twister", .special = TM_SPECIAL_TWISTER,
      .paint = { { 0x415CAA, TM_NEWCAR_WHITE, 5 }, { 0x1D222E, 0xE2E6EC, 0 }, { 0x1C2549, TM_NEWCAR_WHITE, 2 }, { 0x151618, TM_NEWCAR_WHITE, 0 }, { 0x444728, 0x232C1B, 1 } }, .paints = { u"Sponsors", u"Whirlwind" },
      .sound = { "crimson", "crimson", 4.0f, nullptr },             /* racing engine */
      .pad = { 10, { 90, 140, 170 }, { 200, 220, 230 } },           /* the storm */
      .one_seat = true,
      .stand = { 1, { -17.93f, 23.f, -2.85f }, { -17.76f, 21.68f, -2.75f }, .725f, 0x1E } },
    { .number = 916, .show = 16, .lender = 910, .file = "dragula", .pre = "dra", .name = u"Dragula", .balance = "DRAGULA", .balance_small = "dragula", .special = TM_SPECIAL_DRAGULA,
      .paint = { { 0x151618, TM_NEWCAR_WHITE, 5 }, { 0x3A0A0C, TM_NEWCAR_WHITE, 5 }, { 0x1C2549, TM_NEWCAR_WHITE, 2 }, { 0x151618, TM_NEWCAR_WHITE, 0 }, { 0x444728, 0x232C1B, 1 } }, .paints = { u"Black Lacquer", u"Hellfire" },
      .sound = { "muscle", "muscle", -3.0f, nullptr },              /* Death Warrant's V8 with the blower, three semitones bigger (loops and gear changes as clean as the donor's: our notes) */
      .pad = { 20, { 255, 70, 60 }, { 255, 150, 30 } },             /* the light red skull, the fire of the turbine */
      .stand = { 10, { -16.35f, 23.f, -.92f }, { -18.45f, 22.37f, -1.79f }, 1.f, 0x1E, 1.3f } },
    { .number = 906, .show = 6, .lender = 910, .file = "mrslam", .pre = "slm", .name = u"Mr. Slam", .balance = "MRSLAM", .balance_small = "mrslam", .special = TM_SPECIAL_SLAM,
      .paint = { { 0xA08552, TM_NEWCAR_WHITE, 5 }, { 0x3A3D40, TM_NEWCAR_WHITE, 5 }, { 0x1C2549, TM_NEWCAR_WHITE, 2 }, { 0x151618, TM_NEWCAR_WHITE, 0 }, { 0x444728, 0x232C1B, 1 } }, .paints = { u"Site Yellow", u"Pig Iron" },
      .sound = { "cab", "muscle", -1.5f, nullptr },                 /* Darkside's big diesel, a semitone and a half lower. Beside Junkyard Dog's (louder when it stands, thin and hoarse at the top) it stays deep: 251 Hz in the middle of the sound at full speed against 334; as loud as Darkside. engine.py: loops and gear changes as clean as his */
      .pad = { 20, { 255, 190, 40 }, { 255, 190, 40 } },            /* the yellow of a building site */
      .stand = { 10, { -16.35f, 23.f, -.9f }, { -16.95f, 21.87f, 3.55f }, 1.f, 0x1E, 1.f, k_slam_cams } },
    /* 923 in the trees that make him; 928 from here on. His menu model says 923 = place 23 */
    { .number = 928, .show = 23, .lender = 910, .file = "minion", .pre = "min", .name = u"Minion", .balance = "MINION", .balance_small = "minion", .special = TM_SPECIAL_MINION,
      .paint = { { 0x4A4434, TM_NEWCAR_WHITE, 5 }, { 0x201C1A, TM_NEWCAR_WHITE, 5 }, { 0x1C2549, TM_NEWCAR_WHITE, 2 }, { 0x151618, TM_NEWCAR_WHITE, 0 }, { 0x444728, 0x232C1B, 1 } }, .paints = { u"Olive Drab", u"Scorched" },
      .sound = { "towtruck", "muscle", -4.0f, nullptr },            /* Junkyard Dog's old diesel, four semitones lower: a tank that stands and shakes (sound at 95 Hz when idle, 131 in first gear; Mr. Slam 140 and 286), another engine than the loader's; loops as clean as the donor's. engine.py: inside the range of the game's sixteen */
      .pad = { 20, { 255, 60, 20 }, { 255, 60, 20 } },              /* hellfire */
      .tiny_driver = true,
      .stand = { 10, { k_minion_place[0], k_minion_place[1], k_minion_place[2] }, { k_minion_driver[0], k_minion_driver[1], k_minion_driver[2] }, 1.f, MINION_ARM, 1.f, k_minion_cams } },      /* tm_newcars_hatch.h */
};
constexpr uint32_t TM_MINION_K = 5, TM_MINION = k_newcar_list[TM_MINION_K].number; static_assert(k_newcar_list[TM_MINION_K].special == TM_SPECIAL_MINION);
constexpr uint32_t TM_NEWCARS = sizeof k_newcar_list / sizeof *k_newcar_list;      /* entries. In the running program there can be more: tm_newcars_n (tm_newcars.h) */

namespace newcar_list {
constexpr uint32_t length(const char* s) { uint32_t n = 0; while (s[n]) n++; return n; }
constexpr bool good()
{
    for (uint32_t k = 0; k < TM_NEWCARS; k++) {
        const TmNewCarEntry& c = k_newcar_list[k]; const uint32_t row = c.number - 900u; uint32_t letters = 0; while (c.name[letters]) letters++;
        if (!(row == 6u || row == 16u || (row >= 25u && row < 128u)) || c.lender < 900u || c.lender > 924u || c.lender == 924u || !letters || letters > 15u || !length(c.file) || length(c.file) > 8u || length(c.balance) > 24u) return false;
        if (!c.sound.engine || length(c.sound.engine) > 15u || !c.sound.fold || length(c.sound.fold) > 8u) return false;
        if (c.show != 0 && c.show != 3u && c.show != 6u && c.show != 7u && c.show != 11u && c.show != 16u && c.show != 22u && c.show != 23u) return false;
        for (uint32_t i = 0; i < k; i++) if (k_newcar_list[i].number == c.number || (c.show && k_newcar_list[i].show == c.show)) return false; }
    return true;
}
static_assert(good(), "a number or a place in the menus twice, or a name too long");
}
