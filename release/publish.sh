#!/bin/sh
# release/publish.sh: build the downloads (build.sh) and publish them on the repository's Releases page as vVERSION (release/VERSION).
#
# The release is tagged at HEAD as it is when this starts, which must already be on GitHub. Running it again at the same version replaces
# that release's files. It refuses files that are not built from HEAD, an app for the Mac that is not signed and notarized, and Android
# apps that are not signed with the key of the releases.
#
# Usage: release/publish.sh [--dry-run] [--no-build]
#   --dry-run   the notes and the files, nothing published
#   --no-build  publish what is in build/release/dist, which must have been built from HEAD (build.sh writes the commit to dist/REV): for
#               files checked before the release
# It needs the Android key (android_key.sh, once), and Xcode signed in to the team's account, which notarizes the Mac's app.
set -eu
cd "$(dirname "$0")/.."
DRY=0 BUILD=1
for a in "$@"; do
    case $a in
        --dry-run) DRY=1 ;;
        --no-build) BUILD=0 ;;
        *) echo "publish: unknown argument $a" >&2; exit 2 ;;
    esac
done
die() { echo "publish: $1" >&2; exit 1; }
VERSION=$(cat release/VERSION)
TAG=v$VERSION
DIST=build/release/dist
NAME=SecretOfMana-$VERSION
REPO=https://github.com/jeff-strutb/secretofmana
set -- "$DIST/$NAME-macOS.zip" "$DIST/$NAME-Windows.zip" "$DIST/$NAME-Linux-x86_64.tar.gz" "$DIST/$NAME-Linux-arm64.tar.gz" \
    "$DIST/$NAME-iOS.ipa" "$DIST/$NAME-Android-arm64.apk" "$DIST/$NAME-Android-x86_64.apk"

if [ $DRY = 0 ] && [ -n "$(git status --porcelain -- release native)" ]; then
    die "release/ or native/ has uncommitted changes; commit them first"
fi
REV=$(git rev-parse HEAD)          # the commit checked here is the one tagged, whatever lands meanwhile
if [ $DRY = 0 ]; then
    git fetch -q origin
    git merge-base --is-ancestor "$REV" origin/main || die "HEAD is not on origin/main; push it first"
fi
[ $DRY = 1 ] || [ $BUILD = 0 ] || CLEAN=1 NOTARIZE=1 REV=$REV VERSION=$VERSION release/build.sh
if [ $DRY = 0 ]; then
    [ "$(cut -d' ' -f1 $DIST/REV 2>/dev/null)" = "$REV" ] || die "the files in $DIST are not built from HEAD ($REV); build them first"
    [ ! -f $DIST/NOT-READY ] || { echo "publish: not to be published:" >&2; cat $DIST/NOT-READY >&2; exit 1; }
    for f in "$@"; do [ -f "$f" ] || die "there is no $f"; done
    # the files themselves, whatever build.sh has said of them
    W=$(mktemp -d)
    trap 'rm -rf "$W"' EXIT
    ditto -x -k "$DIST/$NAME-macOS.zip" "$W"
    codesign --verify --deep --strict "$W/Secret of Mana.app" || die "the Mac's app is not signed"
    codesign -dvv "$W/Secret of Mana.app" 2>&1 | grep -q '^Authority=Developer ID Application' || die "the Mac's app is not signed with a Developer ID"
    xcrun stapler validate -q "$W/Secret of Mana.app" || die "the Mac's app is not notarized"
    APKSIGNER=${ANDROID_HOME:-$(brew --prefix)/share/android-commandlinetools}/build-tools/35.0.0/apksigner
    for f in "$DIST/$NAME-Android-arm64.apk" "$DIST/$NAME-Android-x86_64.apk"; do
        "$APKSIGNER" verify --print-certs "$f" 2>/dev/null | grep -q 'Signer #1 certificate DN: .*Strut B' || die "$f is not signed with the key of the releases"
    done
fi

NOTES=$(mktemp)
cat > "$NOTES" <<EOF
A native build of **Secret of Mana** (Super NES, 1993), written in C from the decompilation and compiled for your device, with nothing emulated. The game fills a window or a screen of 8:7 or wider, is played with keys, controllers or by touch, by up to three, and has a pause menu with a quick save.

