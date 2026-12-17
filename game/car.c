#include <ngdevkit/neogeo.h>
#include <stdint.h>

extern const uint16_t color_lut[];
#define B(a) (*(volatile uint8_t *)(0x100000u + (a)))
static const uint16_t *damage(const uint16_t *table, unsigned stage) {
    return table + table[stage <= 4 ? stage : 0] / 2;
}
// The destructible car was on scroll 3. Its original update tables provide
// the cracked glass, dented panels and wreck, selected by three hit counters.
void bonus_car(int visible) {
    static unsigned previous;
    if (!visible) {
        if (previous) {
            *REG_VRAMADDR = ADDR_SCB3 + 24;
            for (int i = 0; i < 14; i++) *REG_VRAMRW = 0;
            previous = 0;
        }
        return;
    }
    unsigned left = B(0x1300), right = B(0x1301), front = B(0x1302);
    if (B(0x1303)) left = right = front = 4;
    unsigned key = 1 + (left << 8) + (right << 4) + front;
    for (int pen = 0; pen < 15; pen++)
        MMAP_PALBANK1[250 * 16 + 1 + pen] = color_lut[((const uint16_t *)0x107c00)[pen] & 4095];
    if (key == previous) return;
    previous = key;
    const uint16_t *a = damage((const uint16_t *)0x1d828, left);
    const uint16_t *b = damage((const uint16_t *)0x1d850, right);
    const uint16_t *c = damage((const uint16_t *)0x1d878, front);
    const uint16_t tiles[7][3] = {{0x230, 0x234, 0},  {a[0], a[1], 0x239}, {a[2], c[0], c[1]},
                                  {b[0], c[2], c[3]}, {b[1], c[4], c[5]},  {b[2], c[6], c[7]},
                                  {0, c[8], c[9]}};
    for (unsigned x = 0; x < 14; x++) {
        unsigned id = 24 + x;
        *REG_VRAMADDR = id * 64;
        for (unsigned y = 0; y < 6; y++) {
            unsigned code = tiles[x / 2][y / 2];
            *REG_VRAMRW = code ? 0x9000 + 4 * (code - 0x230) + 2 * (y & 1) + (x & 1) : 0x9140;
            *REG_VRAMRW = 250 << 8;
        }
        unsigned l = ((x + 5) * 80 + 3) / 6, r = ((x + 6) * 80 + 3) / 6;
        *REG_VRAMADDR = ADDR_SCB2 + id;
        *REG_VRAMRW = ((r - l - 1) << 8) | 255;
        *REG_VRAMADDR = ADDR_SCB3 + id;
        *REG_VRAMRW = ((496 - 128) << 7) | 6;
        *REG_VRAMADDR = ADDR_SCB4 + id;
        *REG_VRAMRW = l << 7;
    }
}
