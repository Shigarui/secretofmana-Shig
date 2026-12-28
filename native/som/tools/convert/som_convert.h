/* som_convert.h: the game's data, game.dat, from the cartridge's ROM. The converter as the first launch (setup/) and tools/convert.py call it. */
#ifndef SOM_CONVERT_CALL_H
#define SOM_CONVERT_CALL_H

#include <stddef.h>
#include <stdint.h>

enum { SOM_ROM_BYTES = 0x200000 };
typedef enum SomVersion { SOM_US, SOM_JP, SOM_FR, SOM_DE, SOM_VERSIONS } SomVersion;     /* the numbers in the files, and of enum Language */

/* `rom`: the 2 MB of the pinned dump: Secret of Mana (USA), Seiken Densetsu 2 (Japan), Secret of Mana (France) (Rev 1) or (Germany).
   Gives game.dat, to be freed by the caller, or NULL and the reason in `why`. That of the last two has the language alone: the
   parts src/data/languages.inc names, and the events. `note` (may be NULL) hears of bytes that no format reads. One at a time: the converter
   keeps its state in static memory. */
uint8_t *som_convert(const uint8_t *rom, SomVersion version, size_t *count, char *why, size_t room, void (*note)(const char *text));

/* The pictures of the "New Game +", made of the game's own, as they lie behind the versions in game.dat (art.c). `american`: what
   som_convert made of that cartridge, and its size; `japanese`: the same of the other one, or NULL. */
uint8_t *som_art(const uint8_t *american, size_t size, const uint8_t *japanese, size_t *count, char *why, size_t room);

#endif
