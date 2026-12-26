/* map_mends.h: places of some maps, on them and past their edges, that a larger view shows otherwise than they were found. For map_rooms.c. */
#ifndef SOM_ENGINE_MAP_MENDS_H
#define SOM_ENGINE_MAP_MENDS_H

#include "system/state.h"

/* Which places of the stretch are mended, and of which layers. */
typedef enum MendWhat {
    MEND_ALL,
    MEND_ALIKE,                 /* those alone that show one of the fields it is mended with: what is drawn wrongly spaced gets its order back */
    MEND_FIRST_LAYER,
    MEND_SECOND_LAYER
} MendWhat;

/* A stretch of fields is shown as a block of others that comes again and again. Block and stretch keep step: where the block lies itself, it
   shows what is there. All are counted from the map's first field, and may lie as far beyond it as is looked at (map_beyond.h). */
typedef struct MapMend {
    u16 map;
    MendWhat what;
    s16 left, top, across, down;        /* the stretch */
    s16 column, row;                    /* the block's first field */
    u8 columns, rows;                   /* its size; 0 for a stretch whose fields each come from the same column, or row */
} MapMend;

/* The mends of a map in their order, which counts: a later one can take what an earlier one made. */
const MapMend *MapMendsOf(int map_number, int *count);

#endif
