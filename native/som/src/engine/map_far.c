/*
 * map_far.c: far pictures in a view larger than the original's. Behind some maps hangs one with a few single things in it, clouds, a moon, a
 * river, the pillars of the fortress, and the original lets it come round after 14 to 36 fields; its screen is 16 across, and what comes again is
 * behind a building or past the edge. A larger view would show the same clouds twice or three times, and as many moons. Here the original's own
 * fields are set anew, so that nothing comes again within a view. The mountains come again every 7 fields, which its screen shows twice; for a
 * wider view more of them are drawn.
 */
#include "engine/map_far.h"

#include <string.h>

#include "engine/map_parts.h"
#include "system/state.h"
#include "video/video.h"

enum { NIGHT_MAP = 179, FIRE_MAP = 236 };   /* the land by night, and the same picture behind another map */

static int round_in(int at, int size) { return (at % size + size) % size; }

/* How often the layer has begun anew at its first column since the map was entered; -1 when the screen begins before that column. */
static KEEP int rounds;
static KEEP int stood_at;
static KEEP bool rounds_known;

void MapFarForget(void) { rounds_known = false; }

void MapFarFollow(int scroll_x)
{
    const int width = g.layer_2_tiles_x * FIELD_DOTS;

    if (!rounds_known || !MapRoomsLoopAcross())
        rounds = scroll_x + SCREEN_ACROSS / 2 >= width ? -1 : 0;
    else if (scroll_x - stood_at > width / 2)
        rounds--;
    else if (stood_at - scroll_x > width / 2)
        rounds++;
    stood_at = scroll_x;
    rounds_known = true;
}

/* The column counted on from where the map was entered. */
static int column_counted_on(int column) { return column + rounds * g.layer_2_tiles_x; }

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

/* The sky over the Mana Palace's land and before it, and on the copy for the ending. */
typedef struct { u8 map, sky, mountains, land; } DaySky;    /* the rows on which each begins */

static const DaySky day_skies[] = { { 62, 20, 28, 32 }, { 64, 24, 32, 36 }, { 150, 20, 28, 32 } };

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

