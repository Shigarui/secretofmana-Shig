# The downloads

What is on the repository's Releases page: the finished game for each system, with none of the cartridges' data in it. The first time it is
started it asks for the player's own ROM, and makes its data from it. No program is made or changed on the player's machine, and the game
starts no other program.

| download | for |
|---|---|
| `…-macOS.zip` | `Secret of Mana.app`, Apple silicon and Intel, macOS 12 or later; signed with a Developer ID and notarized |
| `…-Windows.zip` | a folder with `secretofmana.exe`, x64, Windows 10 or later; not signed for now |
| `…-Linux-x86_64.tar.gz` | a folder with `secretofmana`, glibc 2.31 or later, and the Steam Deck |
| `…-Linux-arm64.tar.gz` | the same for 64-bit ARM, glibc 2.35 or later |
| `…-iOS.ipa` | iPhone and iPad, iOS 15 or later; unsigned, for the player to sign |
| `…-Android-arm64.apk` | nearly every phone and tablet, Android 8 or later with Vulkan |
| `…-Android-x86_64.apk` | the same for a 64-bit Intel or AMD processor |

## The first launch

1. The ROMs. The MD5 expected of each is shown beside the file's own, and it goes on when the first one is right:

   | File | What it is for | MD5 |
   |---|---|---|
   | Secret of Mana (USA) | needed: the game | `10a894199a9adc50ff88815fd9853e19` |
   | Seiken Densetsu 2 (Japan) | adds Japanese, and the pictures the US version censored | `0836745a2275bad48e0f98a7925fe4a2` |
   | Secret of Mana (France) (Rev 1) | adds French | `5e1602019d4e337b9c6a714a6224ba1d` |
   | Secret of Mana (Germany) | adds German | `b57303407986c0d28f2d78f931efc59c` |

   A copier's header, 512 bytes before a ROM, is left out; a file in another's place and a zip are named as what they are. One that only adds
   to the game and does not match is left out, and its line says so.
2. The data is made, with progress.
3. It says that the ROMs can be archived or removed, and where the saves are. Play starts the game.

Every later start only looks whether the data is there and whole. A new version that wants it in another form makes it again from the ROMs that the
data folder keeps, and asks for nothing. Add Language, in the pause menu on the title screen, has the next start ask for the others.

| | the data | saves and settings |
|---|---|---|
| Windows, Linux | `data` beside the game | `saves` beside the game |
| macOS | `Secret of Mana Data/data` beside the app | `Secret of Mana Data/saves` beside the app |
| iPhone, iPad, Android | in the app's own storage, not in backups | in the app's own storage |

On the Mac they are beside the app and not in it: an update replaces the app with all that is in it, and a file written into it breaks its
signature.

- **A new version** unpacked over the old one, or an app put in place of the old one, finds both where they are. In another place it copies them
  from the copy played last, the first time it starts, if that is still there. Where that is stands in a note, `last-played.txt`, in the
  system's place for the game (`%APPDATA%`, `~/.local/share`, `~/Library/Application Support`), which holds nothing else.
- **Saves of a game that the Builder made** (up to 1.5: `secret-of-mana-save` beside the app on a Mac, `save` in the game's folder on Windows and Linux,
  or the system's place) are copied the first time, and stay there as they are.
- **Deleting the game's folder deletes the saves.**
- Where the game's folder cannot be written, both are in the system's place until it can; then they are brought over.
- The pause menu's quick save goes with the others, but only the version of the game that made it can load it
  ([PAUSE.md](../docs/som/native/PAUSE.md)).

How it works: `../native/som/setup/setup.h`, `setup.c` and `saves.c`; each system's screens are beside them.

## Making them

| path | what |
|---|---|
| `VERSION` | the version of the game, MAJOR.MINOR. It never goes down, or Android refuses the newer app |
| `build.sh` | builds the downloads into `build/release/dist/` |
| `android_key.sh` | makes the key of the Android releases, once |
| `publish.sh` | builds and publishes them as a GitHub release |
| `check_payload.py` | proves that they hold none of the cartridges' data |
| `check_starts.py` | proves that nothing in them can start another program |
| `check_names.py` | proves that they name no folder of the machine they were made on |
| `README.txt` | what is in the Windows and the Linux folder to read |
| `macos/`, `ios/`, `android/`, `linux/` | each system's Info.plist, manifest and icon, and the toolchain for Linux |

```sh
release/build.sh                 # all, from HEAD; or name some: macos windows linux ios android
release/publish.sh --dry-run     # the release notes and the files, nothing published
release/publish.sh               # tag vVERSION at HEAD (already pushed) and publish
```

It runs on a Mac, and builds from a commit (`REV`, default HEAD) of this repository and of nativeshvc, not from the files being worked on (`REV=work` tries
those). The head of `build.sh` says what it needs, your own four ROMs in `references/` among it.

Two things are asked of whoever publishes:
- **Notarization.** Xcode signed in to the team's account (Settings, Accounts), and `NOTARIZE=1`, which `publish.sh` sets by itself. `build.sh`
  sends the app through Xcode, so no password is kept for it.
- **The Android key.** Once: `release/android_key.sh`, which asks for a password, makes `~/som-android.keystore` and keeps the password in the
  keychain. Keep a copy of both somewhere else: an app is updated only by one with the same key. Neither belongs in the repository.
  (Another key: `ANDROID_KEYSTORE`, `ANDROID_KEY_ALIAS`, `ANDROID_KEY_PASS`.)

Without them the files are made all the same, `dist/NOT-READY` says what is missing, and `publish.sh` does not publish them.

The iPhone's app is not signed because a signature for other people's devices is the App Store's to give: a development or ad hoc one names
each device, and at most 100 of a kind in a year.

## Without a hand on it

For tests, by the environment: `SOM_ROMS` names the ROMs beforehand, with `|` between them, and `SOM_GO=1` sets up without a window and goes on to
play. `SOM_HOMEDIR` is a folder in the place of the player's own, for notes, old saves and the system's places. `SOM_SNAPSHOT=DIR` puts a picture of each
page of the setup into DIR and goes on by itself.
