/*
 * data.c: game.dat, read once when the game starts, whole, and kept for the run.
 *
 * It is the American version's data, and behind that in the same form those of the other cartridges the player has, in the order of enum
 * Language: the Japanese one's whole, of the French and the German one what belongs to the language, where all other parts are empty. Last
 * come the pictures of a "New Game +", which the converter has made of the first two (plus/art.c).
 * tools/convert.py writes each: a head, a directory (place and size of each table in the order of DataTables, of each set in the
 * order of sets.inc, then the place of each routine's name), the names and the contents. All places are counted from its own
 * start. Its numbers have the low byte first, as those of the game's data.
 */
#include "data/data.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nshvc/nshvc.h"
#include "system/print.h"

DataTables data;

enum { FORMAT = 1, NO_SET = 0xFF };

typedef struct Head {
    char magic[8];
    u32le format, version;              /* the version: a Language */
    u32le size;                         /* with all that belongs to it */
    u32le tables, sets, routines;       /* how many of each */
} Head;
static const char MAGIC[8] = { 'S', 'O', 'M', 'G', 'D', 'A', 'T', 'A' };

typedef struct Part {
    u32le at, size;
} Part;

enum { TABLES = DATA_TABLES };
_Static_assert(sizeof(DataTables) % sizeof(const void *) == 0, "DataTables holds pointers and nothing else");

/* One version's data. */
typedef struct Version {
    const u8 *start;                    /* NULL: it is not there */
    const Part *sets;
    DataTables tables;
} Version;
enum { COPIES = LANGUAGES };
static Version versions[2 * LANGUAGES]; /* and behind them copies of all that a "New Game +" changes */
static Part copied[LANGUAGES][TABLES + DATA_SETS];      /* the copies' tables and sets, each with room behind what was copied */
static Language using;
static bool using_copies;

/* Where each set is taken from now. */
static const u8 *set_from[DATA_SETS];
static u32 set_size[DATA_SETS];

static u8 *file;                        /* all, one behind the other, and the copies */
static u32 file_size, file_print;
static u32 art_at;                      /* where the pictures of a "New Game +" are in it */
static const u32le *routine_names;
static u32 routine_count;

/* What those begin with. */
typedef struct ArtHead {
    char magic[8];
    u32le size, packs;                  /* bytes, with this; and what they are parted into */
} ArtHead;
static const char ART_MAGIC[8] = { 'S', 'O', 'M', 'G', 'A', 'R', 'T', '2' };

static void fail(const char *what)
{
    fprintf(stderr, "game.dat: %s\n", what);
    exit(1);
}

static const u8 *given;                 /* what has not been read yet of what data_give() was given; NULL: the file is read */
static u32 given_left;

void data_give(const u8 *bytes, u32 size)
{
    given = bytes;
    given_left = size;
}

/* As many bytes as there are, up to `size`. */
static u32 read_some(nshvc_asset asset, u8 *to, u32 size)
{
    u32 got = 0, more;

    if (given != NULL) {
        got = size < given_left ? size : given_left;
        memcpy(to, given, got);
        given += got;
        given_left -= got;
        return got;
    }
    while (got < size && (more = nshvc_asset_read(asset, to + got, size - got)) != 0)
        got += more;
    return got;
}

/* `before`: the version that lies before this one in the file, LANGUAGES: none. */
static void check_head(const Head *head, u32 before)
{
    if (memcmp(head->magic, MAGIC, sizeof MAGIC) != 0 || head->format != FORMAT || head->tables != TABLES || head->sets != DATA_SETS)
        fail("it does not belong to this program; make it anew with tools/convert.py");
    if (before == LANGUAGES ? head->version != ENGLISH : head->version <= before || head->version >= LANGUAGES)
        fail("the American version's data must come first, and the others' behind it in their order");
}

static size_t directory_size(const Head *head)
{
    return sizeof *head + (head->tables + head->sets) * sizeof(Part) + head->routines * sizeof(u32le);
}

static u32 version_at[LANGUAGES], version_last = LANGUAGES;       /* where they lie in the file, 0: not there or the first; the last one read */

/* Puts the next version of the file, or the pictures, behind what has been read of it, if there is more; returns where all of it lies
   now. */
static u8 *read_version(nshvc_asset asset, u8 *bytes)
{
    enum { MOST = 1 << 23 };
    Head head;
    u32 got = read_some(asset, (u8 *)&head, sizeof head), size;

    if (got == 0 && bytes != NULL)
        return bytes;
    if (got < sizeof head)
        fail("it is cut short; make it anew with tools/convert.py");
    if (bytes != NULL && memcmp(head.magic, ART_MAGIC, sizeof ART_MAGIC) == 0) {
        art_at = file_size;
        size = ((const ArtHead *)(const void *)&head)->size;
    } else {
        check_head(&head, version_last);
        version_last = head.version;
        version_at[version_last] = file_size;
        size = head.size;
    }
    if (size < sizeof head || size > MOST)
        fail("its directory is damaged");
    bytes = realloc(bytes, file_size + size);
    if (bytes == NULL)
        fail("there is no memory for it");
    memcpy(bytes + file_size, &head, sizeof head);
    if (read_some(asset, bytes + file_size + sizeof head, size - sizeof head) != size - sizeof head)
        fail("it is cut short; make it anew with tools/convert.py");
    file_size += size;
    return bytes;
}

