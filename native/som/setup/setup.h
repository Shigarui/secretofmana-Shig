/* setup.h: the first launch of a release: the game's data made from the player's own ROMs.
 *
 * A release is the finished game with none of the cartridges' data in it. The first time it is started it asks for the player's ROM of
 * Secret of Mana (USA), and for those of the other languages that the player has, checks each by MD5, and makes its data folder with the
 * converter (tools/convert), in its own process:
 *
 *   game.dat      the data as the game reads it (src/data/data.c), the same bytes on every system
 *   us.bin ...    the ROMs it was made from, one for each language that is there
 *   setup.txt     which those are: written last, so a folder without it is not whole
 *
 * The player's files are not needed after that. Every start compares game.dat with the MD5 of each of its parts, which the release has in it
 * (parts.h, made by release/build.sh). Where it differs, because it is damaged or a later version of the game wants another form, it is made
 * again from the ROMs in the folder, with nothing asked.
 *
 * Where the folder, "data", and the one of the saved games, "saves", are:
 *   Windows, Linux   beside the game
 *   macOS            in "Secret of Mana Data" beside the app (in the app they would break its signature, and go with it at an update)
 *   iOS, Android     the app's own storage; the data is left out of backups
 * Where the game's folder cannot be written they are in the system's place for the game, until it can. A copy of the game in a new place
 * brings over what the copy played last has; where that is stands in a note, last-played.txt, in the system's place.
 *
 * The work is here, in portable C. Each system has the screens (macos.m, ios.m, windows.c, linux.c, java/) and asks for it. Paths are UTF-8.
 *
 * For tests without a hand on it, by the environment:
 *   SOM_HOMEDIR    a folder in the place of the player's own: notes, old saves and the system's places are looked for in it alone
 *   SOM_ROMS       the player's files, with | between them, each known by what is in it
 *   SOM_GO=1       the setup without a window, said on stderr, and then the game
 *   SOM_SNAPSHOT   a folder: each page goes into it as a picture, and on by itself */
#ifndef SOM_SETUP_H
#define SOM_SETUP_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define SETUP_PRODUCT "Secret of Mana"
#define SETUP_ID "secret-of-mana"           /* nshvc_game.id: the engine's name for the system's place */
#define SETUP_LONG 2048                     /* a path */

/* ---- the ROMs ---------------------------------------------------------------------------- */
enum { SETUP_US, SETUP_JP, SETUP_FR, SETUP_DE, SETUP_ROMS };        /* enum SomVersion: the first is needed, each other adds its language */
typedef struct setup_rom { const char *name, *title, *adds, *md5; } setup_rom;
extern const setup_rom setup_roms[SETUP_ROMS];
typedef struct setup_check {
    int  ok;                                /* it is the dump the game is made from */
    char md5[33];                           /* the file's own, as it is */
    char note[256];                         /* what else there is to say */
} setup_check;
int  setup_check_rom(int which, const char *path, setup_check *out);
int  setup_have(int which);                 /* the data folder has it, whole */
#define SETUP_WANTED_MD5 "Expected MD5  "
#define SETUP_ITS_MD5    "Its own MD5   "
/* what stands below the expected MD5, one line or two: name NULL: none chosen; c NULL: the check is under way */
void setup_line(int which, const char *name, const setup_check *c, char *out, size_t n);
int  setup_can_go(int why, const int ok[SETUP_ROMS]);       /* the files that are right are enough to begin */

/* ---- the start --------------------------------------------------------------------------- */
/* before the engine: 1 when the data is there, made now if need be, and handed to the game; 0: the player has left. A start with everything
 * in place shows nothing */
int setup_first_launch(void);

/* why the screens are shown: for the ROMs; for more of them, as the player wished in the pause menu; for data that has to be made again from
 * the ROMs in the folder; or for a copy in a new place, which takes the other's. The last two ask for nothing */
enum { SETUP_ASK, SETUP_ADD, SETUP_UPDATE, SETUP_TAKE, SETUP_READY };
int setup_look(void);                       /* finds the folder: which of them it is now, or that all is there */
typedef void (*setup_progress)(void *ctx, double fraction, const char *status);
/* the work, on a thread of the screens' own with a stack of SETUP_STACK: 1, or 0 with the reason in err and nothing left behind. rom: the
 * files chosen that are right, NULL for the others; what the folder has of those stays in it. It stops early when *cancel is not zero */
