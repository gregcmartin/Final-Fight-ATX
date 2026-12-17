/* Cross-check the assembled AE code on the actual 68000, with no character
   graphics. A separate host-side reader computes the expected digest. */
#include "ae.h"
#include "route.h"

volatile uint32_t tour_digest;
volatile uint16_t tour_cases;

static uint32_t fold(uint32_t h, uint16_t v) { return ((h << 5) | (h >> 27)) ^ v; }

unsigned ae_verify(void) {
    AePlayers work = {0};
    unsigned flags = 0;
    uint32_t digest = 0x36414500;
    unsigned cases = 0;
    for (unsigned level = 0; level < 8; ++level) {
        for (unsigned sub = 0; sub < 4; ++sub) {
            if (sixth_camera(level, sub, 0, 1) < 0) continue;
            for (unsigned leader = 0; leader < 3; ++leader) {
                for (unsigned mask = 1; mask < 8; ++mask) {
                    for (unsigned i = 0; i < 3; ++i) {
                        AeSlot *p = &work.player[i];
                        p->active = (mask >> i) & 1;
                        p->x = 0x200;
                        p->y = 0x100;
                        p->y_fraction = 0x4567;
                        p->role = 0x7f;
                    }
                    digest = fold(digest, ae_enter(&work, level, sub, leader));
                    for (unsigned i = 0; i < 3; ++i) {
                        AeSlot *p = &work.player[i];
                        if (!p->active) continue;
                        digest = fold(digest, p->role);
                        digest = fold(digest, p->x);
                        digest = fold(digest, p->y);
                        if (p->origin != p->y || p->origin_fraction != p->y_fraction) return 0;
                    }
                    for (unsigned phase = 0; phase < 2; ++phase) {
                        ae_transition(&work, phase);
                        for (unsigned i = 0; i < 3; ++i) digest = fold(digest, work.player[i].role);
                    }
                    ++cases;
                }
            }
        }
    }
    tour_digest = digest;
    tour_cases = cases;
    if (cases == 378 && !ae_enter(&work, 8, 0, 0) && !ae_enter(&work, 7, 1, 0)) flags |= 1;
    const uint32_t tie[] = {100, 50, 100}, single[] = {0, 800, 400}, all[] = {0, 0, 0};
    if (ae_bonus_winners(tie) == 5 && ae_bonus_winners(single) == 2 && ae_bonus_winners(all) == 7)
        flags |= 2;

    AeCamera c = {0};
    c.limit = 1000;
    c.minimum = 100;
    c.x = 105;
    for (unsigned i = 0; i < 3; ++i) work.player[i].x = 200 + i * 20;
    ae_scroll_both(&work, &c);
    if (c.x == 101 && c.delta == -4 && c.state == 12) flags |= 4;
    ae_scroll_both(&work, &c);
    if (c.x == 100 && c.delta == -1) flags |= 8;
    work.player[2].x = 330;
    ae_scroll_both(&work, &c);
    if (c.x == 100) flags |= 16; // group straddles both thresholds
    work.player[0].x = work.player[1].x = 278;
    ae_scroll_both(&work, &c);
    if (c.x == 102 && c.delta == 2 && c.state == 4) flags |= 32;
    // Exercise every eligibility mask, including ties and unavailable players.
    AeSlot enemy = {0};
    static const int result[] = {-1, 1, 2, 1, 4, 4, 4, 4};
    enemy.x = 192;
    work.player[0].x = 160;
    work.player[1].x = 224;
    work.player[2].x = 189;
    for (unsigned mask = 0; mask < 8; ++mask) {
        for (unsigned i = 0; i < 3; ++i) work.player[i].state = (mask & (1u << i)) ? 2 : 1;
        if (ae_target(&work, &enemy) != result[mask]) return flags;
    }
    work.player[2].active = 0;
    if (ae_target(&work, &enemy) == 1 && work.low == 32) flags |= 64;
    uint8_t chosen[3] = {0, 6, 3};
    for (unsigned v = 0; v < AE_VARIANTS; ++v) {
        ae_color_inc(&chosen[0]);
        ae_color_dec(&chosen[1]);
        if (chosen[0] != (v + 1) % AE_VARIANTS || chosen[1] != (12 - v) % AE_VARIANTS) return flags;
    }
    if (chosen[2] == 3 && ae_palette(2, 6) == 180 && ae_palette(1, 7) == -1) flags |= 128;
    return flags;
}
