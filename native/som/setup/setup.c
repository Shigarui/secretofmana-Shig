/* setup.c: the player's ROMs made into the game's data folder, and that folder found again (setup.h).
 *
 * The folder is made beside its place (data.new) and renamed when it is whole, so a setup that stops partway, or an app closed in the
 * middle of one, leaves the old data or none. */
#include <stdlib.h>
#include <string.h>
#include "setup.h"
#include "setup_int.h"
#include "som_convert.h"
#include "data/data.h"
#include "system/language.h"
#include "parts.h"              /* made by release/build.sh: size and MD5 of each part of game.dat */
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

#define DATA "game.dat"
#define DONE "setup.txt"
#define MORE "add-language.txt"             /* the player wishes to be asked again at the next start */

const setup_rom setup_roms[SETUP_ROMS] = {
    { "Secret of Mana (USA)", "Secret of Mana (USA)", "Needed: the game itself.", "10a894199a9adc50ff88815fd9853e19" },
    { "Seiken Densetsu 2 (Japan)", "Seiken Densetsu 2 (Japan)",
      "If you have it: adds Japanese, and the pictures the US version censored.", "0836745a2275bad48e0f98a7925fe4a2" },
    { "Secret of Mana (France) (Rev 1)", "Secret of Mana (France, Rev 1)", "If you have it: adds French.", "5e1602019d4e337b9c6a714a6224ba1d" },
    { "Secret of Mana (Germany)", "Secret of Mana (Germany)", "If you have it: adds German.", "b57303407986c0d28f2d78f931efc59c" },
};
static const char *const kept[SETUP_ROMS] = { "us.bin", "jp.bin", "fr.bin", "de.bin" };
static const char *const letters[SETUP_ROMS] = { "us", "jp", "fr", "de" };

char setup_given[SETUP_ROMS][SETUP_LONG];

/* ---- the ROMs ---------------------------------------------------------------------------- */
static void md5_hex(const uint8_t *p, size_t n, char hex[33])
{
    setup_md5 m;
    uint8_t d[16];
    setup_md5_init(&m);
    setup_md5_update(&m, p, n);
    setup_md5_final(&m, d);
    setup_md5_hex(d, hex);
}

/* the file, read, without a copier's header, when it is the one asked for; else NULL, with what it is in c */
static uint8_t *load(int which, const char *path, setup_check *c)
{
    enum { HEADER = 512 };
    size_t n = 0;
    uint8_t *r;
    char md5[33];
    int header, i;
    memset(c, 0, sizeof *c);
    if (setup_file_size(path) > 16 * (uint64_t)SOM_ROM_BYTES) {     /* (not read whole to say so) */
        snprintf(c->note, sizeof c->note, "This is not %s: it is far too large.", setup_roms[which].name);
        return NULL;
    }
    if (!(r = setup_read_file(path, &n))) {
        snprintf(c->note, sizeof c->note, "The file could not be read.");
        return NULL;
    }
    md5_hex(r, n, c->md5);
    memcpy(md5, c->md5, sizeof md5);
    header = n == SOM_ROM_BYTES + HEADER;
    if (header) {
        memmove(r, r + HEADER, n -= HEADER);
        md5_hex(r, n, md5);
    }
    if (n == SOM_ROM_BYTES && !strcmp(md5, setup_roms[which].md5)) {
        c->ok = 1;
        if (header)
            snprintf(c->note, sizeof c->note, "It has a copier's header, which is left out.");
        return r;
    }
    for (i = 0; i < SETUP_ROMS; i++)
        if (!strcmp(md5, setup_roms[i].md5))
            snprintf(c->note, sizeof c->note, "This is %s, which has a place of its own.", setup_roms[i].name);
    if (n > 4 && !memcmp(r, "PK\3\4", 4))
        snprintf(c->note, sizeof c->note, "This is a zip: unzip it and choose the file that is in it.");
    else if (!c->note[0])
        snprintf(c->note, sizeof c->note, "This is not %s, or it is a changed copy.", setup_roms[which].name);
    free(r);
    return NULL;
}

