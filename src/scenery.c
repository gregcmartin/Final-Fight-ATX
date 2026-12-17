#include <ngdevkit/neogeo.h>
#include "route.h"

/* Each strip consists of 14 (tile, attribute) pairs in SCB1 order. */
extern const uint16_t scenery_map[][SIXTH_ROWS * 2];
extern const uint16_t scenery_palettes[SIXTH_PALETTES * 16];
enum { STRIPS = SIXTH_VIEW / 16 + 1 };
static uint16_t loaded[STRIPS];
_Static_assert(SIXTH_ROWS == 14, "adjust SCB1 transfer count");

void sixth_init(void) {
    for (unsigned i = 0; i < SIXTH_PALETTES * 16; ++i)
        MMAP_PALBANK1[SIXTH_FIRST_PAL * 16 + i] = scenery_palettes[i];

    *REG_VRAMMOD = 1;
    *REG_VRAMADDR = ADDR_SCB2 + 1;
    for (unsigned i = 0; i < STRIPS; ++i) {
        loaded[i] = 0xffff;
        *REG_VRAMRW = 0x0fff;
    }
}

/* Keep the world columns resident in a 21-slot ring. A 1-4 pixel scroll
   costs at most one tile column plus the strips' screen positions. */
void sixth_draw(uint16_t camera) {
    if (camera > SIXTH_END) camera = SIXTH_END;
    unsigned column = camera >> 4;
    unsigned slot = column % STRIPS;
    int16_t screen_x = -(int16_t)(camera & 15);
    *REG_VRAMMOD = 1;
    for (unsigned i = 0; i < STRIPS; i++, column++, screen_x += 16) {
        unsigned id = slot + 1;
        if (column < SIXTH_WIDTH / 16 && loaded[slot] != column) {
            const uint16_t *src = scenery_map[column];
            *REG_VRAMADDR = id * 64;
            // An entire block skip must also fit inside vertical blank.
            // Copy a column directly from ROM to the auto-increment port.
            __asm__ volatile(".rept 28\n\t"
                             "move.w (%0)+,(%1)\n\t"
                             ".endr"
                             : "+&a"(src)
                             : "a"(REG_VRAMRW)
                             : "cc", "memory");
            loaded[slot] = column;
            *REG_VRAMADDR = ADDR_SCB3 + id;
            *REG_VRAMRW = (496u << 7) | SIXTH_ROWS;
        }
        *REG_VRAMADDR = ADDR_SCB4 + id;
        *REG_VRAMRW = (uint16_t)screen_x << 7;
        if (++slot == STRIPS) slot = 0;
    }
}
