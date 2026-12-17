#include <stdint.h>
#include <ngdevkit/neogeo.h>
static const unsigned char slots[32] = {0, 1, 2,  3,  4,  5,  6,  7,  8, 9, 10, 11, 12, 13, 14, 15,
                                        8, 9, 10, 11, 12, 13, 14, 15, 8, 9, 10, 11, 12, 13, 14, 15};
void score_backdrop(int visible) {
    static int shown;
    if (shown == visible) return;
    shown = visible;
    if (!visible) {
        *REG_VRAMADDR = ADDR_SCB3 + 320;
        for (int x = 0; x < 20; x++) *REG_VRAMRW = 0;
        return;
    }
    MMAP_PALBANK1[251 * 16 + 1] = 0x0012;
    MMAP_PALBANK1[251 * 16 + 2] = 0x0123;
    MMAP_PALBANK1[251 * 16 + 3] = 0x0011;
    for (unsigned x = 0; x < 20; x++) {
        unsigned id = 320 + x;
        *REG_VRAMADDR = id * 64;
        *REG_VRAMRW = 0x9141;
        *REG_VRAMRW = 251 << 8;
        *REG_VRAMRW = 0x9142;
        *REG_VRAMRW = 251 << 8;
        *REG_VRAMADDR = ADDR_SCB2 + id;
        *REG_VRAMRW = 0xfff;
        *REG_VRAMADDR = ADDR_SCB3 + id;
        *REG_VRAMRW = (496u << 7) | 2;
        *REG_VRAMADDR = ADDR_SCB4 + id;
        *REG_VRAMRW = x << 11;
    }
}
void hud(unsigned tick, unsigned state) {
    // Spread the copy across fields. The CPS text is 48 columns wide.
    *REG_VRAMMOD = 32;
    unsigned mask = 0;
    unsigned y0 = 2 + 2 * (tick % 14);
    for (unsigned y = y0; y < y0 + 2; y++) {
        *REG_VRAMADDR = ADDR_FIXMAP + y;
        for (unsigned x = 0; x < 40; x++) {
            unsigned col = x + 12;
            if ((state == 6 || state == 14) && y >= 3 && y < 10) {
                col = x + (x < 18 ? 9 : x < 22 ? 12 : 13);
                if (y < 5) {
                    col = x + (x < 20 ? 9 : 15);
                    // Fit the 21-column life bars including their end caps.
                    if (y == 4 && (x == 19 || (x == 39 && (*(volatile uint8_t *)0x10807f & 2))))
                        col++;
                    if (x >= 32 && !(*(volatile uint8_t *)0x10807f & 2) &&
                        *(uint16_t *)(0x10dc00 + (47 * 32 + y) * 4) == 0x4420)
                        col++;
                }
            }
            const uint16_t *src = (const uint16_t *)(0x10dc00 + (col * 32 + y) * 4);
            unsigned pal = src[1] & 31;
            unsigned tile = src[0] & 0xfff;
            if ((src[0] & 0xf000) != 0x4000 || tile == 0x5ea ||
                ((state == 6 || state == 14) && y < 10 && (src[1] & 0x180) == 0))
                tile = 0x420;
            if (tile != 0x420) mask |= 1u << pal;
            *REG_VRAMRW = (slots[pal] << 12) | tile;
        }
    }
    *REG_VRAMMOD = 1;
    for (unsigned i = 0; mask; i++, mask >>= 1) {
        if (!(mask & 1)) continue;
        const uint16_t *src = (const uint16_t *)(0x107400 + i * 32);
        volatile uint16_t *dst = MMAP_PALBANK1 + slots[i] * 16 + 1;
        for (unsigned j = 0; j < 15; j++) dst[j] = src[j] & 4095;
    }
}
