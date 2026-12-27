/* Repairs of the game itself that belong to no other file. */
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include "tm_guest.h"
#include "tm_newcars.h"

void func_007A4FF4_lifted(ppu_context* ctx);

/* The clock of the films: is the next picture due (1/24 s after the last one)? The game starts the next wait at the moment it woke
 * up, so every late wake-up stays in the film: it fell more and more behind its sound, whose store then ran empty and broke off for
 * 43 ms (11 times in the intro). The wait starts where the picture was due; four or more pictures late, the film stood still and
 * goes on from now. */
void func_007A4FF4(ppu_context* ctx)
{
    const uint32_t film = (uint32_t)ctx->gpr[3];
    const uint64_t last = vm_read64(film + 0x2B0), picture = vm_read64(film + 0x390);   /* ticks of the time base; last = -1: none shown yet */
    func_007A4FF4_lifted(ctx); drain(ctx);
    if (!(uint32_t)ctx->gpr[3] || last == UINT64_MAX) return;
    if (vm_read64(film + 0x2B0) - last < 5 * picture) vm_write64(film + 0x2B0, last + picture);
}

/* TM_OWN_STEREO=1, for comparing by ear: who has never chosen his speakers in the game's options (-1) gets the game's own stereo
 * mix (0) instead of 5.1 folded to stereo by us (cellAudio.c). Asked before the game looks at its option (0x6216B4). */
extern "C" void (*g_audio_out_asked_hook)(void);

#ifdef TM_EBOOT_V0106
#include <cstdlib>
#include <cstring>
extern "C" void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
namespace {
/* The legal and logo screens before the main menu each count down a timer in onEnter (the start time and length at +0x84/+0x88 or
 * +0x80/+0x84). They are virtual methods, called through the UI's tables, so a short length here makes each one leave by its normal
 * path on the next frame. TM_SKIP_SPLASH=0: keep the title's own times. */
struct Splash { uint32_t enter, dur_off; tm_ppu_fn orig; };
Splash s_splash[] = {
    { 0x00483120u, 0x84u, nullptr },      /* UiLegal_1 */
    { 0x004835DCu, 0x80u, nullptr },      /* UiLegal_2 */
    { 0x00483870u, 0x80u, nullptr },      /* UiLegal_3 */
    { 0x00483BC8u, 0x80u, nullptr },      /* UiLegal_4 */
    { 0x00484100u, 0x80u, nullptr },      /* UiLegal_havok */
    { 0x0048480Cu, 0x84u, nullptr },      /* UiLegal_HealthWarning */
    { 0x00484B10u, 0x80u, nullptr },      /* UiLegal_ESRB */
};
constexpr float SKIP_SECONDS = 0.05f;
bool splash_skip(void)
{
    static const bool on = [] { const char* e = getenv("TM_SKIP_SPLASH"); return !(e && e[0] == '0'); }();
    return on;
}
uint32_t float_bits(float f) { uint32_t w; memcpy(&w, &f, 4); return w; }
template <unsigned N>
void splash_enter(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    s_splash[N].orig(ctx); drain(ctx);
    if (!self || !splash_skip()) return;
    vm_write32(self + s_splash[N].dur_off, float_bits(SKIP_SECONDS));
    static bool said; if (!said) { said = true; fprintf(stderr, "[splash] screen 0x%08X skipped fast (TM_SKIP_SPLASH=0 keeps all)\n", s_splash[N].enter); fflush(stderr); }
}
constexpr void (*const k_splash_wrap[])(ppu_context*) = {
    splash_enter<0>, splash_enter<1>, splash_enter<2>, splash_enter<3>, splash_enter<4>, splash_enter<5>, splash_enter<6>,
};
void splash_install(void)
{
    if (!splash_skip()) return;
    for (unsigned i = 0; i < sizeof s_splash / sizeof s_splash[0]; i++) {
        s_splash[i].orig = ppu_lookup_function(s_splash[i].enter);
        if (s_splash[i].orig) ppu_register_function(s_splash[i].enter, k_splash_wrap[i]);
        else fprintf(stderr, "[splash] no function 0x%08X\n", s_splash[i].enter);
    }
}
}   // namespace
#endif
static void own_stereo(void) { if (vm_read8(0x011F71E8) == 0xFF) { vm_write8(0x011F71E8, 0); fprintf(stderr, "[sound] the game's own stereo mix (TM_OWN_STEREO)\n"); } }

/* The fire out of the exhaust pipes with turbo (5DBF8: type 34, or 35 for some cars): a thin breath of light that hides nothing, in daylight it was hardly there
 * (the owner, 12-24). Ours covers what is behind it: white and blue at the pipe, then orange, longer and thicker. Rows of the program's own tables of
 * particles (F7CD78 what flies out, F6FC20 what becomes of it: eight colours over its life, RGBA and how much it shines by itself).
 * TM_TURBO_FLAME=0: as it was. */
