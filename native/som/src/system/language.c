/* language.c: see language.h. */
#include "system/language.h"

#include "data/data.h"
#include "engine/events.h"
#include "menu/battle_messages.h"
#include "menu/hero_names.h"
#include "menu/ring_menu.h"
#include "menu/text.h"
#include "system/kept.h"

Language language;
bool japanese;
bool (*language_ask_later)(void);

static Language wanted;                 /* what the player chose */
static KEEP Language games;             /* what the running game's texts are in: behind an open pause menu `language` runs ahead of it */

static Language there(Language l) { return (unsigned)l < LANGUAGES && data_has(l) ? l : ENGLISH; }

static void speak(Language l)
{
    if (language == l)
        return;
    language = l;
    japanese = l == JAPANESE;
    data_use_language(l);
}

void language_open(Language first)
{
    wanted = games = there(first);
    speak(wanted);
}

bool language_offered(void) { return language_next() != wanted; }
Language language_wanted(void) { return wanted; }
void language_want(Language l) { wanted = there(l); }
Language language_of_game(void) { return games; }

/* In the order in which the menu goes through them. */
Language language_next(void)
{
    static const Language behind[LANGUAGES] = { [ENGLISH] = FRENCH, [FRENCH] = GERMAN, [GERMAN] = JAPANESE, [JAPANESE] = ENGLISH };
    Language next = behind[wanted];

    while (!data_has(next))             /* English always is */
        next = behind[next];
    return next;
}

void language_turn(Language to)
{
    const Language from = games;

    if (from != to) {
        games = to;
        speak(to);
        HeroNamesTurn(from, to);
    }
}

void language_update(Language to)
{
    to = there(to);
    speak(games);
    if (games == to || RingIsOpen() || !TextQueueEmpty() || !TextCanTurnLanguage() || !EventCanTurnLanguage(to))
        return;
    EventTurnLanguage(to);
    TextTurnLanguage();
    language_turn(to);
}

void language_show(void) { speak(wanted); }

void language_loaded(Language was)
{
    games = there(was);
    speak(games);
}
