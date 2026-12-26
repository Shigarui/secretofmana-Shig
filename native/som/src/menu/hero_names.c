/* hero_names.c: see hero_names.h. */
#include "menu/hero_names.h"

#include <string.h>

typedef struct Typed {
    u8 name[NAME_CODES];                /* as it stood in g.names when it was made of the typed one: another name since then has been typed itself */
    u8 typed[NAME_CODES];
    u8 in;                              /* the Language it was typed in */
} Typed;
static KEEP Typed names[HEROES];

enum { NAME_LETTERS = 6, FIRST_CODE = 0x80, PAGE_1 = 0x60, PAGE_LETTERS = 128 };
enum { LATIN_CAPITAL_A = 0x9B, LATIN_DIGIT_0 = 0xB5 };                          /* the same codes in all Latin fonts */
enum { UMLAUT_A = 0xD8, UMLAUT_O, UMLAUT_U };                                   /* the German font's own */
enum { HIRAGANA = 10, KATAKANA = 138, KANA = 80, CAPITAL_A = 90, DIGIT_0 = 128 }; /* places in the Japanese font */

/* The sounds of the kana in the order both alphabets have in the font. A small one changes the vowel of the letter before it: the small
   ya, yu and yo, marked with a -, take an i away and the small vowels, marked with a ', any vowel. */
static const char sounds[KANA][5] = {
    "A", "I", "U", "E", "O", "KA", "KI", "KU", "KE", "KO", "SA", "SHI", "SU", "SE", "SO", "TA", "CHI", "TSU", "TE", "TO",
    "NA", "NI", "NU", "NE", "NO", "HA", "HI", "FU", "HE", "HO", "MA", "MI", "MU", "ME", "MO", "YA", "YU", "YO",
    "RA", "RI", "RU", "RE", "RO", "WA", "N", "O", "", "-YA", "-YU", "-YO", "'A", "'I", "'U", "'E", "'O",
    "GA", "GI", "GU", "GE", "GO", "ZA", "JI", "ZU", "ZE", "ZO", "DA", "JI", "ZU", "DE", "DO", "BA", "BI", "BU", "BE", "BO",
    "PA", "PI", "PU", "PE", "PO"
};

/* The names the heroes have in the books, whose spelling does not follow the kana. */
static const struct { u8 kana[5], letters[NAME_LETTERS + 1]; } known[] = {
    { { 38, 44, 68, 51 }, "RANDI" },    /* ra n de (i) */
    { { 77, 39, 32 }, "PRIMM" },        /* pu ri mu */
    { { 79, 79, 1 }, "POPOIE" }         /* po po i */
};

static bool is_vowel(char letter) { return letter == 'A' || letter == 'I' || letter == 'U' || letter == 'E' || letter == 'O'; }

/* The letters of a Japanese name as places in the font. */
static int read_places(const u8 from[NAME_CODES], int places[NAME_CODES])
{
    int count = 0;

    for (int i = 0; i < NAME_CODES && from[i] != 0; i++) {
        if (from[i] >= FIRST_CODE)
            places[count++] = from[i] - FIRST_CODE;
        else if (from[i] == PAGE_1 && i + 1 < NAME_CODES)
            places[count++] = PAGE_LETTERS + (from[++i] - FIRST_CODE);
    }
    return count;
}

/* The place of a kana among the sounds, whichever alphabet it is of; -1: it is none. */
static int kana_of(int place)
{
    if (place >= HIRAGANA && place < HIRAGANA + KANA)
        return place - HIRAGANA;
    if (place >= KATAKANA && place < KATAKANA + KANA)
        return place - KATAKANA;
    return -1;
}

static void to_letters(const u8 from[NAME_CODES], u8 to[NAME_CODES])
{
    int places[NAME_CODES], count = read_places(from, places), length = 0;
    char letters[NAME_CODES * 4];

    for (int n = 0; n < COUNT(known); n++) {
        int same = 0;

        while (same < count && same < COUNT(known[n].kana) && kana_of(places[same]) == known[n].kana[same])
            same++;
        if (same == count && count >= 3 && (count == COUNT(known[n].kana) || known[n].kana[count] == 0)) {
            for (int i = 0; i < NAME_LETTERS && known[n].letters[i] != 0; i++)
                to[i] = (u8)(LATIN_CAPITAL_A + known[n].letters[i] - 'A');
            return;
        }
    }
    for (int i = 0; i < count; i++) {
        int kana = kana_of(places[i]);

        if (places[i] >= CAPITAL_A && places[i] < CAPITAL_A + 26) {
            letters[length++] = (char)('A' + places[i] - CAPITAL_A);
        } else if (places[i] >= DIGIT_0 && places[i] < DIGIT_0 + 10) {
            letters[length++] = (char)('0' + places[i] - DIGIT_0);
        } else if (kana >= 0) {
            const char *sound = sounds[kana];

            if ((*sound == '-' && length > 0 && letters[length - 1] == 'I')
                || (*sound == '\'' && length > 0 && is_vowel(letters[length - 1])))
                length--;
            if (*sound == '-' || *sound == '\'')
                sound++;
            while (*sound != 0)
                letters[length++] = *sound++;
        }
    }
    if (length == 0)
        letters[length++] = 'X';        /* signs alone: a hero has some name */
    for (int i = 0; i < length && i < NAME_LETTERS; i++)
        to[i] = (u8)(letters[i] <= '9' ? LATIN_DIGIT_0 + letters[i] - '0' : LATIN_CAPITAL_A + letters[i] - 'A');
}