int setup_check_rom(int which, const char *path, setup_check *out)
{
    free(load(which, path, out));
    return out->ok;
}

void setup_line(int which, const char *name, const setup_check *c, char *out, size_t n)
{
    if (!name)
        snprintf(out, n, "%s", setup_have(which) ? "It is here already." : "No file chosen");
    else if (!c)
        snprintf(out, n, "%s: checking...", name);
    else if (c->ok)
        snprintf(out, n, SETUP_ITS_MD5 "%s  matches\n%s%s%s", c->md5, name, c->note[0] ? ". " : "", c->note);
    else if (c->md5[0])
        snprintf(out, n, SETUP_ITS_MD5 "%s  does not match\n%s. %s%s", c->md5, name, c->note, which == SETUP_US ? "" : " It is left out.");
    else
        snprintf(out, n, "%s. %s", name, c->note);
}

int setup_can_go(int why, const int ok[SETUP_ROMS])
{
    int i, any = 0;
    for (i = 0; i < SETUP_ROMS; i++)
        any |= ok[i];
    return why == SETUP_ADD ? any : ok[SETUP_US] || setup_have(SETUP_US);
}

/* ---- the folder -------------------------------------------------------------------------- */
static char s_dir[SETUP_LONG];              /* the data folder */
static char s_from[SETUP_LONG];             /* another copy's, to be taken */
static uint8_t *s_pack;                     /* game.dat, when it was read or made in this run */
static size_t s_pack_n;

const char *setup_data_dir(void) { return s_dir; }

/* the parts of game.dat for these ROMs, in their order; their number */
static int parts_for(unsigned roms, const setup_part *out[SETUP_ROMS + 1])
{
    int n = 0, i;
    for (i = 0; i < SETUP_ROMS; i++)
        if (roms >> i & 1)
            out[n++] = &setup_part_of[i];
    out[n++] = roms >> SETUP_JP & 1 ? &setup_part_art_both : &setup_part_art;
    return n;
}

static int is_whole(unsigned roms, const uint8_t *p, size_t size)
{
    const setup_part *part[SETUP_ROMS + 1];
    char md5[33];
    int n = parts_for(roms, part), i;
    for (i = 0; i < n; i++) {
        if (size < part[i]->size)
            return 0;
        md5_hex(p, part[i]->size, md5);
        if (strcmp(md5, part[i]->md5))
            return 0;
        p += part[i]->size;
        size -= part[i]->size;
    }
    return size == 0;
}

/* the ROMs that setup.txt names, a bit for each; 0: there is none, so the folder is not whole */
static unsigned named(const char *dir)
{
    char p[SETUP_LONG], t[256], w[8];
    size_t n = 0;
    char *d;
    unsigned roms = 0;
    int i, at = 5, k;
    setup_join(p, sizeof p, dir, DONE);
    if (!(d = setup_read_file(p, &n)))
        return 0;
    snprintf(t, sizeof t, "%.*s", (int)(n < sizeof t ? n : sizeof t - 1), d);
    free(d);
    if (strncmp(t, "roms=", 5))
        return 0;
    for (; sscanf(t + at, "%7s%n", w, &k) == 1; at += k)
        for (i = 0; i < SETUP_ROMS; i++)
            if (!strcmp(w, letters[i]))
                roms |= 1u << i;
    return roms & 1u << SETUP_US ? roms : 0;
}

static int has_rom(const char *dir, int which)
{
    char p[SETUP_LONG];
    setup_check c;
    setup_join(p, sizeof p, dir, kept[which]);
    return setup_file_size(p) == SOM_ROM_BYTES && setup_check_rom(which, p, &c);
}

static unsigned roms_in(const char *dir)
{
    unsigned roms = 0;
    int i;
    for (i = 0; i < SETUP_ROMS; i++)
        roms |= (unsigned)has_rom(dir, i) << i;
    return roms;
}

