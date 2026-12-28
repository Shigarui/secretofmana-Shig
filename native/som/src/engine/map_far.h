/* map_far.h: far pictures on the second layer, skies with clouds and a moon or the insides of the fortress, beside what the original drew of
   them. For map_rooms.c and map_view.c. */
#ifndef SOM_ENGINE_MAP_FAR_H
#define SOM_ENGINE_MAP_FAR_H

#include "engine/map_rooms.h"

/* The map is the night over the land in the prologue, which is nothing but such a picture. */
bool MapFarIsNight(void);

/* The field that stands at a place of the second layer; false where that needs no help. The original's screen begins at screen_row. */
bool MapFarField(int column, int row, int screen_row, MapField *shown);

/* More mountains than the seven fields of them that some of these skies have, for a wider view: what is shown where the second layer has a tile
   of this number; NULL where that stays as it is. Their tiles are drawn when they are first asked for. */
const TilePicture *MapFarMountain(int number, int column);
void MapFarTilesLoaded(void);           /* a map's tiles have been loaded anew */

/* Where the second layer stands, in dots: called for every picture, so that the mountains go on when the heroes walk round the map. */
void MapFarFollow(int scroll_x);
void MapFarForget(void);                /* another map is entered */

#endif