static void to_kana(const u8 from[NAME_CODES], u8 to[NAME_CODES])
{
    for (int n = 0; n < COUNT(known); n++) {
        int i = 0, length = 0;

        while (i < NAME_LETTERS && known[n].letters[i] != 0 && from[i] == LATIN_CAPITAL_A + known[n].letters[i] - 'A')
            i++;
        if ((i < NAME_LETTERS && known[n].letters[i] != 0) || from[i] != 0)
            continue;
        for (i = 0; i < COUNT(known[n].kana) && known[n].kana[i] != 0; i++) {
            to[length++] = PAGE_1;
            to[length++] = (u8)(FIRST_CODE + KATAKANA - PAGE_LETTERS + known[n].kana[i]);
        }
        return;
    }
    for (int i = 0; i < NAME_LETTERS && from[i] >= LATIN_CAPITAL_A && from[i] < LATIN_CAPITAL_A + 26; i++)
        to[i] = (u8)(FIRST_CODE + CAPITAL_A + from[i] - LATIN_CAPITAL_A);
}

/* For the fonts without the German capitals. */
static void to_plain(const u8 from[NAME_CODES], u8 to[NAME_CODES])
{
    for (int i = 0; i < NAME_CODES && from[i] != 0; i++)
        to[i] = (u8)(from[i] == UMLAUT_A ? LATIN_CAPITAL_A : from[i] == UMLAUT_O ? LATIN_CAPITAL_A + 'O' - 'A'
                     : from[i] == UMLAUT_U ? LATIN_CAPITAL_A + 'U' - 'A' : from[i]);
}

static bool is_name(const u8 name[NAME_CODES]) { return name[0] != 0 && name[0] != 0xFF; }

void HeroNameTurn(const u8 name[NAME_CODES], u8 to[NAME_CODES], Language from_language, Language to_language)
{
    u8 from[NAME_CODES], turned[NAME_CODES] = { 0 };

    memcpy(from, name, sizeof from);
    if (!is_name(from) || from_language == to_language) {       /* nobody has named him yet, or it is right as it is */
        memcpy(turned, from, sizeof turned);
    } else if (from_language == JAPANESE) {
        to_letters(from, turned);
    } else {
        to_plain(from, turned);
        if (to_language == JAPANESE) {
            memcpy(from, turned, sizeof from);
            memset(turned, 0, sizeof turned);
            to_kana(from, turned);
        }
    }
    memcpy(to, turned, sizeof turned);
}

/* Asked between two steps too, so it changes nothing of the game. */
static Typed typed_now(int hero, Language now)
{
    Typed typed = names[hero];

    if (memcmp(typed.name, g.names[hero], NAME_CODES) != 0) {
        memcpy(typed.name, g.names[hero], NAME_CODES);
        memcpy(typed.typed, g.names[hero], NAME_CODES);
        typed.in = (u8)now;
    }
    return typed;
}

void HeroNamesTurn(Language from, Language to)
{
    for (int hero = 0; hero < HEROES; hero++) {
        names[hero] = typed_now(hero, from);
        HeroNameTurn(names[hero].typed, g.names[hero], names[hero].in, to);
        memcpy(names[hero].name, g.names[hero], NAME_CODES);
    }
}

Language HeroNameTyped(int hero, u8 typed[NAME_CODES])
{
    const Typed now = typed_now(hero, language_of_game());

    memcpy(typed, now.typed, NAME_CODES);
    return now.in;
}

void HeroNameTypedSet(int hero, const u8 typed[NAME_CODES], Language in)
{
    memcpy(names[hero].name, g.names[hero], NAME_CODES);
    memcpy(names[hero].typed, typed, NAME_CODES);
    names[hero].in = (u8)in;
}
