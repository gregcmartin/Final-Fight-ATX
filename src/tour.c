/* Standalone scenery viewer. The camera driver is separate from the renderer. */
#include <ngdevkit/neogeo.h>
#include <ngdevkit/ng-video.h>
#include "route.h"
#include "objects.h"
#include "ae.h"

volatile uint16_t tour_x, tour_ready, tour_tick, tour_stage, tour_input[3], tour_ae;
static AePlayers slots;
static void present(SixthScene scene) {
    // Publish the requested frame and finish VRAM work before running AE
    // scene hooks. The latter need no video access and can run in active scan.
    int world = sixth_camera(scene.level, scene.sublevel, scene.distance, scene.travel);
    if (world < 0) return;
    tour_stage = (scene.level << 8) | scene.sublevel;
    tour_x = world;
    unsigned tick = tour_tick++;
    sixth_draw(world);
    sixth_signals(world, tick);
#ifdef SIXTH_AE
    if (slots.level != scene.level || slots.sublevel != scene.sublevel) {
        if (slots.level != 255) ae_transition(&slots, 1);
        for (unsigned i = 0; i < 3; i++) {
            slots.player[i].x = 0;
            slots.player[i].y = 0;
        }
        ae_enter(&slots, scene.level, scene.sublevel, 0);
    }
#endif
}

#ifdef SIXTH_AE
/* Exercise the supplied 68K code on the cartridge, including the third slot.
   The tour itself presents no substitute actors or combat. */
volatile uint16_t tour_checks;
static void camera_test(void) {
    AePlayers slots = {0};
    AeCamera cam = {0};
    cam.limit = 1000;
    slots.player[0].active = 1;
    slots.player[0].x = 208;
    ae_scroll(&slots, &cam);
    if (!cam.x && slots.high == 208) tour_checks |= 1;
    slots.player[1].active = 1;
    slots.player[1].x = 260;
    slots.player[2].active = 1;
    slots.player[2].x = 63;
    ae_scroll(&slots, &cam);
    if (!cam.x && slots.low == 63 && slots.high == 260) tour_checks |= 2;
    slots.player[2].x = 66;
    ae_scroll(&slots, &cam);
    if (cam.x == 2 && cam.delta == 2) tour_checks |= 4;
    slots.player[2].active = 0;
    ae_scroll(&slots, &cam);
    if (cam.x == 6 && cam.delta == 4) tour_checks |= 8;
    cam.limit = 7;
    ae_scroll(&slots, &cam);
    if (cam.x == 7 && cam.delta == 1 && cam.state == 4) tour_checks |= 16;
}

#endif

int main(void) {
    *REG_PALBANK0 = 0;
    *REG_CRTFIX = 0;
    *REG_NOSHADOW = 0;
    *REG_LSPCMODE = 0x0800;
    MMAP_PALBANK1[4095] = 0;
    *REG_VRAMMOD = 1;
    *REG_VRAMADDR = ADDR_FIXMAP;
    for (unsigned i = 0; i < 40 * 32; i++) *REG_VRAMRW = 0;
    *REG_VRAMADDR = ADDR_SCB3;
    for (unsigned i = 0; i < 381; i++) *REG_VRAMRW = 0;
#ifdef SIXTH_AE
    camera_test();
    tour_ae = ae_verify();
    slots.level = 255;
    slots.player[0].active = 1;
    ae_load_palettes();
    AeCamera cam = {0};
    cam.limit = SIXTH_END;
#endif
    sixth_init();
    sixth_objects_init();
    int x = sixth_camera(0, 0, 0, 1);
    unsigned last = 0, autoplay = 0;
    while (1) {
        ng_wait_vblank();
        unsigned button = (uint8_t)~*REG_P1CNT;
        ae_controls(&slots.player[0], button);
        ae_controls(&slots.player[1], (uint8_t)~*REG_P2CNT);
        for (unsigned i = 0; i < 2; i++)
            tour_input[i] = (slots.player[i].previous << 8) | slots.player[i].input;
        unsigned press = button & ~last;
        last = button;
        if (button & (CNT_UP | CNT_DOWN)) {
            // Inspect a fixed bonus view without losing the current tour spot.
            present((SixthScene){(button & CNT_UP) ? 6 : 7, 0, 0, 0});
            tour_ready = 0x6a54;
            continue;
        }
        if (press & CNT_A) autoplay = !autoplay;
        if (button & (CNT_LEFT | CNT_RIGHT) || press & (CNT_C | CNT_D)) autoplay = 0;
        int step = (button & CNT_B) ? 4 : 1;
#ifdef SIXTH_AE
        if ((button & CNT_RIGHT) || autoplay) {
            // Simulate only the leading X input of the AE camera in tour mode.
            cam.x = x;
            slots.player[0].x = x + 0xd0 + step;
            ae_scroll(&slots, &cam);
            x = cam.x;
        } else if (button & CNT_LEFT) {
            cam.x = x;
            slots.player[0].x = x + 0xb0 - step;
            ae_scroll_both(&slots, &cam);
            x = cam.x;
        }
#else
        if ((button & CNT_RIGHT) || autoplay)
            x += step;
        else if (button & CNT_LEFT)
            x -= step;
#endif
        if (press & CNT_C) x = (x / SIXTH_BLOCK + 1) * SIXTH_BLOCK;
        if (press & CNT_D) x = 0;
        if (x < 0) x = 0;
        if (x >= SIXTH_END) {
            x = SIXTH_END;
            autoplay = 0;
        }
        present(sixth_scene(x));
        tour_ready = 0x6a54;
    }
}