/* Finds the parts of a version. */
static void open_version(Language version)
{
    const u8 *start = file + version_at[version];
    const Head *head = (const Head *)(const void *)start;
    const Part *parts = (const Part *)(const void *)(start + sizeof *head);
    const void *tables[TABLES];

    if (head->size < directory_size(head))
        fail("its directory is damaged");
    for (u32 i = 0; i < TABLES + DATA_SETS; i++)
        if (parts[i].at > head->size || parts[i].size > head->size - parts[i].at)
            fail("a part of it lies outside");
    for (int i = 0; i < TABLES; i++)
        tables[i] = start + parts[i].at;
    versions[version] = (Version){ .start = start, .sets = parts + TABLES };
    memcpy(&versions[version].tables, tables, sizeof tables);
}

/* ---- a sign of our own ---- */

/* The game has no plus. In each font it takes the place of a sign that nothing says. */
static void add_plus_sign(void)
{
    enum { LATIN_PLACE = 78, LATIN_BYTES = 12, KANA_PLACE = 325, KANA_BYTES = 18 };
    static const u8 latin[LATIN_BYTES] = { 0, 0, 0, 0x18, 0x18, 0x7E, 0x7E, 0x18, 0x18 };
    static const u8 kana[KANA_BYTES] = { 0, 0, 0, 0x06, 0x00, 0x60, 0x06, 0x07, 0xFE, 0x7F, 0xE0, 0x60, 0x06, 0x00, 0x60, 0, 0, 0 };

    for (Language l = 0; l < LANGUAGES; l++) {
        u8 *font = data_has(l) ? file + version_at[l] + versions[l].sets[SET_FONT].at : NULL;

        if (font != NULL && l == JAPANESE)
            memcpy(font + KANA_PLACE * KANA_BYTES, kana, sizeof kana);
        else if (font != NULL)
            memcpy(font + LATIN_PLACE * LATIN_BYTES, latin, sizeof latin);
    }
}

/* ---- the copies that a "New Game +" changes ---- */

enum { ALIGNED = 16 };

static const Part *parts_of(int version) { return versions[version].sets - TABLES; }

/* Where each part of the copies lies, from `at` on, with room behind it for what is added; returns the end. An empty part stays so. */
static u32 lay_out_copies(u32 at)
{
    for (Language l = 0; l < LANGUAGES; l++) {
        for (int i = 0; data_has(l) && i < TABLES + DATA_SETS; i++) {
            const u32 size = parts_of(l)[i].size;

            at = (at + ALIGNED - 1) / ALIGNED * ALIGNED;
            copied[l][i] = (Part){ at, size != 0 ? size + data_room(i) : 0 };
            at += copied[l][i].size;
        }
    }
    return at;
}

/* Their contents are not there yet. */
static void open_copies(void)
{
    for (Language l = 0; l < LANGUAGES; l++) {
        const void *tables[TABLES];

        if (!data_has(l))
            continue;
        for (int i = 0; i < TABLES; i++)
            tables[i] = file + copied[l][i].at;
        versions[COPIES + l] = (Version){ .start = file, .sets = &copied[l][TABLES] };
        memcpy(&versions[COPIES + l].tables, tables, sizeof tables);
    }
}

void data_copy_anew(void)
{
    for (Language l = 0; l < LANGUAGES; l++) {
        for (int i = 0; data_has(l) && i < TABLES + DATA_SETS; i++) {
            const Part part = parts_of(l)[i];
            u8 *to = file + copied[l][i].at;

            memcpy(to, versions[l].start + part.at, part.size);
            memset(to + part.size, 0, copied[l][i].size - part.size);
        }
    }
}

u8 *data_copy(Language l, int part, u32 *size)
{
    if (!data_has(l) || parts_of(l)[part].size == 0)
        return NULL;
    *size = parts_of(l)[part].size;
    return file + copied[l][part].at;
}

/* ---- which of the versions is read ---- */

bool data_has(Language l) { return versions[l].start != NULL; }
bool data_full_title(void) { return data_has(JAPANESE); }

const u8 *data_art(u32 *packs)
{
    const ArtHead *head = (const ArtHead *)(const void *)(file + art_at);

    *packs = head->packs;
    return (const u8 *)(head + 1);
}