static unsigned s_there;                    /* roms_in(s_dir), which is asked for on every change of a page */
static int s_there_known;                   /* (not since the last look, which can be another app process's: Android) */

int setup_have(int which)
{
    if (!s_there_known) {
        s_there = roms_in(s_dir);
        s_there_known = 1;
    }
    return s_there >> which & 1;
}

enum { NONE, OLD, READY };                  /* it has to be asked for; the ROMs in the folder give it; play */

/* keep: game.dat stays in memory for the game */
static int state(const char *dir, int keep)
{
    char p[SETUP_LONG];
    unsigned roms = named(dir), there;
    size_t n = 0;
    uint8_t *d;
    if (roms) {
        setup_join(p, sizeof p, dir, DATA);
        d = setup_read_file(p, &n);
        if (d && is_whole(roms, d, n)) {
            if (keep) {
                free(s_pack);
                s_pack = d;
                s_pack_n = n;
            } else {
                free(d);
            }
            return READY;
        }
        free(d);
    }
    there = roms_in(dir);
    return there & 1u << SETUP_US && (there & roms) == roms ? OLD : NONE;
}

/* ---- the work ----------------------------------------------------------------------------- */
typedef struct job {
    setup_progress cb;
    void *ctx;
    volatile int *cancel;
    char *err;
    size_t n;
} job;

static void say(job *j, double f, const char *s)
{
    if (j->cb)
        j->cb(j->ctx, f, s);
}

static int go_on(job *j)
{
    if (!j->cancel || !*j->cancel)
        return 1;
    setup_error(j->err, j->n, "The setup was stopped.");
    return 0;
}

static int put(job *j, const char *dir, const char *name, const void *p, size_t n)
{
    char path[SETUP_LONG];
    setup_join(path, sizeof path, dir, name);
    if (setup_write_file(path, p, n))
        return 1;
    setup_error(j->err, j->n, "%s could not be written. Is there enough free space? The game's data takes about 15 MB.", path);
    return 0;
}

static int add_part(job *j, uint8_t *part, size_t size, const setup_part *want, const char *why)
{
    char md5[33];
    uint8_t *all;
    if (!part) {
        setup_error(j->err, j->n, "The game's data could not be made: %s", why);
        return 0;
    }
    md5_hex(part, size, md5);
    if (size != want->size || strcmp(md5, want->md5)) {
        setup_error(j->err, j->n, "The game's data is not what it should be (%s, not %s).", md5, want->md5);
        return 0;
    }
    if (!(all = realloc(s_pack, s_pack_n + size))) {
        setup_error(j->err, j->n, "There is not enough memory.");
        return 0;
    }
    memcpy(all + s_pack_n, part, size);
    s_pack = all;
    s_pack_n += size;
    return 1;
}

/* the ROMs, whole, made into s_pack */
static int convert(job *j, uint8_t *const rom[SETUP_ROMS])
{
    static const char *const doing[SETUP_ROMS] = { "Converting the game", "Converting the Japanese version", "Converting the French version",
                                                   "Converting the German version" };
    uint8_t *made[SETUP_ROMS] = { 0 }, *art = NULL;
    size_t size[SETUP_ROMS] = { 0 }, n = 0;
    char why[512] = "";
    int i, ok = 1;
    free(s_pack);
    s_pack = NULL;
    s_pack_n = 0;
    for (i = 0; ok && i < SETUP_ROMS; i++) {
        if (!rom[i])
            continue;
        say(j, 0.2 + 0.15 * i, doing[i]);
        made[i] = som_convert(rom[i], (SomVersion)i, &size[i], why, sizeof why, NULL);
        ok = add_part(j, made[i], size[i], &setup_part_of[i], why) && go_on(j);
    }
    if (ok) {
        say(j, 0.8, "Making the pictures of New Game +");
        art = som_art(made[SETUP_US], size[SETUP_US], made[SETUP_JP], &n, why, sizeof why);
        ok = add_part(j, art, n, rom[SETUP_JP] ? &setup_part_art_both : &setup_part_art, why) && go_on(j);
    }
    for (i = 0; i < SETUP_ROMS; i++)
        free(made[i]);
    free(art);
    return ok;
}