static void turbo_flames(void)
{
    const char* e = getenv("TM_TURBO_FLAME"); if (e && *e == '0') return;
    struct { uint32_t id; float life[2], rate, spread, speed[2], size[2], grow; } static const ROW[] = {
        { 0x34, { 5, 8 }, 14, 6, { 1.0f, 1.7f }, { .46f, .66f }, .10f },
        { 0x35, { 6, 9 }, 14, 6, { 1.25f, 2.0f }, { .5f, .72f }, .12f } };
    static const uint32_t COLOUR[8] = { 0xDCEEFFC4, 0xACD2FFBC, 0x88B4FFAC, 0xC4B4C89C, 0xFFBC6CA0, 0xFF943CA0, 0xDC601870, 0x80240400 }; static const uint8_t GLOW[8] = { 255, 255, 255, 255, 255, 230, 180, 90 };
    for (const auto& r : ROW) {
        const uint32_t fly = 0xF7CD78u + 0x58u * r.id, become = 0xF6FC20u + 0x120u * r.id;
        tm_float(fly + 0x08, r.life[0]); tm_float(fly + 0x0C, r.life[1]); tm_float(fly + 0x10, r.rate); tm_float(fly + 0x1C, r.spread);
        tm_float(fly + 0x24, r.speed[0]); tm_float(fly + 0x28, r.speed[1]); tm_float(fly + 0x38, r.size[0]); tm_float(fly + 0x3C, r.size[1]);
        for (uint32_t i = 0; i < 8; i++) { tm_float(become + 0x2C + 4 * i, r.grow * (float)(8 - i) / 8); vm_write32(become + 0xC4 + 8 * i, COLOUR[i]); vm_write8(become + 0xC8 + 8 * i, GLOW[i]); }
    }
}

/* Turbo and the motion blur of Evil HD (rsx_live_draw_rush): who drives with it, for every view behind a car. In within a quarter of a second, out within .7 s.
 * TM_TURBO_BLUR=0: as it was. */

/* Keep the two reward unlocks on even if the profile is loaded again (Warthog, Laser Pistol). */
static void reward_unlocks(void)
{
#ifdef TM_EBOOT_V0106
    constexpr uint32_t P = 0x011F71D8u;
    static const struct { uint16_t q, bit; } flags[] = {
        { 0x28, 4 }, { 0x30, 4 }, { 0x38, 4 },            /* Warthog: unlock item 4 */
        { 0x28, 0x25 }, { 0x30, 0x25 }, { 0x38, 0x25 },   /* Laser Pistol: unlock item 0x25 */
    };
    for (const auto& f : flags) {
        const uint32_t at = P + (uint32_t)f.q + (uint32_t)(7 - (f.bit >> 3));
        const uint8_t mask = (uint8_t)(1u << (f.bit & 7));
        const uint8_t v = vm_read8(at);
        if (!(v & mask)) vm_write8(at, (uint8_t)(v | mask));
    }
    static bool said; if (!said) { said = true; fprintf(stderr, "[unlock] Warthog and Laser Pistol are forced on in profile 0x%08X\n", P); fflush(stderr); }
#endif
}

extern "C" void rsx_live_draw_rush(int view, float how);
void tm_polish_frame(void)
{
    static const bool off = []{ const char* e = getenv("TM_TURBO_BLUR"); return e && *e == '0'; }(); reward_unlocks(); if (off) return;
    constexpr uint32_t VIEWS = 0x00FBB010u, VIEW_SIZE = 0x24A0u, KIND = 0x24A0u, CAMERA = 0x1E30u, VEHICLES = 0x012BB0F0u, V_WISH = 0xAA38u, V_TANK = 0x4D70u, V_DASH = 0x3E3Cu; static float how[4]; static auto last = std::chrono::steady_clock::now();
    const auto now = std::chrono::steady_clock::now(); const float d = std::min(std::chrono::duration<float>(now - last).count(), .1f); last = now;
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t view = VIEWS + VIEW_SIZE * i, at = vm_read8(view + CAMERA + 0x20u), car = vm_read32(view + KIND) == 1 && at < 16 ? vm_read32(VEHICLES + 4 * at) : 0;
        const bool turbo = car >= 0x10000u && car < 0x10000000u && ((tm_float(car + V_WISH) != 0 && tm_float(car + V_TANK) > 0) /* 5DB50 */ || vm_read8(car + V_DASH) != 0);
        how[i] = std::clamp(how[i] + (turbo ? d / .25f : -d / .7f), 0.f, 1.f); rsx_live_draw_rush((int)i, how[i] * how[i] * (3 - 2 * how[i]));
    }
}

void tm_polish_install(void)      /* the program is loaded, nothing of it runs yet */
{
#ifdef TM_EBOOT_V0106
    splash_install();
#endif
    { const char* e = getenv("TM_OWN_STEREO"); if (e && atoi(e)) g_audio_out_asked_hook = own_stereo; }
    /* The ranking server's number for this player, -1 = none. The game writes it when he signs in or leaves the network; until then it
     * is 0, which counts as signed in: after every won event it sent his score to nobody and opened a box about the error. */
    vm_write32(0x011F4128, 0xFFFFFFFF);
    turbo_flames();
}
