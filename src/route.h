#ifndef SIXTH_ROUTE_H
#define SIXTH_ROUTE_H
#include <stdint.h>

enum {
    SIXTH_BLOCKS = 16,
    SIXTH_BLOCK = 768,
    SIXTH_WIDTH = SIXTH_BLOCKS * SIXTH_BLOCK,
    SIXTH_VIEW = 320,
    SIXTH_END = SIXTH_WIDTH - SIXTH_VIEW,
    SIXTH_ROWS = 14,
    SIXTH_FIRST_PAL = 16,
    SIXTH_PALETTES = 144
};

/* The level and sublevel bytes are the AE values at FF80BE and FF80BF.
   The caller supplies distance from the start and the full camera travel
   of this scene, independent of temporary enemy gates (FF8436). */
int sixth_camera(uint8_t level, uint8_t sublevel, uint16_t distance, uint16_t travel);
// Resolve an absolute tour position to an AE scene and local travel.
typedef struct {
    uint8_t level, sublevel;
    uint16_t distance, travel;
} SixthScene;
SixthScene sixth_scene(uint16_t camera);
void sixth_init(void);
void sixth_draw(uint16_t camera);
#endif
