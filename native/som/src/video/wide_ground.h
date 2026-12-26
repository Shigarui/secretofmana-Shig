/*
 * wide_ground.h: the ground of the flight in a view larger than the original's. The original's is a square of 1024 dots of the world that comes
 * round, and what lies more than 512 from its middle is shown as land from the other side. A larger view sees that far, so it gets a square
 * of 2048 dots, made here for each picture from the world itself. It is no part of the game's state.
 */
#ifndef SOM_WIDE_GROUND_H
#define SOM_WIDE_GROUND_H

#include "nshvc/nshvc.h"
#include "system/types.h"

enum { NARROW_GROUND = 1024, WIDE_GROUND = 2048 };      /* dots across */

void wide_ground_open(void);            /* once, at the start */

/* From the game's draw: puts the larger square round a place in the world in the place of the original's. */
void wide_ground_lay(nshvc_mode7 *ground, int world_x, int world_y);

/* How far down a scroll of the original's square lies in the larger one. */
static inline int wide_ground_down(int world_y) { return world_y % WIDE_GROUND / NARROW_GROUND * NARROW_GROUND; }

#endif
