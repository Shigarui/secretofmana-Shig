/*
 * map_far.c: far pictures in a view larger than the original's. Behind some maps hangs one with a few single things in it, clouds, a moon, a
 * river, the pillars of the fortress, and the original lets it come round after 14 to 36 fields; its screen is 16 across, and what comes again is
 * behind a building or past the edge. A larger view would show the same clouds twice or three times, and as many moons. Here the original's own
 * fields are set anew, so that nothing comes again within a view. Mountains come again every 7 fields on the original's screen too.
 */
#include "engine/map_far.h"

#include "system/state.h"

enum { NIGHT_MAP = 179 };

static int round_in(int at, int size) { return (at % size + size) % size; }

/* Some fields of a row that belong together, and where they are set. The rows count from the first with clouds. */
typedef struct { s8 at_column, at_row, column, row, width; } SkyPiece;

/* What stands at a place of a sky; false where it is empty. */
static bool find_piece(const SkyPiece pieces[], int count, int column, int row, MapField *shown)
{
    for (const SkyPiece *piece = pieces; piece < pieces + count; piece++) {
        int across = column - piece->at_column;

        if (row != piece->at_row || across < 0 || across >= piece->width)
            continue;
        *shown = (MapField){ (u8)(piece->column + across), (u8)piece->row };
        return true;
    }
    return false;
}

/* ---- the day ---- */

/* The sky over the Mana Palace's land, on a map and on its copy for the ending. */
typedef struct { u8 map, sky, mountains, land; } DaySky;    /* the rows on which each begins */

static const DaySky day_skies[] = { { 64, 24, 32, 36 }, { 150, 20, 28, 32 } };

enum { DAY_ROWS = 8, DAY_FROM = -14, DAY_ACROSS = 56 };     /* more than the widest view and the way that the layer goes */

#define SHORT_CLOUD 0, 1, 5
#define LONG_CLOUD 2, 5, 7
#define DAY_STAR 4, 0, 1

static const SkyPiece day_pieces[] = {
    { -13, 3, SHORT_CLOUD }, { -9, 1, LONG_CLOUD }, { -5, 4, SHORT_CLOUD }, { -9, 6, SHORT_CLOUD },
    { -12, 6, DAY_STAR }, { -11, 0, DAY_STAR }, { -1, 1, DAY_STAR },
    /* from here on as the original has them */
    { 0, 1, SHORT_CLOUD }, { 7, 2, SHORT_CLOUD }, { 2, 5, LONG_CLOUD }, { 9, 6, SHORT_CLOUD },
    { 4, 0, DAY_STAR }, { 1, 4, DAY_STAR }, { 10, 4, DAY_STAR },
    /* and from here on not */
    { 15, 1, LONG_CLOUD }, { 17, 4, SHORT_CLOUD }, { 24, 2, SHORT_CLOUD }, { 21, 6, SHORT_CLOUD },
    { 27, 4, 13, 4, 1 }, { 27, 5, 13, 5, 1 },               /* the moon */
    { 23, 0, DAY_STAR }, { 24, 4, DAY_STAR },
    { 31, 3, SHORT_CLOUD }, { 29, 6, LONG_CLOUD }, { 36, 1, SHORT_CLOUD }, { 37, 5, SHORT_CLOUD },
    { 33, 1, DAY_STAR }, { 40, 3, DAY_STAR },
};

static bool day_at(const DaySky *day, int column, int row, int screen_row, MapField *shown)
{
    enum { EMPTY_COLUMN = 12, NO_RIVER = 14, LAND_REPEAT = 14 };

    bool below = row < screen_row - g.layer_2_tiles_y / 2;

    if (below)                          /* the last row: there is more land, where the original has the sky again */
        row = g.layer_2_tiles_y - LAND_REPEAT + row % LAND_REPEAT;
    if (row < day->sky)
        return false;
    if (row < day->mountains) {
        if (find_piece(day_pieces, COUNT(day_pieces), round_in(column - DAY_FROM, DAY_ACROSS) + DAY_FROM, row - day->sky, shown))
            shown->row += day->sky;
        else
            *shown = (MapField){ EMPTY_COLUMN, day->sky };
        return true;
    }
    if (row < day->land || (!below && column >= 0 && column < g.layer_2_tiles_x))
        return false;
    *shown = (MapField){ (u8)(NO_RIVER + round_in(column, LAND_REPEAT)), (u8)row };
    return true;
}

/* ---- the night ---- */

/* The night over the land, in the prologue. It is a picture of 21 by 27 fields in the corner of a large empty map, and a larger view sees past
   its edges. */
enum { ACROSS_ALL = 21 };
enum { CLOUDS = 21, MOUNTAINS = 24, FOOT = 27, GRASS = 28, BELOW = 48, SKY_AGAIN = 90 };  /* the rows on which each begins */

