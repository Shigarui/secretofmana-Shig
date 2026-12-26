/*
 * hero_names.h: the heroes' names in the other languages. A name is typed in the letters of one; Japanese has another font and other codes,
 * and only German has Ä, Ö and Ü. The one that was typed is kept beside the one that was made from it, so that turning back gives it again.
 */
#ifndef SOM_HERO_NAMES_H
#define SOM_HERO_NAMES_H

#include "system/language.h"
#include "system/state.h"

enum { NAME_CODES = 12 };

void HeroNamesTurn(Language from, Language to);         /* g.names, once the language has turned */
/* One name: kana by their sound in capitals, six at most; Ä, Ö and Ü as A, O and U where there are none; all else stays what it is. */
void HeroNameTurn(const u8 name[NAME_CODES], u8 to[NAME_CODES], Language from_language, Language to_language);

/* ---- for the saved games ---- */
Language HeroNameTyped(int hero, u8 typed[NAME_CODES]);         /* g.names[hero] as it was typed, and in which language */
void HeroNameTypedSet(int hero, const u8 typed[NAME_CODES], Language in);       /* after g.names has been loaded */

#endif
