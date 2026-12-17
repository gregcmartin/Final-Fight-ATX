#include "route.h"

static const uint8_t first[] = {0, 3, 7, 10, 12, 13, 16};

SixthScene sixth_scene(uint16_t camera) {
    if (camera > SIXTH_END) camera = SIXTH_END;
    unsigned block = camera / SIXTH_BLOCK;
    unsigned level = 0;
    while (first[level + 1] <= block) level++;
    return (SixthScene){level, block - first[level], camera - block * SIXTH_BLOCK,
                        block + 1 == SIXTH_BLOCKS ? SIXTH_BLOCK - SIXTH_VIEW : SIXTH_BLOCK};
}

/* Slot order follows tbl_introdemo_playxy in ffight_ae_introdemos_hijacks.asm.
   Read-only projection: no writes to actors, scroll state or level scripts. */
int sixth_camera(uint8_t level, uint8_t sublevel, uint16_t distance, uint16_t travel) {
    if (level >= 6) {
        if (sublevel || level > 7) return -1;
        return (level == 6 ? 7 : 12) * SIXTH_BLOCK - SIXTH_VIEW;
    }
    unsigned block = first[level] + sublevel;
    if (block >= first[level + 1]) return -1;
    unsigned start = block * SIXTH_BLOCK;
    unsigned span = block + 1 == SIXTH_BLOCKS ? SIXTH_BLOCK - SIXTH_VIEW : SIXTH_BLOCK;
    if (!travel) return start + span / 2;
    if (distance >= travel) return start + span;
    if (travel == span) return start + distance;
    return start + (uint32_t)distance * span / travel;
}