int setup_work(int why, const char *const rom[SETUP_ROMS], setup_progress cb, void *ctx, volatile int *cancel, char *err, size_t n);
#define SETUP_STACK (16u << 20)
const char *setup_data_dir(void);
int setup_more_wanted(int forget);          /* the player has chosen Add Language in the pause menu; forget: it has been asked */
const char *setup_save_dir(void);           /* saves.c: the first call finds it, and brings the saves there are; NULL: the engine's own */
void setup_note(void);                      /* saves.c: what was played last is this copy */
int  setup_noted(char *saves, char *data, size_t n);        /* and what it was; 0: nothing is noted */

extern char setup_given[SETUP_ROMS][SETUP_LONG];            /* SOM_ROMS */
int setup_plain(int why);                   /* the work without a window */

/* ---- what the screens say, the same everywhere ---------------------------------------------- */
#define SETUP_ASK_TITLE   "Your copy of the game"
#define SETUP_ASK_TEXT    "The game's data is copyrighted, so it is not included. It is made here, once, from the ROM of your own cartridge " \
                          "(.sfc or .smc). Only the first of these is needed; each of the others adds its language."
#define SETUP_ADD_TITLE   "Add a language"
#define SETUP_ADD_TEXT    "Choose the ROM of each language that you want to add (.sfc or .smc). What is here already stays."
#define SETUP_WORK_TITLE  "Setting up " SETUP_PRODUCT
#define SETUP_AGAIN_TITLE "Updating " SETUP_PRODUCT
#define SETUP_DONE_TITLE  SETUP_PRODUCT " is ready"
#define SETUP_DONE_TEXT   "Your ROM files are no longer needed. You can archive them or remove them from this device."
#define SETUP_DATA_TEXT   "New versions of the game do not need them either. The game's data is in this folder:"
#define SETUP_SAVES_TEXT  "Your saved games and settings are in this one. Deleting the game's folder deletes them:"
#define SETUP_APP_TEXT    "Updates of the app do not need them either. The game's data and your saved games are inside the app: deleting the " \
                          "app deletes them, and you would need the ROM again."
#define SETUP_MORE_TEXT   "To add a language later, open the pause menu on the title screen and choose Add Language."
#define SETUP_KEYS_TEXT   "The arrow keys move, Z attacks, X runs, A opens the ring menu, S an ally's, Shift changes the hero and Return is " \
                          "Start; a controller works as it is plugged in. Escape, or a controller's menu button, opens the pause menu, " \
                          "where every key and button can be changed."
#define SETUP_FAIL_TITLE  "The setup did not finish"

/* ---- supplied by each system ---------------------------------------------------------------- */
/* shows the screens and does the work, on the thread that keeps the windows: 1 to play, 0 when the player has left */
int host_setup(int why);
/* the folder that holds data/ and saves/ when it can be written; NULL: an app's own storage has them */
const char *setup_beside(void);
/* the system's place for the game: the note, and for want of a better one the rest */
const char *setup_home(void);
/* the folders in which earlier versions of the game kept saves, besides the system's: 0 after the last */
int setup_old_saves(int i, char *out, size_t n);
void setup_use_saves(const char *dir);      /* the engine's save folder is this one: before nshvc_run */

/* ---- files (files.c), on every system --------------------------------------------------------- */
#ifdef _WIN32
#define SETUP_SEP '\\'
#else
#define SETUP_SEP '/'
#endif
FILE    *setup_fopen(const char *path, const char *mode);
uint64_t setup_file_size(const char *path);             /* 0 when there is none */
int64_t  setup_file_time(const char *path);             /* when it was written last, to compare; 0: there is none */
int      setup_is_dir(const char *path);
int      setup_exists(const char *path);
int      setup_mkdirs(const char *path);                /* with those above it; 1 when it is there */
int      setup_can_write(const char *dir);              /* a file can be made in it; made itself when it is not there */
int      setup_rmtree(const char *path);                /* with all in it; 1 when it is gone */
int      setup_rename(const char *from, const char *to);
int      setup_write_file(const char *path, const void *p, size_t n);
void    *setup_read_file(const char *path, size_t *n);  /* malloc'd; NULL when it cannot be read */
/* every name in a folder, but . and .. */
void     setup_each(const char *dir, void (*fn)(void *ctx, const char *name), void *ctx);
void     setup_join(char *out, size_t n, const char *a, const char *b);
void     setup_dirname(char *out, size_t n, const char *path);
void     setup_error(char *err, size_t n, const char *fmt, ...);

typedef struct setup_md5 { uint32_t a, b, c, d; uint64_t len; uint8_t buf[64]; } setup_md5;      /* md5.c */
void setup_md5_init(setup_md5 *m);
void setup_md5_update(setup_md5 *m, const void *p, size_t n);
void setup_md5_final(setup_md5 *m, uint8_t out[16]);
void setup_md5_hex(const uint8_t d[16], char out[33]);
#endif
