# The native game: building

`native/som` is the game as C on [nativeshvc](https://github.com/jeff-strutb/nativeshvc), whose checkout is expected beside this one.
Run everything from the root of the repository. To play, take a [download](../../../release/README.md) instead: it needs none of this.
**State: one build has all four languages. It is made for macOS, Windows, Linux, iOS and Android; the first three play the same recorded keys with the same sound
and picture.
The game in English has been compared with the original in part; in Japanese its title, prologue and menus have; in French and German nothing has.** What was compared and what is open is in [PLAN.md](PLAN.md),
"State of the testing".

## 1. The game's data, from your own cartridge

The data is copyrighted and never committed. `convert.py` compiles the converter (`native/som/tools/convert`, in C, which a download has inside), checks the ROM's SHA-1 and writes `native/som/assets/game.dat`, which the build puts
beside the program. It holds data only, turned into the form the game uses: no program code, no addresses of the console.

```bash
python3 native/som/tools/convert.py
```

The American cartridge is needed; the Japanese one adds the game's Japanese texts, letters and screens, and the pictures that were censored
([DEPARTURES.md](DEPARTURES.md)). The French and the German one add their texts, letters and screens. Each can be left out: the game is the same but for what it adds, and
with the American one alone the pause menu offers no language.

| Version | File in `references/` | SHA-1 |
|---|---|---|
| Secret of Mana (USA) | `Secret of Mana (USA).sfc` | `8133041a363e3cc68cedef40b49b6d20d03c505d` |
| Seiken Densetsu 2 (Japan) | `Seiken Densetsu 2 (Japan).sfc` | `b78a9a844d165345631cea1b5246c8fcbcdbc162` |
| Secret of Mana (France) (Rev 1) | `Secret of Mana (France) (Rev 1).sfc` | `c1ff73ea67833748dbd4ecd393d3565e3ae1925d` |
| Secret of Mana (Germany) | `Secret of Mana (Germany).sfc` | `ab8a31bfb4cf0ce19b96893a31442ffbfd8d0beb` |

The converter also makes the pictures of a "New Game +" of the first two ([PLUS.md](PLUS.md)); nothing else is needed for them.

Files elsewhere are given as arguments, in any order. `game.dat` is the American cartridge's data, with that of the others and the pictures of the "New Game +" behind it.
Of the French and the German cartridge it has the language alone: the parts that `languages.inc` names, and the events.

What the data of the other languages is used for says `src/data/languages.inc`; the rules, maps, events and enemies are the American version's in all of them. What is said in
an event is in `src/data/event_texts.inc`: which passage of the Japanese, French and German event stands for which of the American one. It is made by
`tools/event_texts.py game.dat` from a file with all four, and needs that only when the converter gives the events another form.

## 2. The game

The engine's own tool configures and builds each platform (`headless`, `macos`, `ios`, `android`, `windows`, `windows-vulkan`, `linux`):

```bash
../nativeshvc/tools/nshvc-build macos native/som
```

The result is in `native/som/build/<platform>`. It reads `game.dat` and asks for nothing. A download's game is built with
`-DSOM_SETUP=<folder>` instead, which adds the first launch (`native/som/setup`) that makes the data from the player's ROMs: `release/build.sh`.

`native/checks` holds the tools that play one script on the port and on the original and take the same pictures of both; the commands are
in `play.h`. They are no part of the game. `native/checks/music.c` is a program of its own, which checks that no effect changes the music; how to build it
is at its top.

The game needs nativeshvc 6.44 or later, for the filter's beam scan ([PAUSE.md](PAUSE.md)). Before that it needed 6.28 for running ahead ([RUNAHEAD.md](RUNAHEAD.md)), 6.28.1 for short taps ([TOUCH.md](TOUCH.md)), 6.29 for names typed on a phone's keyboard, 6.31 for the network ([NETWORK.md](NETWORK.md)), 6.32 for the voices of the effects ([DEPARTURES.md](DEPARTURES.md)), 6.33 for standing still in the background on Android ([PAUSE.md](PAUSE.md)), 6.35 for the knock of a phone ([TOUCH.md](TOUCH.md)) and 6.37 for the filter, 6.37.2 for the letters of the menus seen through it ([PAUSE.md](PAUSE.md)); for the network the build also
needs Python and `dwarfdump` or `llvm-dwarfdump`. The latest it was built with is 6.44.0. It has no code of its own for any platform but the
names linkers give a section's ends (`src/system/kept.c`); hosts and renderers are the engine's.