static const SkyPiece night_pieces[] = {
    { -10, 0, 11, 2, 8 },
    { -13, 1, 0, 1, 3 }, { -8, 1, 14, 0, 7 },
    { -12, 2, 8, 1, 7 }, { -4, 2, 10, 0, 3 },
    { 23, 0, 8, 1, 7 }, { 31, 0, 1, 0, 4 },
    { 21, 1, 14, 0, 7 }, { 30, 1, 0, 1, 3 },
    { 20, 2, 0, 1, 3 }, { 25, 2, 6, 0, 7 }, { 33, 2, 8, 2, 3 },
};

static MapField clouds_at(int column, int row)
{
    enum { TORN = 5 };                  /* the first bit of a cloud that has no more to it */
    static const MapField empty = { 0, CLOUDS };
    MapField shown;

    if (find_piece(night_pieces, COUNT(night_pieces), column, row - CLOUDS, &shown))
        return (MapField){ shown.column, (u8)(shown.row + CLOUDS) };
    if (column < 0 || column >= ACROSS_ALL || (row == CLOUDS && column == TORN))
        return empty;
    return (MapField){ (u8)column, (u8)row };
}

/* The right one of the rivers leaves the picture below. It goes on as the left one does farther up. */
static MapField land_at(int column, int row)
{
    enum { RIVER = 14, RIVER_WIDTH = 6, ROWS_UP = 13, RIVER_ENDS = BELOW + 10, LAST_BEND_ROW = 43 };
    static const MapField grass = { 0, GRASS }, bend = { 14, 42 };

    if (row == LAST_BEND_ROW && column == ACROSS_ALL)
        return bend;
    if (row >= BELOW && row < RIVER_ENDS && column >= RIVER && column < RIVER + RIVER_WIDTH)
        return (MapField){ (u8)(column - RIVER), (u8)(row - ROWS_UP) };
    return grass;
}

static void night_at(int column, int row, MapField *shown)
{
    enum { MOUNTAINS_REPEAT = 7, FOOT_PAIR = 18 };
    int width = g.layer_1_tiles_x, height = g.layer_1_tiles_y;

    column = round_in(column, width);
    row = round_in(row, height);
    *shown = (MapField){ (u8)column, (u8)row };
    if (row < CLOUDS || row >= SKY_AGAIN)
        return;
    if (column >= width / 2)
        column -= width;                /* left of the picture */
    if (row < MOUNTAINS)
        *shown = clouds_at(column, row);
    else if (column >= 0 && column < ACROSS_ALL && row < BELOW)
        return;
    else if (row < FOOT)
        *shown = (MapField){ (u8)round_in(column, MOUNTAINS_REPEAT), (u8)row };
    else if (row < GRASS)
        *shown = (MapField){ (u8)(FOOT_PAIR + (column & 1)), (u8)row };
    else
        *shown = land_at(column, row);
}

/* ---- the fortress ---- */

/* The heart of the Mana Fortress, in the prologue, in the game and in the ending. Behind it are four pillars with single machines round them, 36
   fields across. Past them hang more machines: the columns without pillars, in another order. */
enum { FORTRESS_PROLOGUE = 177, FORTRESS_ENDING = 237, FORTRESS = 251 };

static bool machines_at(int column, int row, MapField *shown)
{
    enum { MACHINES_ACROSS = 36 };
    static const u8 past_right[] = { 28, 3, 10, 26, 1, 31, 8, 5, 33, 2, 27, 9, 0, 32, 11, 6 };
    static const u8 past_left[] = { 29, 2, 9, 27, 5, 32, 0, 10, 30, 3, 26, 8, 1, 33, 4, 28 };

    if (column >= 0 && column < MACHINES_ACROSS)
        return false;
    if (column >= 0)
        column = past_right[(column - MACHINES_ACROSS) % COUNT(past_right)];
    else
        column = past_left[(-1 - column) % COUNT(past_left)];
    *shown = (MapField){ (u8)column, (u8)row };
    return true;
}

/* ---- */

bool MapFarIsNight(void) { return g.map_number == NIGHT_MAP; }

bool MapFarField(int column, int row, int screen_column, int screen_row, MapField *shown)
{
    enum { SCREEN_MIDDLE = 8 };

    if (screen_column + SCREEN_MIDDLE >= g.layer_2_tiles_x)
        column -= g.layer_2_tiles_x;    /* the screen begins before the picture's first column */
    if (MapFarIsNight()) {
        night_at(column, row, shown);
        return true;
    }
    if (g.map_number == FORTRESS_PROLOGUE || g.map_number == FORTRESS_ENDING || g.map_number == FORTRESS)
        return machines_at(column, row, shown);
    for (int i = 0; i < COUNT(day_skies); i++) {
        if (day_skies[i].map == g.map_number)
            return day_at(&day_skies[i], column, row, screen_row, shown);
    }
    return false;
}