/* the new folder into its place; the old one stays until it is there */
static int place(job *j, const char *made)
{
    char old[SETUP_LONG + 8];
    snprintf(old, sizeof old, "%s.old", s_dir);
    setup_rmtree(old);
    if (setup_exists(s_dir) && !setup_rename(s_dir, old)) {
        setup_error(j->err, j->n, "%s could not be replaced. Is a file in it open?", s_dir);
        return 0;
    }
    if (!setup_rename(made, s_dir)) {
        setup_rename(old, s_dir);
        setup_error(j->err, j->n, "%s could not be written.", s_dir);
        return 0;
    }
    setup_rmtree(old);
    s_there_known = 0;
    return 1;
}

/* the data folder anew: of the files chosen, and for the others what the folder `from` keeps */
static int make(job *j, const char *const chosen[SETUP_ROMS], const char *from, unsigned wanted)
{
    char made[SETUP_LONG + 8], p[SETUP_LONG], t[64] = "roms=";
    uint8_t *rom[SETUP_ROMS] = { 0 };
    setup_check c;
    int i, ok = 1;
    say(j, 0.02, "Reading the ROMs");
    for (i = 0; ok && i < SETUP_ROMS; i++) {
        if (chosen && chosen[i]) {
            rom[i] = load(i, chosen[i], &c);
        } else if (wanted >> i & 1) {
            setup_join(p, sizeof p, from, kept[i]);
            rom[i] = load(i, p, &c);
        } else {
            continue;
        }
        if (!rom[i])
            setup_error(j->err, j->n, "%s: %s", setup_roms[i].title, c.note);
        ok = rom[i] != NULL && go_on(j);
    }
    if (ok && !rom[SETUP_US]) {
        setup_error(j->err, j->n, "The ROM of %s is needed.", setup_roms[SETUP_US].name);
        ok = 0;
    }
    snprintf(made, sizeof made, "%s.new", s_dir);
    if (ok) {
        setup_rmtree(made);
        if (!(ok = setup_mkdirs(made)))
            setup_error(j->err, j->n, "The folder %s could not be made.", made);
    }
    ok = ok && convert(j, rom);
    if (ok)
        say(j, 0.9, "Writing the game's data");
    for (i = 0; ok && i < SETUP_ROMS; i++) {
        if (!rom[i])
            continue;
        ok = put(j, made, kept[i], rom[i], SOM_ROM_BYTES) && go_on(j);
        snprintf(t + strlen(t), sizeof t - strlen(t), "%s%s", i ? " " : "", letters[i]);
    }
    snprintf(t + strlen(t), sizeof t - strlen(t), "\n");
    ok = ok && put(j, made, DATA, s_pack, s_pack_n) && put(j, made, DONE, t, strlen(t)) && place(j, made);
    if (!ok)
        setup_rmtree(made);
    for (i = 0; i < SETUP_ROMS; i++)
        free(rom[i]);
    return ok;
}

int setup_work(int why, const char *const rom[SETUP_ROMS], setup_progress cb, void *ctx, volatile int *cancel, char *err, size_t n)
{
    job j = { cb, ctx, cancel, err, n };
    const char *from = why == SETUP_TAKE ? s_from : s_dir;
    int ok;
    if (err && n)
        err[0] = 0;
    say(&j, 0, "Starting");
    ok = make(&j, why == SETUP_ASK || why == SETUP_ADD ? rom : NULL, from, roms_in(from));
    if (ok)
        say(&j, 1, "Done");
    return ok;
}

/* ---- the setup without a window (SOM_GO): what it does is said on stderr -------------------------- */
static int s_plain_why, s_plain_ok;

static void told(void *ctx, double f, const char *what)
{
    (void)ctx;
    if (what)
        fprintf(stderr, "setup: %3d%%  %s\n", (int)(f * 100), what);
}