static const Version *version_now(Language l) { return &versions[(using_copies ? COPIES : 0) + l]; }

static void take_set(const Version *from, DataSet set)
{
    set_from[set] = from->start + from->sets[set].at;
    set_size[set] = from->sets[set].size;
}

static void choose_versions(void)
{
    const Version *american = version_now(ENGLISH), *from = version_now(using);

    data = american->tables;
    for (int set = 0; set < DATA_SETS; set++)
        take_set(american, set);
#define LANGUAGE_TABLE(name) data.name = from->tables.name;
#define LANGUAGE_SET(name) take_set(from, SET_##name);
#include "data/languages.inc"
#undef LANGUAGE_TABLE
#undef LANGUAGE_SET
    if (data_full_title())
        take_set(version_now(JAPANESE), SET_TITLE_SCENERY);
}

void data_use_language(Language l)
{
    using = data_has(l) ? l : ENGLISH;
    choose_versions();
}

void data_use_copies(bool copies)
{
    using_copies = copies;
    choose_versions();
}

const u8 *data_of_version(Language l, DataSet set, u16 offset)
{
    const Version *v = version_now(l);

    if (offset > v->sets[set].size)
        fail("a place lies behind the end of its set");
    return v->start + v->sets[set].at + offset;
}

const u8 *data_event(Language l, int number)
{
    enum { IN_FIRST = 0x400 };
    const DataTables *tables = &version_now(l)->tables;

    if (number < IN_FIRST)
        return data_of_version(l, SET_EVENTS_FIRST, tables->event_starts_low[number]);
    return data_of_version(l, SET_EVENTS_SECOND, tables->event_starts_high[number - IN_FIRST]);
}

/* ---- all of it ---- */

void data_load(void)
{
    nshvc_asset asset = { 0 };
    Head head;

    if (given == NULL)
        asset = nshvc_asset_open("game.dat");
    if (given == NULL && asset.id == 0)
        fail("it is missing; tools/convert.py makes it from your own cartridge's ROM");

    u8 *bytes = read_version(asset, NULL);
    for (Language l = 1; l < LANGUAGES && art_at == 0; l++)
        bytes = read_version(asset, bytes);
    if (art_at == 0)
        bytes = read_version(asset, bytes);
    if (given == NULL)
        nshvc_asset_close(asset);
    if (art_at == 0)
        fail("the pictures of the New Game + are missing; make it anew with tools/convert.py");

    const u32 read = file_size;

    file = bytes;
    for (Language l = 0; l < LANGUAGES; l++)
        if (l == ENGLISH || version_at[l] != 0)
            open_version(l);
    file_size = lay_out_copies(read);
    file = realloc(bytes, file_size);
    if (file == NULL)
        fail("there is no memory for it");
    memcpy(&head, file, sizeof head);
    for (Language l = 0; l < LANGUAGES; l++)
        if (data_has(l))
            open_version(l);            /* where they lie now */
    open_copies();
    routine_names = (const u32le *)(const void *)(versions[0].sets + DATA_SETS);
    routine_count = head.routines;
    file_print = print_of(file, read);
    add_plus_sign();
    data_copy_anew();
    choose_versions();
}

/* ---- which of the versions is read ---- */

/* A place in a set; one outside it would be a mistake of the converter or of the caller. */
static const u8 *place_in(u32 set, u32 offset, u32 size)
{
    if (set >= DATA_SETS || offset > set_size[set] || size > set_size[set] - offset) {
        fprintf(stderr, "game.dat: set %u has no byte %u\n", (unsigned)set, (unsigned)offset);
        exit(1);
    }
    return set_from[set] + offset;
}

const u8 *data_at(DataSet set, u16 offset) { return offset == NO_LINK ? NULL : place_in(set, offset, 1); }

const u8 *data_linked(DataLink link) { return link.offset == NO_LINK ? NULL : place_in(link.set, link.offset, 1); }

const u8 *data_wide(DataWideLink link) { return link.set == NO_SET ? NULL : place_in(link.set, u24_value(link.offset), 1); }

const u8 *data_item(DataSet set, u32 number, u32 bytes) { return place_in(set, number * bytes, bytes); }

const char *data_routine_name(u16 number)
{
    if (number == 0)
        return NULL;
    if (number > routine_count)
        fail("a routine's number is too high");
    return (const char *)file + routine_names[number - 1];
}

/* ---- as numbers ---- */

u32 data_size(void) { return file_size; }

bool data_holds(const u8 *at, u32 *place)
{
    *place = (u32)((uintptr_t)at - (uintptr_t)file);
    return (uintptr_t)at >= (uintptr_t)file && (uintptr_t)at - (uintptr_t)file < data_size();
}

const u8 *data_from_start(u32 place) { return file + place; }

u32 data_print(void) { return file_print; }
