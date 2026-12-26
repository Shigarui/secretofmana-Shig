#!/bin/sh
# builder/release.sh: build Secret of Mana Builder for macOS, Windows and Linux and publish the
# four files on the repository's GitHub Releases page as vVERSION (builder/VERSION).
#
# The release is tagged at HEAD as it is when this starts, which must already be on GitHub.
# Run again at the same version it replaces the files of that release.
#
# Usage: builder/release.sh [--dry-run]     (the files and the notes, nothing published)
set -eu
cd "$(dirname "$0")/.."
DRY=0
[ "${1:-}" != --dry-run ] || DRY=1
VERSION=$(cat builder/VERSION)
TAG=v$VERSION
D=build/builder/dist/SecretOfManaBuilder-$VERSION
REPO=https://github.com/jeff-strutb/secretofmana

if [ -n "$(git status --porcelain -- builder)" ]; then
    echo "release: builder/ has uncommitted changes; commit them first" >&2
    exit 1
fi
git fetch -q origin
REV=$(git rev-parse HEAD)               # the commit checked here is the one built and tagged, whatever lands meanwhile
if [ $DRY = 0 ] && ! git merge-base --is-ancestor "$REV" origin/main; then
    echo "release: HEAD is not on origin/main; push it first" >&2
    exit 1
fi
REV=$REV VERSION=$VERSION builder/build.sh

NOTES=build/builder/notes.md
cat > $NOTES <<EOF
Secret of Mana Builder makes a native build of Secret of Mana (Super NES, 1993) from your own copy of it.

The game fills a window or a screen of 8:7 or wider, is played with keys, controllers or by touch, by up to three, and has a pause menu with a quick save, where every player's keys and buttons can be changed.

### New since 1.2
- **Android on x86-64**: every Builder now offers a second Android game, for devices with an Intel or AMD processor. It has not been run on one yet: tell us how it does on yours. Phones and most tablets have an ARM processor and take the other one, as before.
- **Linux on ARM**: a second AppImage, for computers and handhelds with a 64-bit ARM processor. Either Linux Builder builds the game for both processors. It has not been run on an ARM computer yet: tell us how it does on yours.
- **French and German**, each from its own cartridge and word for word as it is there. Give the Builder the French or the German ROM as well; both can be left out. The pause menu, the help for touch and what New Game + adds are our own translation: tell us if something reads badly. Since 1.4 the opening turns to them too, as soon as you choose them.
- **Uncensored, in both games**: what the US version removed or softened is back in English, among it Death Machine's chainsaw, the six-pointed star and the Holy Sword's name. The pictures need the Japanese ROM.
- **Wide windows filled**: at 16:9, 21:9 and 32:9 no screen is cut off, stands in black or shows the same thing twice. The world map, the title, the prologue, the flight and "The End" fill the view.
- **Crystal orbs react to spells again**, in the Dwarf Village and elsewhere. Found and fixed by zap0xfce2.
- **No purple map** after you quit to the title and go back into the game.
- **The game stands still while an Android device sleeps** or another app is in front, and the pause menu is open when you are back. A network game goes on, so that nobody waits.
- **New Game +**: you can buy as many of a piece of armour as heroes in your party can wear it, and bosses stay in sight at a map's edge.
- **The GameSir T3 XS** is known over Bluetooth on Linux. We don't have one to try it with.
- **The Linux Builder's page scrolls** where the screen is low, a Steam Deck's for example, and its buttons stay in sight.