#ifdef _WIN32
static DWORD WINAPI plain_main(LPVOID p)
#else
static void *plain_main(void *p)
#endif
{
    const char *rom[SETUP_ROMS];
    char err[1024];
    int i;
    (void)p;
    for (i = 0; i < SETUP_ROMS; i++)
        rom[i] = setup_given[i][0] ? setup_given[i] : NULL;
    s_plain_ok = setup_work(s_plain_why, rom, told, NULL, NULL, err, sizeof err);
    if (!s_plain_ok)
        fprintf(stderr, "setup: %s\n", err);
    return 0;
}

int setup_plain(int why)
{
    s_plain_why = why;
#ifdef _WIN32
    HANDLE h = CreateThread(NULL, SETUP_STACK, plain_main, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (h) {
        WaitForSingleObject(h, INFINITE);
        CloseHandle(h);
    }
#else
    pthread_attr_t a;
    pthread_t t;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, SETUP_STACK);
    if (pthread_create(&t, &a, plain_main, NULL) == 0)
        pthread_join(t, NULL);
    pthread_attr_destroy(&a);
#endif
    return s_plain_ok;
}

/* SOM_ROMS: each file is known by what is in it */
static void read_given(void)
{
    const char *s = getenv("SOM_ROMS");
    while (s && *s) {
        char p[SETUP_LONG];
        size_t n = strcspn(s, "|");
        setup_check c;
        int i, found = 0;
        snprintf(p, sizeof p, "%.*s", (int)n, s);
        for (i = 0; i < SETUP_ROMS && !found; i++)
            if ((found = setup_check_rom(i, p, &c)) != 0)
                snprintf(setup_given[i], SETUP_LONG, "%s", p);
        if (!found)                         /* (so that a page says what is wrong with it) */
            snprintf(setup_given[SETUP_US], SETUP_LONG, "%s", p);
        s += n + (s[n] == '|');
    }
}

/* ---- the start ---------------------------------------------------------------------------- */
static int s_can_ask;                       /* a language can still be added */

int setup_more_wanted(int forget)
{
    char p[SETUP_LONG];
    setup_join(p, sizeof p, s_dir, MORE);
    if (!setup_exists(p))
        return 0;
    if (forget)
        setup_rmtree(p);
    return 1;
}

/* the pause menu's Add Language: the next start asks */
static bool ask_for_more(void)
{
    char p[SETUP_LONG];
    setup_join(p, sizeof p, s_dir, MORE);
    return setup_write_file(p, "1\n", 2);
}

int setup_look(void)
{
    char saves[SETUP_LONG];
    int now;
    setup_find(s_dir, sizeof s_dir);
    s_there_known = 0;
    now = state(s_dir, 1);
    if (now == READY)
        return setup_more_wanted(0) ? SETUP_ADD : SETUP_READY;
    if (now == OLD)
        return SETUP_UPDATE;
    return setup_noted(saves, s_from, sizeof s_from) && s_from[0] && strcmp(s_from, s_dir) && state(s_from, 0) != NONE ? SETUP_TAKE : SETUP_ASK;
}

int setup_first_launch(void)
{
    const char *go = getenv("SOM_GO");
    const int plain = go && go[0] && strcmp(go, "0");
    const char *saves = setup_save_dir();
    int why = setup_look(), i, played;
    if (saves)
        setup_use_saves(saves);
    if (why != SETUP_READY) {
        read_given();
        played = plain ? setup_plain(why) : host_setup(why);
        if (why == SETUP_ADD)               /* (asked once, whatever came of it: the data that was there is still good) */
            setup_more_wanted(1);
        if (!played || state(s_dir, 1) != READY)
            return 0;
    }
    setup_note();
    setup_drop_stand_in(s_dir);
    s_can_ask = 0;
    for (i = 0; i < SETUP_ROMS; i++)
        s_can_ask |= !(named(s_dir) >> i & 1);
    language_ask_later = s_can_ask ? ask_for_more : NULL;
    data_give(s_pack, (uint32_t)s_pack_n);  /* for the whole run */
    return 1;
}
