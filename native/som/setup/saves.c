/* saves.c: where this copy of the game keeps its saved games and its data (setup.h).
 *
 * Both are beside the game. Where that cannot be written (a Mac's app opened straight from Downloads is such a one) they are in the system's
 * place for the game, in folders of the same names, until it can.
 *
 * The first time a copy is played its saves folder is made of the saves there are: those of the copy played last, whose place is noted; or
 * those of a game that the Builder made, beside this one or in the system's place. They are copied, never moved, into a folder of another
 * name, which gets its own when all are there: a start that stops partway leaves nothing. A folder that has to give way is set aside. */
#include <stdlib.h>
#include <string.h>
#include "setup.h"
#include "setup_int.h"

#define NOTE "last-played.txt"              /* two lines: the saves folder, the data folder */
#define ORIGIN "played-by.txt"              /* in the system's place: the game's folder that its saves stand in for */

static char s_saves[SETUP_LONG];
static int s_found, s_writable, s_told;

/* ---- the note ------------------------------------------------------------------------------- */
static int read_text(const char *dir, const char *name, char *out, size_t n)
{
    char p[SETUP_LONG];
    size_t k = 0;
    char *t;
    out[0] = 0;
    setup_join(p, sizeof p, dir, name);
    if (!(t = setup_read_file(p, &k)))
        return 0;
    snprintf(out, n, "%.*s", (int)k, t);
    free(t);
    return out[0] != 0;
}

int setup_noted(char *saves, char *data, size_t n)
{
    static char t[2 * SETUP_LONG];
    char *second;
    saves[0] = data[0] = 0;
    if (!setup_beside() || !setup_home() || !read_text(setup_home(), NOTE, t, sizeof t))
        return 0;
    second = strchr(t, '\n');
    if (second) {
        *second++ = 0;
        second[strcspn(second, "\n")] = 0;
        snprintf(data, n, "%s", second);
    }
    snprintf(saves, n, "%s", t);
    return 1;
}

void setup_note(void)
{
    static char now[2 * SETUP_LONG], was[2 * SETUP_LONG];
    char p[SETUP_LONG];
    if (!setup_beside() || !setup_home() || s_told)
        return;
    snprintf(now, sizeof now, "%s\n%s\n", s_saves, setup_data_dir());
    if (read_text(setup_home(), NOTE, was, sizeof was) && !strcmp(was, now))
        return;
    setup_join(p, sizeof p, setup_home(), NOTE);
    if (setup_mkdirs(setup_home()))
        setup_write_file(p, now, strlen(now));
}

/* ---- the saves -------------------------------------------------------------------------------- */
/* a save or a setting, and not the log, a note or a file half written */
static int is_kept(const char *name)
{
    size_t n = strlen(name);
    return name[0] != '.' && strcmp(name, "log.txt") && strcmp(name, NOTE) && strcmp(name, ORIGIN) && !(n > 4 && !strcmp(name + n - 4, ".tmp"));
}

typedef struct copying { const char *from, *to; int ok, files, games; } copying;

static void copy_one(void *ctx, const char *name)
{
    copying *c = ctx;
    char a[SETUP_LONG], b[SETUP_LONG];
    size_t n = 0;
    void *d;
    setup_join(a, sizeof a, c->from, name);
    if (setup_is_dir(a) || !is_kept(name))
        return;
    c->files++;
    c->games += !strcmp(name, "som.sav") || !strcmp(name, "quick.sav");
    if (!c->to)
        return;
    setup_join(b, sizeof b, c->to, name);
    d = setup_read_file(a, &n);             /* (NULL for an empty one, too) */
    if (!(d ? setup_write_file(b, d, n) : setup_file_size(a) == 0 && setup_write_file(b, "", 0)))
        c->ok = 0;
    free(d);
}

/* what is in a folder of saves: 0 nothing, 1 settings alone, 2 a saved game */
static int worth(const char *dir)
{
    copying c = { dir, NULL, 1, 0, 0 };
    if (!dir[0] || !setup_is_dir(dir))
        return 0;
    setup_each(dir, copy_one, &c);
    return c.games ? 2 : c.files ? 1 : 0;
}

/* to a name that nothing has: what is there is the player's */
static int set_aside(const char *dir)
{
    char old[SETUP_LONG + 16];
    int i;
    for (i = 1; i < 1000; i++) {
        snprintf(old, sizeof old, i == 1 ? "%s.old" : "%s.old-%d", dir, i);
        if (!setup_exists(old))
            return setup_rename(dir, old);
    }
    return 0;
}