### What the game has
- **Native, with no emulation**: menus at their full width, no loading, no sprite limit, and the picture fills a window or screen of 8:7 or wider. Phones and tablets are held on their side.
- **English, French, German and Japanese in one game**, each in the words of its own cartridge. Give the Builder the ROMs of the languages you want besides the American one, and the pause menu switches between them at any time.
- **New Game +**, beside the game as it was: one curated game with changes to combat, magic, items, balance, comforts, pictures and flight, many of them inspired by the hack [Secret of Mana, Turbo](${REPO}/blob/$REV/README.md#credits), by keys, controller or touch.
- **Play together over the local network**, two or three machines, each with its own picture: Host in the pause menu, once the party has a second member, and Join Game on the first menu. All need the same version of the game, built from the same ROMs; the systems can differ ([how it works](${REPO}/blob/$REV/docs/som/native/NETWORK.md)).
- **Maps go on past their edges** in wide windows, made of their own ground, woods and rivers.
- **Sound effects do not cut into the music**: every effect has voices of its own.
- **Bugs of the original put right**, in both games ([the list](${REPO}/blob/$REV/docs/som/native/DEPARTURES.md)).
- **Touch controls made for touch**, on a phone or tablet. On a map there are a stick, your weapon, a dash and your companions' faces; you tap the people you talk to. Rings, files, letters, gauges and answers are tapped or dragged themselves.
- **A quick save**, in the pause menu: one save you can make anywhere but on the title, even in a fight or in the middle of a talk. Only the version of the game that made it can load it, so save in the game itself before you change to a newer version.
- **Names can be typed**, on the computer's keyboard or the phone's.

If you have a build from an earlier Builder, build again into the same place. Your saved games stay; on Android, for as long as the Builder still has the key it made. The Japanese game of an earlier Builder was a game of its own: this one does not replace it, and does not read its saves.

| The Builder on | builds for |
|---|---|
| macOS | the Mac, the iPhone and iPad, Android on ARM or x86-64 |
| Windows | Windows, Android on ARM or x86-64 |
| Linux, x86-64 or ARM | Linux on either processor, Android on ARM or x86-64 |

The game's data is copyrighted, so the Builder does not include it: you provide a ROM of your cartridge, the Builder checks it by MD5, converts the data the game needs from it, and makes a game that runs on its own. Nothing you provide is needed once the build is done. The game is written in C from the decompilation and compiled natively, with no emulation: [what is better than on the console, and what is not done yet](${REPO}#the-native-game-secret-of-mana-remastered).

### Download
- **macOS** (12 or later, Apple silicon and Intel): \`SecretOfManaBuilder-$VERSION-macOS.zip\`. Unzip and open Secret of Mana Builder. It is not notarized: if macOS refuses to open it, allow it in System Settings, Privacy & Security.
- **Windows** (10 or later, 64-bit): \`SecretOfManaBuilder-$VERSION-Windows.zip\`. Unzip all of it and run \`SecretOfManaBuilder.exe\` from the unzipped folder (the \`game\` folder beside it holds the game's code). It is not signed: if SmartScreen stops it, choose More info, then Run anyway.
- **Linux** (GTK 3; the game needs a Vulkan driver): \`SecretOfManaBuilder-$VERSION-Linux-x86_64.AppImage\` for PCs and the Steam Deck (glibc 2.31 or later), \`SecretOfManaBuilder-$VERSION-Linux-arm64.AppImage\` for 64-bit ARM (glibc 2.35 or later). Make it executable (\`chmod +x\`) and run it. On a Steam Deck, do this in Desktop Mode. If your system has no FUSE, run it with \`--appimage-extract-and-run\`.

### What it needs
| File | | MD5 |
|---|---|---|
| Secret of Mana (USA), ROM of 2 MB | needed | \`10a894199a9adc50ff88815fd9853e19\` |
| Seiken Densetsu 2 (Japan), ROM of 2 MB | adds Japanese, and the pictures the US version censored | \`0836745a2275bad48e0f98a7925fe4a2\` |
| Secret of Mana (France) (Rev 1), ROM of 2 MB | adds French | \`5e1602019d4e337b9c6a714a6224ba1d\` |
| Secret of Mana (Germany), ROM of 2 MB | adds German | \`b57303407986c0d28f2d78f931efc59c\` |

A ROM with a copier's header (512 bytes more) is taken as well.

### Your saved games
On a computer they are beside the game: on a Mac in the folder \`secret-of-mana-save\` next to the app, on Windows and Linux in \`save\` in the game's folder. Building again into the same place keeps them.

### Installing on a phone or tablet
- **iPhone and iPad** (iOS 15 or later): where your Mac has Xcode signing, the .ipa is signed with it, ready to install from Xcode (Devices and Simulators) or Apple Configurator. Otherwise it is unsigned, for you to sign and install with a tool such as AltStore or Sideloadly.
- **Android** (8 or later, with Vulkan): choose Android (ARM) for almost every phone and tablet, Android (x86-64) for a device with an Intel or AMD processor. Copy the .apk to the phone or tablet and open it there. It is signed with a key of your own that the Builder makes and keeps; the last page says where. Keep that file: a newer build installs over this one, and your saves stay, only with the same key.

Source: [builder/](${REPO}/tree/$REV/builder), [native/som/](${REPO}/tree/$REV/native/som).
EOF
if [ $DRY = 1 ]; then
    cat $NOTES
    ls -l "$D"-*
    exit 0
fi
set -- "$D-macOS.zip" "$D-Windows.zip" "$D-Linux-x86_64.AppImage" "$D-Linux-arm64.AppImage"
if gh release view "$TAG" >/dev/null 2>&1; then
    # the same version again: its tag moves to the source these files are from
    git tag -f "$TAG" "$REV" >/dev/null
    git push -q -f origin "refs/tags/$TAG"
    gh release upload "$TAG" "$@" --clobber
    gh release edit "$TAG" --notes-file $NOTES
else
    gh release create "$TAG" "$@" --target "$REV" --title "Secret of Mana Builder $VERSION" --notes-file $NOTES
fi
gh release view "$TAG" --json url -q .url
