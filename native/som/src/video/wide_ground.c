/* wide_ground.c: see wide_ground.h. */
#include "video/wide_ground.h"

#include <string.h>

#include "plus/world.h"

enum { FIELD_DOTS = 8, FIELDS = WIDE_GROUND / FIELD_DOTS, HALF = FIELDS / 2 };

static nshvc_map map;
static u8 world[WORLD_FIELDS][WORLD_FIELDS];
static int look_now = -1;               /* which look of the world that is, see plus_world_look() */
static struct { bool any; int column, row; } laid;      /* the first field of the square, in the world */

void wide_ground_open(void) { map = nshvc_map_create(FIELDS, FIELDS); }

static void fetch_world(int look)
{
    for (int row = 0; row < WORLD_FIELDS; row++) {
        u8 room[WORLD_FIELDS];

        memcpy(world[row], WorldRow(row, room), WORLD_FIELDS);
    }
    look_now = look;
    laid.any = false;
}

static u8 field_at(int column, int row) { return world[row & (WORLD_FIELDS - 1)][column & (WORLD_FIELDS - 1)]; }

/* A field of the world has the same place in it wherever the square lies. */
static void send_row(int row)
{
    u16 words[FIELDS];

    for (int i = 0; i < FIELDS; i++)
        words[(laid.column + i) & (FIELDS - 1)] = field_at(laid.column + i, row);
    nshvc_map_write_snes(map, 0, (u32)(row & (FIELDS - 1)), FIELDS, 1, words);
}

static void send_column(int column)
{
    u16 words[FIELDS];

    for (int i = 0; i < FIELDS; i++)
        words[(laid.row + i) & (FIELDS - 1)] = field_at(column, laid.row + i);
    nshvc_map_write_snes(map, (u32)(column & (FIELDS - 1)), 0, 1, FIELDS, words);
}

static void send_all(void)
{
    static u16 words[FIELDS * FIELDS];

    for (int i = 0; i < FIELDS; i++) {
        const int row = laid.row + i;

        for (int k = 0; k < FIELDS; k++)
            words[(row & (FIELDS - 1)) * FIELDS + ((laid.column + k) & (FIELDS - 1))] = field_at(laid.column + k, row);
    }
    nshvc_map_write_snes(map, 0, 0, FIELDS, FIELDS, words);
}

/* The way from one field of the world to another, the shorter way round. */
static int way(int from, int to)
{
    const int by = (to - from) & (WORLD_FIELDS - 1);

    return by >= WORLD_FIELDS / 2 ? by - WORLD_FIELDS : by;
}

/* The square follows the flight: a row and a column at a time, or all of it at once where it has gone farther. */
static void follow(int column, int row)
{
    enum { FAR = 8 };
    const int across = way(laid.column, column), down = way(laid.row, row);

    if (laid.any && across == 0 && down == 0)
        return;

    const bool all = !laid.any || across > FAR || across < -FAR || down > FAR || down < -FAR;
    laid.any = true;
    laid.column = column;
    laid.row = row;
    if (all) {
        send_all();
        return;
    }
    for (int i = 0; i < across; i++)
        send_column(column + FIELDS - 1 - i);
    for (int i = 0; i < -across; i++)
        send_column(column + i);
    for (int i = 0; i < down; i++)
        send_row(row + FIELDS - 1 - i);
    for (int i = 0; i < -down; i++)
        send_row(row + i);
}

/* A scroll less the centre, as the console takes it: of ten bits with a sign. */
static int in_ten_bits(int by) { return ((by + NARROW_GROUND / 2) & (NARROW_GROUND - 1)) - NARROW_GROUND / 2; }

void wide_ground_lay(nshvc_mode7 *ground, int world_x, int world_y)
{
    const int x = world_x % WIDE_GROUND, y = world_y % WIDE_GROUND, look = plus_world_look();

    if (look != look_now)
        fetch_world(look);
    follow((world_x / FIELD_DOTS - HALF) & (WORLD_FIELDS - 1), (world_y / FIELD_DOTS - HALF) & (WORLD_FIELDS - 1));
    ground->scroll_x = (s16)(x + in_ten_bits(ground->scroll_x - ground->centre_x));
    ground->scroll_y = (s16)(y + in_ten_bits(ground->scroll_y - ground->centre_y));
    ground->centre_x = (s16)x;
    ground->centre_y = (s16)y;
    ground->map = map;
    ground->whole_map = 1;
}
