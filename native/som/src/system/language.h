/*
 * language.h: the language of the game's texts, which the player changes in the pause menu while the game goes on: English, and those of
 * Japanese, French and German whose cartridges the player has.
 *
 * The rules, the maps, the events and all who live there are the American version's in all of them. The others' texts, letters and screens
 * come from their own cartridges (data/languages.inc says which parts, data/event_texts.inc what is said in the events). The code that sets
 * them out asks `japanese`, as only those letters are of another kind, and `language` for the few places where French or German differ.
 */
#ifndef SOM_SYSTEM_LANGUAGE_H
#define SOM_SYSTEM_LANGUAGE_H

#include "system/types.h"

/* The numbers stand in saved games, in the settings, in game.dat (tools/convert/som_convert.h) and in what a network game sends: they stay. */
typedef enum Language { ENGLISH, JAPANESE, FRENCH, GERMAN, LANGUAGES } Language;

extern Language language;               /* the language of now; it changes at the start of a step and never within one */
extern bool japanese;                   /* whether it is that one */

/* Words of our own, which no cartridge has. Each is written out in its place, so that the compiler sees what the numbers in it are. */
#define SAYS(in_english, in_japanese, in_french, in_german) \
    (language == JAPANESE ? (in_japanese) : language == FRENCH ? (in_french) : language == GERMAN ? (in_german) : (in_english))

/* The Latin fonts hold letters from the code 80 on; from this one on a code stands for two. */
static inline int latin_letters_end(Language l) { return l == FRENCH ? 0xE1 : l == GERMAN ? 0xDB : 0xD3; }

void language_open(Language first);     /* once, with what the player chose last time, after data_load() */
bool language_offered(void);            /* false where game.dat has the English texts alone */
Language language_wanted(void);         /* what the player chose */
void language_want(Language l);         /* one that is not there is English */
Language language_next(void);           /* behind the one that is wanted, of those that are there */

/* In every step, before the game's turn. It turns to the language that is wanted as soon as nothing of the old one is half read; the page of
   a talk that waits for a button is said again. In a network game the host's wish counts for all, as the texts are part of the game. */
void language_update(Language to);
void language_turn(Language to);        /* at once: nothing of the game is on the screen, or it begins anew */
/* While the pause menu holds the game: what is wanted shows in the menu at once. */
void language_show(void);

/* The pause menu's Add Language, on the title screen: the next start asks for the ROMs of the languages that are not there. A release's setup
   (native/som/setup) gives it, where one is missing; NULL: it is not offered. False: the wish could not be written down. */
extern bool (*language_ask_later)(void);

Language language_of_game(void);        /* what the texts of the game that is held are in */
void language_loaded(Language was);     /* a quick save has been loaded, whose texts are in this one */

#endif
