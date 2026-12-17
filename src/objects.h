#ifndef SIXTH_OBJECTS_H
#define SIXTH_OBJECTS_H
#include <stdint.h>
#include "route.h"

/* Reserve the last 16 tiles in C ROM for transparent street furniture.
   Keep coordinates shared between the atlas compiler and the 68000. */
enum {
    SIGNAL_TILE = 0x3ff0,
    WALK_TILE = SIGNAL_TILE + 3,
    STOP_TILE,
    DIGIT_TILE,
    SIGNAL_PALETTE = 181,
    SIGNAL_SPRITE = SIXTH_VIEW / 16 + 2,
    WALK_SPRITE
};
static inline int sixth_signal_x(unsigned block) { return block & 1 ? 19 : 76; }
static inline int sixth_pole_x(unsigned block) { return block & 1 ? 86 : 9; }

void sixth_objects_init(void);
void sixth_signals(uint16_t camera, uint16_t tick);
#endif
