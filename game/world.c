#include <ngdevkit/neogeo.h>
#include "route.h"
#include "objects.h"
#include <stdint.h>
#define B(a) (*(volatile uint8_t *)(0x100000u + (a)))
#define W(a) (*(volatile uint16_t *)(0x100000u + (a)))
volatile uint16_t running, ticks;
static const uint8_t dirs[16] = {0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15};
static uint8_t pad(unsigned buttons) { return ~(dirs[buttons & 15] | (buttons & 0x70)); }
static void poll(void) {
    unsigned start = ~*REG_STATUS_B;
    B(0x1c00) = pad(~*REG_P2CNT);
    B(0x1c01) = pad(~*REG_P1CNT);
    B(0x1c18) = ~(((start & 1) << 4) | ((start & 4) << 3) | ((~*REG_STATUS_A) & 3));
    B(0x1c1a) = 255;
    B(0x1c1c) = 0xf4;
    B(0x1c1e) = 0x9f;
}

extern unsigned transfer_objects(const void *end, unsigned count);
extern const uint16_t color_lut[];
static uint16_t previous, page;
static void sprites(void) {
    unsigned next = W(0x809e);
    unsigned base = next == 0x9040 ? 0x2800 : 0x2000;
    unsigned left = W(base == 0x2800 ? 0x809a : 0x8094);
    if (left > 256) left = 256;
    unsigned used = 256 - left;
    if (page == next && previous == used) return;
    page = next;
    unsigned mask = transfer_objects((void *)(0x100000 + base + used * 8), used);
    if (used < previous) {
        *REG_VRAMADDR = ADDR_SCB3 + 38 + used;
        for (unsigned i = used; i < previous; i++) *REG_VRAMRW = 0;
    }
    previous = used;
    for (unsigned i = 0; mask > 0; mask >>= 1, ++i)
        if (mask & 1) {
            uint16_t *src = (uint16_t *)(0x10d800 + i * 32);
            volatile uint16_t *dst = MMAP_PALBANK1 + (182 + i) * 16 + 1;
            for (unsigned j = 0; j < 15; j++) {
                unsigned pen = src[j] & 4095;
                dst[j] = color_lut[pen];
            }
        }
}
int menu(unsigned, unsigned);
void hud(unsigned, unsigned);
// World loads min/max X and Y at 6262c. Read the same immutable table
// before temporary encounter gates or scrolling effects modify the RAM copy.
uint16_t street_x;
static unsigned street_camera(void) {
    static uint16_t last, arena;
    unsigned stage = W(0x80be), level = stage >> 8, sub = stage & 255;
    unsigned state = W(0x8000);
    if (!state || (state == 2 && level >= 8)) return arena = 0;
    if (state != 6 && state != 14) return street_x;
    if (level >= 8) return street_x;
    if (stage != last) {
        last = stage;
        arena = 0;
    }
    const uint16_t *bounds = (const uint16_t *)0x6278e;
    const uint16_t *scene = bounds + bounds[level] / 2 + sub * 4;
    unsigned pos = W(0x8412), min = scene[0], max = scene[1];
    if (min == max && scene[3] > scene[2]) {
        pos = W(0x8416);
        min = scene[2];
        max = scene[3];
    } else if (min == max && level < 6) {
        // Stationary fight in the ring. Pan over the adjacent storefronts.
        if (arena < 3072) arena++;
        pos = arena;
        min = 0;
        max = 3072;
    }
    int camera = sixth_camera(level, sub, pos > min ? pos - min : 0, max - min);
    return camera < 0 ? street_x : (unsigned)camera;
}
void bonus_car(int);
void score_backdrop(int);
void render_world(void) {
    poll();
    ticks++;
    unsigned camera = street_camera();
    street_x = camera;
    sixth_draw(camera);
    sixth_signals(camera, ticks);
    unsigned state = W(0x8000);
    int score = state >= 4 && (B(0x80be) < 8 || B(0xd3a8));
    score_backdrop(score);
    bonus_car(W(0x80be) == 0x600 && W(0x8000) == 14);
    if (!menu(W(0x8000), ticks)) {
        sprites();
        hud(ticks, score ? 6 : state);
    }
}
extern void start_world(void) __attribute__((noreturn));
int main(void) {
    *REG_PALBANK0 = 0;
    *REG_CRTFIX = 0;
    *REG_NOSHADOW = 0;
    *REG_LSPCMODE = 0x0800;
    *REG_VRAMMOD = 1;
    *REG_VRAMADDR = ADDR_FIXMAP;
    for (unsigned i = 0; i < 40 * 32; i++) *REG_VRAMRW = 0x420;
    *REG_VRAMADDR = ADDR_SCB3;
    for (unsigned i = 0; i < 381; i++) *REG_VRAMRW = 0;
    *REG_VRAMADDR = ADDR_SCB2 + 38;
    for (unsigned i = 0; i < 256; i++) *REG_VRAMRW = 0xfff;
    for (unsigned i = 0; i < 0x1800; i += 2) W(i) = 0;
    for (unsigned i = 0x1c00; i < 0xe000; i += 2) W(i) = 0;
    sixth_init();
    sixth_objects_init();
    poll();
    running = 1;
    start_world();
}

// The original IRQ sends a word to the sound latch and then idles at $ff.
// Keep music on channel 6 and let the source game trigger each effect.
extern const uint16_t durations[128];
void sound_sync(void) {
    static uint16_t left, track;
    unsigned cmd = W(0x1d80);
    if (ticks < 10) return;
    if (left) left--;
    if (cmd <= 0x64 || cmd == 0xf0) {
        W(0x1d80) = 255;
        if (cmd == 0xf0)
            track = left = 0;
        else if (durations[cmd]) {
            track = cmd;
            left = durations[cmd];
        }
    } else if (track && !left) {
        cmd = track;
        left = durations[cmd];
    } else
        return;
    *(volatile uint8_t *)0x320000 = cmd == 0xf0 ? cmd : cmd + 32;
}
