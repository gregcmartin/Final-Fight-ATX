#ifndef SIXTH_AE_H
#define SIXTH_AE_H
#include <stddef.h>
#include <stdint.h>

/* Retain the relevant offsets inside the supplied AE records. A5 references
   three adjacent actor records instead of the widely separated CPS-1 slots. */
typedef struct {
    uint8_t active, reserved1, state, reserved[3];
    uint16_t x, x_fraction, y, y_fraction, origin, origin_fraction;
    uint8_t kind, number, character;
    uint8_t spare[0x82 - 0x15];
    uint8_t input, previous, reserved2[0x91 - 0x84];
    uint8_t role, tail[0xc0 - 0x92];
} AeSlot;
typedef struct {
    uint8_t spare[0xbe];
    uint8_t level, sublevel;
    AeSlot player[3];
    uint16_t low, high;
} AePlayers;
typedef struct {
    uint8_t reserved[6];
    uint16_t x;
    uint8_t spare[24];
    uint8_t state;
    uint8_t pad[5];
    int16_t delta;
    uint16_t unused, limit, minimum;
} AeCamera;
_Static_assert(offsetof(AePlayers, low) == 0x300 && offsetof(AePlayers, high) == 0x302,
               "A5 scratch");
_Static_assert(offsetof(AePlayers, level) == 0xbe && offsetof(AePlayers, player) == 0xc0,
               "A5 scene");
_Static_assert(offsetof(AeSlot, state) == 2 && offsetof(AeSlot, x) == 6 && sizeof(AeSlot) == 0xc0,
               "A3 position");
_Static_assert(offsetof(AeSlot, input) == 0x82 && offsetof(AeSlot, previous) == 0x83,
               "input history");
_Static_assert(offsetof(AeSlot, number) == 0x13 && offsetof(AeSlot, role) == 0x91 &&
                   offsetof(AeSlot, y) == 10 && offsetof(AeSlot, origin) == 14,
               "A6 actor");
_Static_assert(offsetof(AeCamera, x) == 6 && offsetof(AeCamera, state) == 0x20 &&
                   offsetof(AeCamera, delta) == 0x26 && offsetof(AeCamera, limit) == 0x2a &&
                   offsetof(AeCamera, minimum) == 0x2c,
               "A6 scroll");

void ae_scroll(AePlayers *, AeCamera *);
void ae_scroll_both(AePlayers *, AeCamera *);
void ae_intro_1(AePlayers *, AeSlot *);
void ae_intro_2(AePlayers *, AeSlot *);
void ae_intro_3(AePlayers *, AeSlot *);
void ae_middle(AePlayers *, AeSlot *);
void ae_outro(AePlayers *, AeSlot *);
unsigned ae_player_count(unsigned mask);
unsigned ae_bonus_winners(const uint32_t scores[3]);
/* Like the original, targeting reuses the camera's two scratch words. */
int16_t ae_target(AePlayers *, const AeSlot *enemy);
void ae_color_inc(uint8_t *variant);
void ae_color_dec(uint8_t *variant);

/* Stage hooks accept caller-owned AE positions. Entry applies the original
   signed offsets once, so it must be called only at a stage transition. */
int ae_enter(AePlayers *, unsigned level, unsigned sub, unsigned preferred);
void ae_transition(AePlayers *, int leaving);
void ae_controls(AeSlot *, uint8_t neo_pressed);
enum { AE_COLOR_BASE = 160, AE_VARIANTS = 7 };
void ae_load_palettes(void);
int ae_palette(unsigned character, unsigned variant);
unsigned ae_verify(void);
#endif