**New in 2.6: Beam Scan is your choice.** The filter now goes through Off, Cathode and Cathode (Beam Scan) in the pause menu. Beam Scan draws the picture from the top down as a television's beam does, which keeps motion sharper, but it flickers on some displays ([#16](https://github.com/jeff-strutb/secretofmana/issues/16)). So the picture is steady unless you pick it, and the filter stays on or off as you had it. Beam Scan needs a display at 120 Hz or more, and the game tells you if yours isn't. Two causes of its flicker on MacBook Pros are fixed too. I haven't seen it on a real 120 Hz display yet, so please say there how it looks. Sprites that were cut off, missing or flickering on some Intel graphics should be whole again. I don't have one here to try it on. The dark grid over ground seen in perspective, on phones with an Adreno 740, should be gone. I haven't tried it on one. \`settings.txt\`, in the folder with your saves, does nothing any more. You can delete it.

**New in 2.5: an even 60 on phones, and a better filter on fast displays.** Phones and tablets show 60 pictures a second, whatever the screen can do, so motion stays smooth. The game takes a lot less of the graphics chip, with the filter on or off. On a computer with a display of 120 Hz or more, the filter draws the picture from the top down as a television's beam does, which keeps motion sharper, and it no longer flashes when a picture comes late. The game checks as it starts whether your computer can do it.

**New in 2.4: a faster filter.** The filter takes much less of the graphics chip, on phones above all, and having the touch controls on the screen no longer slows it. The maps are also drawn in another way on the Pixel 10 and 11, whose graphics driver could lose tiles, show coloured squares or hang. If you still see that on one of them, please open an issue.

**New in 2.3: smoother shading in the filter.** With the filter on, dithered shading now blends all the way: at the edges of a shaded patch, and where one is narrow, the checkerboard used to stay. Writing and thin slanted lines stay as sharp as they were.

**New in 2.2: Linux with an NVIDIA card.** Turning the filter on stopped the game there. That is put right. If the filter was on and the game no longer starts, this version starts again, with your saves and settings as they were.

**New in 2.1: a better filter.** The picture as on a television with a tube, in the pause menu, is sharper and closer to the real thing: small writing is clearer, the gaps between the lines stay in white, bright dots glow, and dithered shadows let the light through as they did on a television. It also takes less of the graphics chip. On Windows, turning it on could stop the game with Direct3D 11; that is put right too.

**The download is the finished game.** There is no Builder any more. The first time you start the game it asks for the ROM of your own cartridge, checks it by MD5 and makes its data from it, which takes a moment. **It asks once:** after that you can archive or remove the ROM, and new versions do not ask for it again. The game's data is copyrighted, so it is not included.

