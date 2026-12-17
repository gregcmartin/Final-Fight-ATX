#include <ngdevkit/neogeo.h>
#include <stdint.h>

extern const uint16_t menu_data[10][36 * 16 + 280];
static unsigned current;
static void text(unsigned x, unsigned y, const char *str) {
    *REG_VRAMMOD = 32;
    *REG_VRAMADDR = ADDR_FIXMAP + 32 * x + 2 + y;
    while (*str) *REG_VRAMRW = 0x400 + *str++;
    *REG_VRAMMOD = 1;
}
static void show(unsigned page) {
    // 300..319 sit above the CPS object list. A single palette set is resident.
    if (current == page) return;
    current = page;
    *REG_VRAMMOD = 1;
    *REG_VRAMADDR = ADDR_FIXMAP;
    for (int i = 0; i < 40 * 32; i++) *REG_VRAMRW = 0x420;
    if (!page) {
        *REG_VRAMADDR = ADDR_SCB3 + 300;
        for (int i = 0; i < 20; i++) *REG_VRAMRW = 0;
        return;
    }
    const uint16_t *data = menu_data[page - 1];
    for (int i = 0; i < 36 * 16; i++) MMAP_PALBANK1[214 * 16 + i] = *data++;
    uint16_t tile = 0x8000 + (page - 1) * 280;
    for (unsigned x = 0; x < 20; x++) {
        *REG_VRAMADDR = (300 + x) * 64;
        for (unsigned y = 0; y < 14; y++) {
            *REG_VRAMRW = tile++;
            *REG_VRAMRW = *data++;
        }
        *REG_VRAMADDR = ADDR_SCB2 + 300 + x;
        *REG_VRAMRW = 0xfff;
        *REG_VRAMADDR = ADDR_SCB4 + 300 + x;
        *REG_VRAMRW = x << 11;
        *REG_VRAMADDR = ADDR_SCB3 + 300 + x;
        *REG_VRAMRW = (496u << 7) | 14;
    }
    for (int i = 1; i < 16; i++) MMAP_PALBANK1[i] = 0xfff;
}
#define BYTE(x) (*(volatile uint8_t *)(0x100000 + (x)))
int menu(unsigned state, unsigned tick) {
    if (state == 2 && BYTE(0x80be) >= 8) {
        static const uint8_t choices[3][3] = {{2, 5, 6}, {7, 3, 8}, {9, 10, 4}};
        unsigned a = (BYTE(0x1525) >> 1) % 3, b = (BYTE(0x152d) >> 1) % 3;
        show((BYTE(0x807f) & 2) ? choices[a][b] : a + 2);
        return 1;
    }
    if (state == 0) {
        show(1);
        unsigned credits = BYTE(0x804d);
        char count[3] = {'0' + (credits >> 4) % 10, '0' + (credits & 15) % 10, 0};
        text(10, 23, "AUSTIN  SIXTH STREET");
        text(2, 25, credits ? "PUSH START " : "INSERT COIN");
        text(29, 25, "CREDIT ");
        text(36, 25, count);
        (void)tick;
        return 1;
    }
    show(0);
    return 0;
}
