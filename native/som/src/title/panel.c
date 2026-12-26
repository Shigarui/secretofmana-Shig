/* The panel in front of the sky: a picture on layer 3 with a moving part made of nine sprites. */
#include "title/sky.h"

#include "video/video.h"

static KEEP_HERE struct {
    TitleSprite *sprites[PANEL_SPRITES];
    int frame;                  /* 0 to 3 */
    int delay;                  /* frames until the next one */
} panel;

/* A larger view shows more on both sides of the original's 32 columns, which stand in the middle: at the left, where the picture ends in the
   crown of a tree, the crown goes on with a few gaps in it, and at the right the open sky. */
enum { ROWS = 14, BESIDE = 32 };

static void draw_beside(const u16 words[ROWS][TITLE_COLUMNS])
{
    enum { FLIP_X = 0x4000, FLIP_Y = 0x8000, GAP_ROW = 3, GAP_COLUMN = 6 };     /* a gap of two tiles, one over the other, dark all round */
    static const struct { u8 column, row; u16 flips; } gaps[] = { { 26, 6, FLIP_X }, { 19, 10, FLIP_Y }, { 13, 4, 0 }, { 8, 8, FLIP_X | FLIP_Y } };
    u16 crown[ROWS][BESIDE], sky[ROWS][BESIDE];

    for (int i = 0; i < ROWS * BESIDE; i++) {
        crown[i / BESIDE][i % BESIDE] = words[0][0];
        sky[i / BESIDE][i % BESIDE] = words[ROWS / 2][TITLE_COLUMNS - 1];
    }
    for (int i = 0; i < COUNT(gaps); i++) {
        for (int half = 0; half < 2; half++) {
            int from = gaps[i].flips & FLIP_Y ? 1 - half : half;

            crown[gaps[i].row + half][gaps[i].column] = words[GAP_ROW + from][GAP_COLUMN] ^ gaps[i].flips;
        }
    }
    video_map(MAP_TITLE_3, 0, 0, BESIDE, ROWS, crown[0]);
    video_map(MAP_TITLE_3, BESIDE + TITLE_COLUMNS, 0, BESIDE, ROWS, sky[0]);
}

/*
 * @routine E0:BA7F TitlePanelDraw
 * WHAT IT DOES: Puts the panel's picture on layer 3, 56 lines down.
 * HOW: Its 14 rows have 32 tiles each: 16 that go on from row to row, and beside them the 16 that lie 256 tiles further on.
 */
static void TitlePanelDraw(void)
{
    enum { TILES = 512, HALF = 16, HALF_TILES = 256, IN_FRONT = 0x2000, EMPTY = 0x210F };
    u16 words[ROWS][TITLE_COLUMNS];
    int palette = TitlePaletteTake(0);

    video_tiles(TILES_TITLE_3, 0, data_at(SET_TITLE_PANEL_TILES, 0), TILES);
    TitlePaletteLoad(palette, 1, COUNT(title_tables()->panel_colours), title_tables()->panel_colours);
    TitlePaletteSend(palette);

    for (int row = 0; row < ROWS; row++) {
        for (int i = 0; i < HALF; i++) {
            words[row][i] = (u16)((row * HALF + i) | palette << 10 | IN_FRONT);
            words[row][HALF + i] = words[row][i] + HALF_TILES;
        }
    }
    video_map_fill(MAP_TITLE_3, EMPTY);
    video_map(MAP_TITLE_3, BESIDE, 0, TITLE_COLUMNS, ROWS, words[0]);
    draw_beside(words);
    picture.scroll[2].x = BESIDE * 8;
    picture.scroll[2].y = -56;
}

/*
 * @routine E0:B97A TitlePanelInit
 * WHAT IT DOES: Draws the panel and makes its nine sprites.
 * HOW: A slip of the original, kept: only the first sprite is asked for with the kind meant for all. The others get a kind
 * whose priority is 0, so they lie further back than the first.
 */
static void TitlePanelInit(void)
{
    enum { SPRITE_PALETTES = 8, KIND = 9, WRONG_KIND = 0, TOP = 134, LEFT = 96 };
    int palette;

    TitlePanelDraw();
    palette = TitlePaletteTake(SPRITE_PALETTES);
    TitlePaletteLoad(palette, 1, COUNT(title_tables()->panel_sprite_colours), title_tables()->panel_sprite_colours);
    TitlePaletteSend(palette);

    for (int i = 0; i < PANEL_SPRITES; i++) {
        TitleSprite *s = TitleSpriteTake(i == 0 ? KIND : WRONG_KIND);

        s->palette = (u8)(palette - SPRITE_PALETTES);
        s->y = title_tables()->panel_places[i].down + TOP;
        s->x = title_tables()->panel_places[i].right + LEFT;
        panel.sprites[i] = s;
    }
    panel.frame = 0;
    panel.delay = 0;
}

/*
 * @routine E0:BA21 TitlePanelStep
 * WHAT IT DOES: Shows the next of the four frames of the panel's sprites.
 * HOW: After the last frame it starts again and lets chance choose how fast the next round goes: 8 frames a step in one of
 * four cases, else 16. The first round has no waits, so it is over in the frame it begins in.
 */
static void TitlePanelStep(void)
{
    enum { CHANCES = 4, FAST = 8, SLOW = 16 };

    if (++panel.frame >= PANEL_FRAMES) {
        panel.delay = TitleRandomBelow(CHANCES) == 0 ? FAST : SLOW;
        panel.frame = 0;
    }
    for (int i = 0; i < PANEL_SPRITES; i++) {
        panel.sprites[i]->tile = (u16)(title_tables()->panel_frame_tiles[panel.frame] + i);
        TitleSpriteDraw(panel.sprites[i]);
    }
}

/*
 * @routine E0:B949 TitlePanelThread
 * @routine E0:BA01 TitlePanelRun
 * WHAT IT DOES: The thread of the panel: draws it and then keeps its nine sprites moving.
 */
static Progress TitlePanelThread(TitleThread *t)
{
    enum { BEGIN, MOVE, REST };

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            TitlePanelInit();
            step_to(&t->step, MOVE);
            break;
        case MOVE:
            TitlePanelStep();
            step_to(&t->step, REST);
            break;
        case REST:
            if (TitleThreadWait(t, panel.delay) == WAITING)
                return WAITING;
            step_to(&t->step, MOVE);
            break;
        }
    }
}
const TitlePlan title_panel_plan = { TitlePanelThread, NULL, 0x70 };
