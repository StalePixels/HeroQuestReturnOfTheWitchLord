/* Page view: what its files share. */
#ifndef VIEW_H
#define VIEW_H

#include "game.h"

#define SOURCE SP_PTR(0xE000)   /* MMU7: pictures */
#define TARGET SP_PTR(DATA_AT)  /* MMU3: Layer 2 */
#define SKIP 0xE3               /* transparent */

extern uint8_t hidden;            /* the first page of the hidden buffer */
void picture(uint8_t n, int16_t x, int16_t y);
void floor_tile(uint8_t n, int16_t x, int16_t y);
void copy_screen(uint8_t n);
void fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);
void backdrop(void);
void flip(void);

/* ---- sprites */
#define THINGS 18
typedef struct {
    uint8_t picture;            /* 0xFF: none */
    int16_t x, y;               /* its top left on Layer 2 */
    uint8_t order;              /* the higher, the nearer */
    uint8_t first, columns, rows;       /* its patterns */
    uint8_t colours;            /* palette group */
} thing_t;
extern thing_t scene[THINGS];   /* 0 to 3 the heroes */
uint8_t sprite_picture(uint8_t n);
extern const uint8_t colours_of[16];
void things_none(void);
void things_ready(void);        /* makes the patterns of all of them */
void things_send(void);         /* patterns and attributes, to the hardware */
void thing_pattern(uint8_t n);
void attributes(void);
#endif
