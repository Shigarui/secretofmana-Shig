/*
 * map_mends.c: places that a larger view shows otherwise.
 *
 * What lies past a map's edge is worked out from the map itself (map_beyond.c), and that is right nearly everywhere. A few maps were drawn
 * with less care where the original never looks: a wood ends in water in a straight line, or its trees stand twice as close as they are
 * wide. Here it is said for each what to show there, always with fields of the same map.
 */
#include "engine/map_mends.h"

/* Each map's stand together. */
static const MapMend mends[] = {
    /* the wood goes on to the right, where the map has two columns of water left */
    { 19, MEND_ALL, 46, 28, 42, 56, 44, 0, 2, 0 },
    /* so here, up to the foot of the rocks */
    { 109, MEND_ALL, 28, 9, 44, 21, 24, 0, 4, 0 },
    { 109, MEND_SECOND_LAYER, 24, 10, 48, 1, 22, 10, 1, 1 },
    /* the tops of the trees, over which there would be only more trees */
    { 113, MEND_ALL, -40, 61, 40, 2, 0, 0, 2, 0 },
    { 113, MEND_ALL, 70, 48, 40, 2, 67, 0, 2, 0 },
    { 113, MEND_ALL, 15, 70, 2, 40, 0, 66, 0, 4 },
    /* the high grass under the trees gets an edge */
    { 128, MEND_SECOND_LAYER, 44, 46, 1, 1, 48, 50, 1, 1 },
    { 128, MEND_SECOND_LAYER, 44, 47, 1, 1, 47, 50, 1, 1 },
    /* the trees of a wood stand two fields apart, but where the original does not look only one */
    { 23, MEND_ALL, -40, 61, 52, 15, 12, 0, 2, 0 },
    { 23, MEND_ALL, -40, 76, 60, 68, 20, 76, 2, 4 },
    { 23, MEND_ALL, 20, 80, 16, 64, 20, 76, 2, 4 },
    { 23, MEND_ALL, 36, 88, 21, 56, 20, 76, 2, 4 },
    { 23, MEND_ALL, 90, 45, 46, 30, 86, 0, 2, 0 },
    { 25, MEND_ALIKE, -40, -40, 60, 76, 14, 4, 2, 4 },
    { 25, MEND_ALIKE, -40, 36, 51, 34, 14, 4, 2, 4 },
    { 25, MEND_ALL, -40, 68, 48, 2, 8, 0, 2, 0 },
    { 25, MEND_ALL, -40, 74, 53, 2, 13, 0, 2, 0 },
    { 25, MEND_ALIKE, -40, 76, 62, 60, 14, 86, 2, 4 },
    { 25, MEND_ALIKE, 30, 76, 106, 60, 74, 82, 2, 4 },
    { 25, MEND_ALL, 80, 23, 56, 3, 76, 0, 2, 0 },
    { 25, MEND_ALIKE, 79, 26, 57, 18, 86, 54, 2, 4 },
    { 25, MEND_ALIKE, 84, 44, 52, 32, 86, 54, 2, 4 },
    { 25, MEND_ALIKE, 79, 70, 5, 6, 86, 54, 2, 4 },
    /* the wood ends below with whole trees; and the hut at the right edge stands on its clearing, with nothing of another one beside it */
    { 133, MEND_ALL, -40, 16, 40, 4, 8, 0, 2, 4 },
    { 133, MEND_ALL, 27, 7, 39, 1, 21, 0, 1, 0 },
    { 133, MEND_ALL, 27, 8, 39, 5, 21, 9, 1, 1 },
    { 133, MEND_ALL, 26, 10, 1, 3, 18, 0, 1, 0 },
    { 133, MEND_ALL, 26, 13, 40, 1, 25, 0, 1, 0 },
    /* the war of the prologue: past the waterfall at the right edge stand torn bits of other places; the rock gets a foot, the rest is ground */
    { 178, MEND_ALL, 43, 0, 40, 40, 17, 9, 2, 2 },
    { 178, MEND_ALL, 36, 13, 7, 30, 17, 9, 2, 2 },
    { 178, MEND_ALL, 35, 15, 1, 30, 17, 9, 2, 2 },
    { 178, MEND_ALL, 41, 0, 2, 3, 17, 9, 2, 2 },
    { 178, MEND_ALL, 41, 7, 2, 3, 17, 9, 2, 2 },
    { 178, MEND_ALL, 36, 2, 1, 1, 38, 2, 1, 1 },
    { 178, MEND_ALL, 38, 8, 3, 1, 8, 7, 3, 1 },
    { 178, MEND_ALL, 38, 9, 2, 1, 12, 8, 1, 1 },
    { 178, MEND_ALL, 40, 9, 1, 1, 16, 13, 1, 1 },
    { 178, MEND_ALL, 41, 7, 1, 1, 12, 8, 1, 1 },
    /* three fields that belong to nothing */
    { 226, MEND_ALL, 36, 23, 3, 1, 34, 23, 1, 1 },
    /* the roof of the castle in ruins: the hedge goes on to the left as it does to the right, and the dark grass over it has an end */
    { 446, MEND_ALL, -40, 20, 40, 1, 0, 20, 1, 1 },
    { 446, MEND_ALL, -40, 5, 40, 12, 3, 5, 1, 1 },
    { 446, MEND_ALL, -1, 5, 1, 12, 0, 6, 1, 1 },
    { 446, MEND_ALL, -2, 6, 1, 10, 0, 6, 1, 1 },
    { 446, MEND_ALL, -3, 7, 1, 8, 0, 6, 1, 1 },
    { 446, MEND_ALL, -4, 8, 1, 6, 0, 6, 1, 1 },
    { 446, MEND_ALL, -5, 11, 1, 2, 0, 6, 1, 1 },
    { 446, MEND_ALL, -2, 5, 1, 1, 19, 11, 1, 1 },
    { 446, MEND_ALL, -3, 6, 1, 1, 19, 11, 1, 1 },
    { 446, MEND_ALL, -4, 7, 1, 1, 19, 11, 1, 1 },
    { 446, MEND_ALL, -5, 10, 1, 1, 19, 11, 1, 1 },
    { 446, MEND_ALL, -5, 13, 1, 1, 2, 15, 1, 1 },
    { 446, MEND_ALL, -4, 14, 1, 1, 2, 15, 1, 1 },
    { 446, MEND_ALL, -3, 15, 1, 1, 2, 15, 1, 1 },
    { 446, MEND_ALL, -2, 16, 1, 1, 2, 15, 1, 1 },
};

const MapMend *MapMendsOf(int map_number, int *count)
{
    /* the same place once more: the forest for the ending, and the roof when its boss comes */
    static const struct { u16 map, is; } copies[] = { { 152, 25 }, { 232, 446 } };
    int first = 0;

    for (int i = 0; i < COUNT(copies); i++) {
        if (map_number == copies[i].map)
            map_number = copies[i].is;
    }
    while (first < COUNT(mends) && mends[first].map != map_number)
        first++;
    *count = 0;
    while (first + *count < COUNT(mends) && mends[first + *count].map == map_number)
        ++*count;
    return *count > 0 ? &mends[first] : NULL;
}
