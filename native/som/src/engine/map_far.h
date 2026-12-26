/* map_far.h: far pictures on the second layer, skies with clouds and a moon or the insides of the fortress, beside what the original drew of
   them. For map_rooms.c and map_view.c. */
#ifndef SOM_ENGINE_MAP_FAR_H
#define SOM_ENGINE_MAP_FAR_H

#include "engine/map_rooms.h"

/* The map is the night over the land in the prologue, which is nothing but such a picture. */
bool MapFarIsNight(void);

/* The field that stands at a place of the second layer; false where that needs no help. The original's screen begins at
   screen_column and screen_row. */
bool MapFarField(int column, int row, int screen_column, int screen_row, MapField *shown);

#endif
