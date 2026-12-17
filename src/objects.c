#include <ngdevkit/neogeo.h>
#include "objects.h"
#include "ae.h"

_Static_assert(SIGNAL_PALETTE >= AE_COLOR_BASE + 3 * AE_VARIANTS, "overlapping color banks");
_Static_assert(DIGIT_TILE + 9 < 16384, "signal tiles outside C ROM");

/* Each signal occupies one independent SCB column. Test in signed screen
   coordinates before packing the 9-bit X so offscreen objects cannot wrap. */
static void hide(unsigned id) {
    *REG_VRAMADDR = ADDR_SCB3 + id;
    *REG_VRAMRW = 0;
}

static void tile(unsigned id, int x, int y, unsigned code) {
    if (x <= -16 || x >= SIXTH_VIEW) {
        hide(id);
        return;
    }
    *REG_VRAMADDR = id * 64;
    *REG_VRAMRW = code;
    *REG_VRAMRW = SIGNAL_PALETTE << 8;
    *REG_VRAMADDR = ADDR_SCB4 + id;
    *REG_VRAMRW = (uint16_t)x << 7;
    *REG_VRAMADDR = ADDR_SCB3 + id;
    *REG_VRAMRW = ((496u - y) << 7) | 1;
}

void sixth_objects_init(void) {
    // Glass, red, amber, green, walk, hand, enclosure and trim.
    static const uint16_t pens[16] = {0,      0x0712, 0x4f23, 0x7fdb, 0x0951, 0x4fb1,
                                      0x7ffb, 0x0054, 0x30fb, 0x7bfe, 0x7eff, 0x4f52,
                                      0x0112, 0x0323, 0x0c62, 0x7fa4};
    for (unsigned i = 0; i < 16; ++i) MMAP_PALBANK1[SIGNAL_PALETTE * 16 + i] = pens[i];
    *REG_VRAMMOD = 1;
    *REG_VRAMADDR = ADDR_SCB2 + SIGNAL_SPRITE;
    *REG_VRAMRW = 0x0fff;
    *REG_VRAMRW = 0x0fff;
}

void sixth_signals(uint16_t camera, uint16_t tick) {
    // The street grid spaces junctions more than one viewport apart.
    unsigned block = (camera + SIXTH_VIEW - 1) / SIXTH_BLOCK;
    int x = (int)(block * SIXTH_BLOCK) - camera;
    if (x <= -96 || block >= SIXTH_BLOCKS) {
        hide(SIGNAL_SPRITE);
        hide(WALK_SPRITE);
        return;
    }
    // Stagger adjacent lights. The last six seconds of green show a countdown.
    unsigned phase = (tick + 640 + block * 331) & 1023;
    unsigned light = phase < 480 ? 2 : phase < 600 ? 1 : 0;
    unsigned walk = phase < 120   ? WALK_TILE
                    : phase < 480 ? DIGIT_TILE + (539 - phase) / 60
                                  : STOP_TILE;
    tile(SIGNAL_SPRITE, x + sixth_signal_x(block) - 7, 62 + light * 8, SIGNAL_TILE + light);
    tile(WALK_SPRITE, x + sixth_pole_x(block) - 7, 101, walk);
}
