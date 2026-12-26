/* The sprites in the show of Flammie's coming. */
#include "mode7/flammie_parts.h"

#include "video/video.h"

static KEEP Sprite sprites[SPRITES];    /* those of the next frame */
static KEEP int added;

void FlightFlammieSpritesBegin(void)
{
    for (int i = 0; i < SPRITES; i++)
        sprites[i] = (Sprite){ .y = SPRITE_OFF };
    added = 0;
}

/*
 * @routine C6:4604 FlightFlammieAddSprite
 * @routine C6:462B FlightFlammieBuildSprites
 */
void FlightFlammieAddSprite(int x, int y, u8 tile, bool large)
{
    sprites[added++] = (Sprite){ .x = (s16)x, .y = (s16)y, .look = tile, .large = large };
}

/*
 * @routine C6:46C5 FlightFlammieSendSprites
 */
void FlightFlammieSendSprites(void)
{
    video_sprites(sprites);
}