/* The picture begins so many rows farther up than on the night's own map. */
static void night_at(int column, int row, int up, int width, int height, MapField *shown)
{
    enum { MOUNTAINS_REPEAT = 7, FOOT_PAIR = 18 };

    column = round_in(column, width);
    row = round_in(row, height);
    *shown = (MapField){ (u8)column, (u8)row };
    row += up;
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
    shown->row = (u8)(shown->row - up);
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

/* ---- the mountains ---- */

/*
 * Seven fields across and three down, whose lower half of the last row is the wood at the foot. Behind them five times as many are drawn from
 * their dots: pieces of them in another order, drawn out or pushed together, under a skyline of their own, and dissolved into each other where
 * they meet. The foot stays where it is. The tiles go where this map uses none.
 */
enum { TILE = 8, SAME_FIELDS = 7, NEW_FIELDS = 35, ALL_FIELDS = SAME_FIELDS + NEW_FIELDS, MOUNTAIN_ROWS = 3 };
enum { SAME_DOTS = SAME_FIELDS * FIELD_DOTS, NEW_DOTS = NEW_FIELDS * FIELD_DOTS, DOTS_DOWN = 5 * TILE };
enum { NEW_COLUMNS = NEW_FIELDS * 2, NEW_ROWS = DOTS_DOWN / TILE, NEW_TILES = NEW_COLUMNS * NEW_ROWS };
enum { NUMBERS_A_ROW = 16, FIRST_OF_RANGE = 2 };    /* the maps number their fields alike; the range begins with the third, the high cone */
enum { LOWEST = 13 };                       /* the line on which the sky ends at the latest */

static KEEP bool mountains_made;
static KEEP TilePicture new_mountains[MOUNTAIN_ROWS][NEW_FIELDS];

void MapFarTilesLoaded(void) { mountains_made = false; }

/* The maps that show them: the number of the first field, and the column where a range begins. */
typedef struct Range { u8 map, first, begins; } Range;

static const Range *range_here(void)
{
    static const Range ranges[] = { { 62, 16, 0 }, { 64, 16, 0 }, { 150, 16, 0 }, { NIGHT_MAP, 40, 0 }, { 180, 16, 2 }, { FIRE_MAP, 40, 0 } };

    for (const Range *range = ranges; range < ranges + COUNT(ranges); range++) {
        if (range->map == g.map_number)
            return range;
    }
    return NULL;
}

/* The mountains as they are: the numbers of their colours, and on which line each column's sky ends. */
typedef struct Mountains { u8 dots[DOTS_DOWN][SAME_DOTS], top[SAME_DOTS]; } Mountains;

static const TilePicture *same_mountain(int field, int row)
{
    return &MapLayerOf(SECOND_LAYER).pictures[range_here()->first + row * NUMBERS_A_ROW + (FIRST_OF_RANGE + field) % SAME_FIELDS];
}

static u16 word_of(const TilePicture *field, int quarter)
{
    return quarter == 0 ? field->upper_left : quarter == 1 ? field->upper_right : quarter == 2 ? field->lower_left : field->lower_right;
}

static void read_mountains(Mountains *m)
{
    enum { NUMBER = 0x03FF, PLANES = 4 };

    for (int y = 0; y < DOTS_DOWN; y++) {
        for (int x = 0; x < SAME_DOTS; x++) {
            int quarter = y / TILE % 2 * 2 + x / TILE % 2;
            const u8 *lines = MapTileDots(word_of(same_mountain(x / FIELD_DOTS, y / FIELD_DOTS), quarter) & NUMBER);

            m->dots[y][x] = 0;
            for (int plane = 0; plane < PLANES; plane++)
                m->dots[y][x] |= (u8)((lines[plane / 2 * TILE * 2 + y % TILE * 2 + plane % 2] >> (TILE - 1 - x % TILE) & 1) << plane);
        }
    }
    for (int x = 0; x < SAME_DOTS; x++) {
        m->top[x] = 0;                      /* the first column has sky nearly down to the lowest line */
        while (m->top[x] < LOWEST - 1 && m->dots[m->top[x]][x] == m->dots[m->top[x]][0])
            m->top[x]++;
    }
}

/* A part of the range: from which of its columns on, how many dots wide it becomes, and how many 16ths as wide as it is. */
typedef struct Part { u8 from, width, stretch; } Part;
static const Part mountain_parts[] = {
    { 96, 16, 16 },                         /* the end of the range before them */
    { 73, 79, 22 }, { 109, 80, 22 }, { 72, 71, 20 }, { 88, 92, 12 }, { 46, 65, 18 }, { 23, 69, 20 }, { 43, 46, 17 }, { 42, 58, 13 },
    { 0, 16, 16 }                           /* and the beginning of the one behind */
};

/* How high the skyline stands over the lowest line at evenly spaced places, in 16ths of what it is. */
static const u8 mountain_heights[] = { 16, 16, 10, 18, 26, 14, 8, 12, 22, 28, 16, 10, 14, 24, 18, 9, 15, 24, 28, 14, 16, 16 };

static int height_at(int x)
{
    int at = x * (COUNT(mountain_heights) - 1) * 256 / NEW_DOTS, part = at & 0xFF;

    return mountain_heights[at >> 8] * (256 - part) + mountain_heights[(at >> 8) + 1] * part;
}

/* A column of dots of the new ones. */
static void draw_column(const Mountains *m, int x, u8 dots[DOTS_DOWN])
{
    enum { MIX = 16 };                      /* dots over which one piece goes over into the next */
    int piece = 0, start = -mountain_parts[0].width, columns[2], part = 0;

    while (x - start >= mountain_parts[piece].width + (piece + 1 < COUNT(mountain_parts) ? -MIX / 2 : 0))
        start += mountain_parts[piece++].width;
    for (int i = 0; i < 2; i++) {           /* the piece before, which goes on a little, and the piece itself */
        const Part *p = &mountain_parts[piece - (i == 0 && piece > 0 ? 1 : 0)];
        int from = x - start + (i == 0 && piece > 0 ? p->width : 0);

        columns[i] = (p->from + (from * 16 + 64 * p->stretch) / p->stretch - 64 + SAME_DOTS) % SAME_DOTS;
    }
    part = x - start + MIX / 2;
    part = part > MIX ? MIX : part;

    int mixed = m->top[columns[0]] * (MIX - part) + m->top[columns[1]] * part;
    int top = LOWEST - ((LOWEST * MIX - mixed) * height_at(x) / (MIX * 16 * 256));
    top = top < 1 ? 1 : top;
    for (int y = 0; y < DOTS_DOWN; y++) {
        int from = columns[((x * 73 + y * 151 + x * y * 31) >> 2 & (MIX - 1)) < part];

        dots[y] = y < top ? m->dots[y < LOWEST - 1 ? y : LOWEST - 2][0]
                          : m->dots[m->top[from] + (y - top) * (DOTS_DOWN - m->top[from]) / (DOTS_DOWN - top)][from];
    }
}

/* The numbers that no field of this map shows and no moving tile has, in order; false if there are too few. */
static bool find_unused(u16 numbers[NEW_TILES])
{
    enum { TURNING_FIRST = 864, NUMBER = 0x03FF, QUARTERS = 4 };    /* from the first on they change by themselves */
    bool used[NUMBER + 1] = { false };
    int count = 0;

    for (int layer = 0; layer < LAYERS; layer++) {
        for (int i = 0; i < MAP_TILES * QUARTERS; i++)
            used[word_of(&MapLayerOf(layer).pictures[i / QUARTERS], i % QUARTERS) & NUMBER] = true;
    }
    for (int tile = 0; tile < TURNING_FIRST && count < NEW_TILES; tile++) {
        if (!used[tile] && !MapTileMoves(tile))
            numbers[count++] = (u16)tile;
    }
    return count == NEW_TILES;
}

static void make_mountains(void)
{
    enum { TILE_BYTES = 32, LOOK = 0xFC00, PLANES = 4 };
    /* which field's foot each has: the wood is longer here and shorter there, and the clearing with the hut is there once */
    static const u8 feet[NEW_FIELDS] = { 0, 0, 1, 2, 3, 6, 0, 1, 2, 3, 3, 6, 0, 0, 0, 1, 2, 3, 6, 0, 1, 2, 3, 3, 3, 6, 0, 0, 1, 2, 3, 3, 3, 3, 6 };
    u8 tiles[NEW_TILES][TILE_BYTES];
    u16 numbers[NEW_TILES];
    Mountains mountains;
    const u16 look = same_mountain(0, 0)->lower_left & LOOK;

    mountains_made = find_unused(numbers);
    if (!mountains_made)
        return;
    read_mountains(&mountains);
    memset(tiles, 0, sizeof tiles);
    for (int x = 0; x < NEW_DOTS; x++) {
        u8 dots[DOTS_DOWN];

        draw_column(&mountains, x, dots);
        for (int i = 0; i < DOTS_DOWN * PLANES; i++) {
            int y = i / PLANES, plane = i % PLANES;

            tiles[y / TILE * NEW_COLUMNS + x / TILE][plane / 2 * TILE * 2 + y % TILE * 2 + plane % 2] |=
                (u8)((dots[y] >> plane & 1) << (TILE - 1 - x % TILE));
        }
    }
    for (int first = 0, end; first < NEW_TILES; first = end) {      /* those whose numbers follow each other go together */
        for (end = first + 1; end < NEW_TILES && numbers[end] == numbers[end - 1] + 1; end++)
            ;
        video_tiles(TILES_MAP, numbers[first], tiles[first], end - first);
    }
    for (int i = 0; i < MOUNTAIN_ROWS * NEW_FIELDS; i++) {
        int row = i / NEW_FIELDS * 2, field = i % NEW_FIELDS;
        const TilePicture *foot = same_mountain(feet[field], MOUNTAIN_ROWS - 1);
        const u16 *upper = &numbers[row * NEW_COLUMNS + field * 2], *lower = upper + NEW_COLUMNS;

        new_mountains[i / NEW_FIELDS][field] = (TilePicture){
            .upper_left = look | upper[0], .upper_right = look | upper[1],
            .lower_left = row + 1 < NEW_ROWS ? look | lower[0] : foot->lower_left,
            .lower_right = row + 1 < NEW_ROWS ? look | lower[1] : foot->lower_right
        };
    }
}

const TilePicture *MapFarMountain(int number, int column)
{
    const Range *range = range_here();
    int from_first, row, at;

    if (view.x == 0 || range == NULL)
        return NULL;
    from_first = number - range->first;
    row = from_first / NUMBERS_A_ROW;
    if (from_first < 0 || row >= MOUNTAIN_ROWS || from_first % NUMBERS_A_ROW >= SAME_FIELDS)
        return NULL;
    if (!mountains_made)
        make_mountains();
    if (!mountains_made)
        return NULL;
    at = round_in(column_counted_on(column) - range->begins, ALL_FIELDS);
    return at < SAME_FIELDS ? same_mountain(at, row) : &new_mountains[row][at - SAME_FIELDS];
}

/* ---- */

bool MapFarIsNight(void) { return g.map_number == NIGHT_MAP; }

bool MapFarField(int column, int row, int screen_row, MapField *shown)
{
    enum { FIRE_ROWS_UP = 14 };

    column = column_counted_on(column);
    if (MapFarIsNight()) {
        night_at(column, row, 0, g.layer_1_tiles_x, g.layer_1_tiles_y, shown);
        return true;
    }
    if (g.map_number == FIRE_MAP) {
        night_at(column, row, FIRE_ROWS_UP, g.layer_2_tiles_x, g.layer_2_tiles_y, shown);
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