/* dir made anew as a copy of from (NULL: empty); 0: it is as it was */
static int bring(const char *from, const char *dir)
{
    char made[SETUP_LONG + 8];
    copying c = { from, made, 1, 0, 0 };
    snprintf(made, sizeof made, "%s.new", dir);
    setup_rmtree(made);
    if (!setup_mkdirs(made))
        return 0;
    if (from)
        setup_each(from, copy_one, &c);
    if (c.ok && (!setup_exists(dir) || set_aside(dir)) && setup_rename(made, dir))
        return 1;
    setup_rmtree(made);
    return 0;
}

/* the best of the saves there are, for a copy that has none: a saved game goes before settings, and of two alike the first */
static int find_saves(const char *noted, char *out, size_t n)
{
    char p[SETUP_LONG];
    int best = worth(noted), i;
    snprintf(out, n, "%s", best ? noted : "");
    for (i = 0; best < 2 && setup_old_saves(i, p, sizeof p); i++)
        if (worth(p) > best) {
            best = worth(p);
            snprintf(out, n, "%s", p);
        }
    if (best < 2 && worth(setup_home()) > best) {
        best = worth(setup_home());
        snprintf(out, n, "%s", setup_home());
    }
    return best > 0;
}

static void look(void)
{
    const char *beside = setup_beside();
    if (s_found)
        return;
    s_found = 1;
    s_writable = beside && setup_can_write(beside);
}

const char *setup_save_dir(void)
{
    char noted[SETUP_LONG], data[SETUP_LONG], away[SETUP_LONG], from[SETUP_LONG], was[SETUP_LONG];
    const char *beside = setup_beside(), *home = setup_home(), *e = getenv("PORT_SAVEDIR");
    int stale;
    if (s_saves[0])
        return s_saves;
    if (e && e[0]) {                        /* (told by hand, as with every game of the engine) */
        snprintf(s_saves, sizeof s_saves, "%s", e);
        s_told = 1;
        return s_saves;
    }
    if (!beside || !home)
        return NULL;                        /* an app's own storage, which is the engine's own choice */
    look();
    setup_noted(noted, data, sizeof noted);
    if (!setup_is_dir(noted))
        noted[0] = 0;
    setup_join(away, sizeof away, home, "saves");
    if (s_writable) {
        setup_join(s_saves, sizeof s_saves, beside, "saves");
        /* played from the system's place since, as this folder could not be written: that is the newer one */
        stale = !strcmp(noted, away) && read_text(home, ORIGIN, was, sizeof was) && !strcmp(was, beside);
        if (setup_is_dir(s_saves) && !setup_can_write(s_saves))
            s_writable = 0;
        else if (setup_is_dir(s_saves) && (!stale || bring(away, s_saves)))
            return s_saves;
        else if (!setup_is_dir(s_saves) && bring(find_saves(noted, from, sizeof from) ? from : NULL, s_saves))
            return s_saves;
        else if (setup_is_dir(s_saves))
            return s_saves;
    }
    /* the system's place: with what this copy has, or the one played last */
    setup_join(s_saves, sizeof s_saves, beside, "saves");
    if (!noted[0] && worth(s_saves))
        snprintf(noted, sizeof noted, "%s", s_saves);
    snprintf(s_saves, sizeof s_saves, "%s", away);
    if (!setup_is_dir(away) || (noted[0] && strcmp(noted, away)))
        if (!bring(find_saves(noted, from, sizeof from) && strcmp(from, away) ? from : NULL, away) && !setup_mkdirs(away)) {
            s_saves[0] = 0;
            return NULL;
        }
    setup_join(was, sizeof was, home, ORIGIN);
    setup_write_file(was, beside, strlen(beside));
    return s_saves;
}

/* ---- the data --------------------------------------------------------------------------------- */
void setup_find(char *data, size_t n)
{
    look();
    setup_join(data, n, s_writable ? setup_beside() : setup_home(), "data");
}

void setup_drop_stand_in(const char *data)
{
    char away[SETUP_LONG], stamp[SETUP_LONG];
    if (!s_writable || !setup_home())
        return;
    setup_join(away, sizeof away, setup_home(), "data");
    setup_join(stamp, sizeof stamp, away, "setup.txt");
    if (strcmp(away, data) && setup_exists(stamp))         /* (the setup's own, which can be made again at any time) */
        setup_rmtree(away);
}
