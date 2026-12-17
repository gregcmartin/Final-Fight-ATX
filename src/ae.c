#include <ngdevkit/neogeo.h>
#include "ae.h"
#include "route.h"

#ifdef SIXTH_AE
typedef void (*Assign)(AePlayers *, AeSlot *);
static void apply(AePlayers *work, Assign fn) {
    for (unsigned i = 0; i < 3; ++i) {
        AeSlot *p = &work->player[i];
        if (p->active) fn(work, p);
    }
}

int ae_enter(AePlayers *work, unsigned level, unsigned sub, unsigned preferred) {
    static const Assign entry[] = {ae_intro_1, ae_intro_2, ae_intro_3};
    if (level >= 8 || sub >= 4 || preferred >= 3 || sixth_camera(level, sub, 0, 1) < 0) return 0;
    work->level = level;
    work->sublevel = sub;
    unsigned mask = 0;
    for (unsigned i = 0; i < 3; i++) {
        work->player[i].number = i;
        if (work->player[i].active) mask |= 1u << i;
    }
    apply(work, entry[preferred]);
    return ae_player_count(mask);
}

void ae_transition(AePlayers *work, int leaving) {
    if (sixth_camera(work->level, work->sublevel, 0, 1) >= 0)
        apply(work, leaving ? ae_outro : ae_middle);
}

#endif

void ae_controls(AeSlot *p, uint8_t neo_pressed) {
    // Directions are UDLR in CPS order. A, B, C already match bits 4..6.
    static const uint8_t directions[] = {0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15};
    p->previous = p->input;
    p->input = directions[neo_pressed & 15] | (neo_pressed & 0x70);
}

#ifdef SIXTH_AE
/* The supplied sprite banks have fifteen full-brightness RGB444 pens and
   a transparent final pen. Neo Geo uses pen zero for transparency. */
extern const uint16_t ae_colors[3][7][16];
int ae_palette(unsigned character, unsigned variant) {
    if (character >= 3 || variant >= AE_VARIANTS) return -1;
    return AE_COLOR_BASE + character * AE_VARIANTS + variant;
}

void ae_load_palettes(void) {
    for (unsigned c = 0; c < 3; c++) {
        for (unsigned variant = 0; variant < AE_VARIANTS; ++variant) {
            volatile uint16_t *dst = MMAP_PALBANK1 + ae_palette(c, variant) * 16;
            const uint16_t *src = ae_colors[c][variant];
            dst[0] = 0;
            for (unsigned i = 0; i < 15; ++i) {
                unsigned pen = src[i] & 0xfff;
                // Replicate the high bit of each nibble into the fifth color bit.
                dst[i + 1] = pen | ((pen & 0x800) << 3) | ((pen & 0x80) << 6) | ((pen & 8) << 9);
            }
        }
    }
}
#endif