### Download
- **macOS** (12 or later, Apple silicon and Intel): \`$NAME-macOS.zip\`. Unzip it, move Secret of Mana to Applications and open it. It is signed and notarized.
- **Windows** (10 or later, 64-bit): \`$NAME-Windows.zip\`. Unzip all of it and open \`secretofmana.exe\`. It is not signed for now: if SmartScreen stops it, choose More info, then Run anyway.
- **Linux** (Vulkan; GTK 3 for the first launch): \`$NAME-Linux-x86_64.tar.gz\` for PCs and the Steam Deck (glibc 2.31 or later), \`$NAME-Linux-arm64.tar.gz\` for 64-bit ARM (glibc 2.35 or later). Unpack it and open \`secretofmana\`. Add to Applications, at the end of the setup, puts it in your desktop's menu, where Steam's Add a Non-Steam Game finds it. On a Steam Deck, do this in Desktop Mode.
- **Android** (8 or later, with Vulkan): \`$NAME-Android-arm64.apk\` for nearly every phone and tablet, \`$NAME-Android-x86_64.apk\` for a device with an Intel or AMD processor. Copy it and the ROM to the device and open it there.
- **iPhone and iPad** (iOS 15 or later): \`$NAME-iOS.ipa\`. It is unsigned: sign and install it with a tool such as AltStore or Sideloadly and your own Apple ID, and put the ROM in Files. An app signed with a free Apple ID has to be signed again every 7 days, which the tool does; your saves stay as long as you use the same Apple ID and do not delete the app.

### What it needs
| ROM | | MD5 |
|---|---|---|
| Secret of Mana (USA) | needed | \`10a894199a9adc50ff88815fd9853e19\` |
| Seiken Densetsu 2 (Japan) | adds Japanese, and the pictures the US version censored | \`0836745a2275bad48e0f98a7925fe4a2\` |
| Secret of Mana (France) (Rev 1) | adds French | \`5e1602019d4e337b9c6a714a6224ba1d\` |
| Secret of Mana (Germany) | adds German | \`b57303407986c0d28f2d78f931efc59c\` |

Each is a file of 2 MB, .sfc or .smc; one with a copier's header (512 bytes more) is taken as well. A language can be added later: open the pause menu on the title screen and choose Add Language.

### Your saved games
- **Where they are:** in the game's own folder. On Windows and Linux in \`saves\` beside the game, on a Mac in \`Secret of Mana Data\` beside the app, on phones and tablets inside the app. **Deleting that folder, or the app on a phone, deletes them.**
- **Updating on Windows and Linux:** unpack the new version over the old folder. Or unpack it somewhere else and start it once before you delete the old folder, so that it can copy your saves and data.
- **Updating on a Mac:** put the new app in place of the old one.
- The quick save can be loaded only by the version of the game that made it, so save in the game itself before you change to a newer version.

### If you have a game made by the Builder
- **Mac, Windows, Linux:** put the new game where the old one is, the app beside \`secret-of-mana-save\` on a Mac, or unpacked over the old folder on Windows and Linux. The first start copies your saves into the new folder, and leaves the old ones as they were.
- **Android:** a game from the Builder was signed with a key of your own, so this one cannot be installed over it. Uninstall the old one first. **That deletes its saves.** From this version on, updates install over it and keep them.
- **iPhone and iPad:** signed with the same Apple ID and bundle identifier it installs over the old one and keeps the saves.

### Also new since the last Builder (1.5)
- **New Game + by touch**: the shield is beside the stick, so that one thumb blocks while the other strikes, blocking does not tire a hero, and the bosses are softer. The phone knocks when you turn a blow away.
- **A filter**, in the pause menu: the picture as on a television with a tube, with its lines and its glow.
- **The wide view stays on the map**: near an edge it ends where the map does. In flight, no cloud or mountain comes twice.

### What the game has
- **Native, with no emulation**: menus at their full width, no loading, no sprite limit, and the picture fills the window or screen.
- **English, French, German and Japanese in one game**, each in the words of its own cartridge. The pause menu switches between them at any time.
- **New Game +**, beside the game as it was: one curated game with changes to combat, magic, items, balance, comforts, pictures and flight, many of them inspired by the hack [Secret of Mana, Turbo]($REPO/blob/$REV/README.md#credits).
- **Play together over the local network**, two or three machines, each with its own picture: Host in the pause menu, once the party has a second member, and Join Game on the first menu. All need this same version and the same ROMs; the systems can differ ([how it works]($REPO/blob/$REV/docs/som/native/NETWORK.md)).
- **Uncensored**: what the US version removed or softened is back in English. The pictures need the Japanese ROM.
- **Sound effects do not cut into the music**: every effect has voices of its own.
- **Bugs of the original put right** ([the list]($REPO/blob/$REV/docs/som/native/DEPARTURES.md)).
- **Touch controls made for touch**, on a phone or tablet, held on its side: a stick, your weapon, a dash and your companions' faces on a map; rings, files, letters and answers are tapped or dragged themselves.
- **A quick save**, in the pause menu: one save you can make anywhere but on the title, even in a fight or in the middle of a talk.
- **Names can be typed**, on the computer's keyboard or the phone's.

Source: [native/som/]($REPO/tree/$REV/native/som), [release/]($REPO/tree/$REV/release).
EOF

if [ $DRY = 1 ]; then
    cat "$NOTES"
    ls -la "$@" || true
    [ ! -f $DIST/NOT-READY ] || { echo "not to be published yet:"; cat $DIST/NOT-READY; }
    rm -f "$NOTES"
    exit 0
fi
if gh release view "$TAG" >/dev/null 2>&1; then
    # the same version again: its tag moves to the source these files are from
    git tag -f "$TAG" "$REV" >/dev/null
    git push -q -f origin "refs/tags/$TAG"
    gh release upload "$TAG" "$@" --clobber
    gh release edit "$TAG" --notes-file "$NOTES"
else
    gh release create "$TAG" "$@" --target "$REV" --title "Secret of Mana $VERSION" --notes-file "$NOTES"
fi
rm -f "$NOTES"
gh release view "$TAG" --json url -q .url
