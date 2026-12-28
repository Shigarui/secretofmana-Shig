#!/bin/sh
# release/build.sh: build the downloads: the finished game for each system, with none of the cartridges' data in it. The player's ROMs are
# asked for on the first launch (native/som/setup). Runs on a Mac.
#
#   release/build.sh [macos] [windows] [linux] [ios] [android]      (none named: all)
#
#   build/release/dist/
#     SecretOfMana-VERSION-macOS.zip             Secret of Mana.app, universal, signed and notarized
#     SecretOfMana-VERSION-Windows.zip           a folder with secretofmana.exe, x64
#     SecretOfMana-VERSION-Linux-x86_64.tar.gz   a folder with secretofmana
#     SecretOfMana-VERSION-Linux-arm64.tar.gz
#     SecretOfMana-VERSION-iOS.ipa               for iPhone and iPad, unsigned: the player signs it
#     SecretOfMana-VERSION-Android-arm64.apk     signed with the key given
#     SecretOfMana-VERSION-Android-x86_64.apk
#     REV                                        the commits they are all from, this repository's and nativeshvc's (empty: not all, or not
#                                                from one)
#     NOT-READY                                  why they are not to be published; not there when they are
#
# It is built from a commit laid out in build/release/tree, never from the files being worked on: what is released is what is committed.
# Every download is looked through: check_payload.py finds none of the cartridges' data in it, and check_starts.py nothing that starts
# another program. One that fails goes nowhere.
#
#   env: REV        the commit (default HEAD); "work": the files being worked on, to try them
#        NSHVC, NSHVC_REV   nativeshvc's checkout (default ../nativeshvc) and commit (default its HEAD)
#        VERSION    default: the commit's release/VERSION
#        CLEAN=1    compile everything again, not only what changed since the last run
#        SOM_ROM_US, SOM_ROM_JP, SOM_ROM_FR, SOM_ROM_DE   your ROMs (default in references/): to learn the MD5 of each part of the data,
#                   and for check_payload.py
#        MAC_IDENTITY     what signs the Mac's app (default: the Developer ID Application certificate, by its fingerprint); "-": nothing
#                         but the machine's own mark
#        NOTARIZE=1       the Mac's app is notarized, sent to Apple with the account Xcode is signed in to (Xcode, Settings, Accounts);
#                         without it it is not, and macOS stops the player
#        ANDROID_KEYSTORE, ANDROID_KEY_ALIAS, ANDROID_KEY_PASS   the key of the Android releases. Always the same one: an app is updated
#                         only by one with the same key. Default: the one release/android_key.sh made, its password from the keychain;
#                         without that a test key is used
#        TOOLCHAINS       a folder with linux/sysroot (the Steam Runtime 3's); ARM_SYSROOT: Ubuntu 22.04's for ARM
#        ANDROID_HOME, ANDROID_NDK_HOME
#
# Needs Xcode with the iOS SDK, CMake, ninja, glslangValidator and spirv-cross, mingw-w64, pkg-config, LLVM's ld.lld, the two sysroots, the
# Android SDK (platforms;android-35, build-tools;35.0.0) and NDK, and a JDK.
set -eu
WANT=" $* "
[ $# -gt 0 ] || WANT=" macos windows linux ios android "
for a in "$@"; do
    case $a in macos|windows|linux|ios|android) ;; *) echo "build.sh: macos, windows, linux, ios or android (got $a)" >&2; exit 2;; esac
done
want() { case $WANT in *" $1 "*) return 0;; *) return 1;; esac; }
die() { echo "build.sh: $1" >&2; exit 1; }
cd "$(dirname "$0")/.."
ROOT=$PWD
TITLE="Secret of Mana"
EXE=secretofmana
ID=com.strutb.secretofmana
B=$ROOT/build/release
DIST=$B/dist
T=$B/tree                               # this repository's commit
E=$B/engine                             # nativeshvc's
P=$B/packed                             # what goes into the downloads, in the open
OUT=$B/out                              # the downloads, until they are looked through
LOG=$B/log
NSHVC=$(cd "${NSHVC:-../nativeshvc}" && pwd)
TOOLCHAINS=${TOOLCHAINS:-$(cd .. && pwd)/brally/tools/toolchains}
ARM_SYSROOT=${ARM_SYSROOT:-$HOME/jammy-sysroot-arm64}
LLD=$(command -v ld.lld || echo /opt/homebrew/opt/lld/bin/ld.lld)
MAC_IDENTITY=${MAC_IDENTITY:-E9985B2397FCF7554ACB8A8EC73B3F4F292C92B1}      # Developer ID Application: Strut B, LLC
ROM_US=${SOM_ROM_US:-$ROOT/references/Secret of Mana (USA).sfc}
ROM_JP=${SOM_ROM_JP:-$ROOT/references/Seiken Densetsu 2 (Japan).sfc}
ROM_FR=${SOM_ROM_FR:-$ROOT/references/Secret of Mana (France) (Rev 1).sfc}
ROM_DE=${SOM_ROM_DE:-$ROOT/references/Secret of Mana (Germany).sfc}
for f in "$ROM_US" "$ROM_JP" "$ROM_FR" "$ROM_DE"; do [ -f "$f" ] || die "there is no $f"; done
if command -v brew >/dev/null; then
    : "${ANDROID_HOME:=$(brew --prefix)/share/android-commandlinetools}"
    : "${ANDROID_NDK_HOME:=$(brew --prefix)/share/android-ndk}"
fi
export ANDROID_HOME ANDROID_NDK_HOME
LLVM=$(ls -d "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*/bin | head -1)    # its tools read any system's files
KEYSTORE=${ANDROID_KEYSTORE:-$HOME/som-android.keystore}
if [ -f "$KEYSTORE" ]; then
    ANDROID_KEY_ALIAS=${ANDROID_KEY_ALIAS:-release}
    ANDROID_KEY_PASS=${ANDROID_KEY_PASS:-$(security find-generic-password -a release -s "${ANDROID_KEY_ITEM:-som-android-key}" -w)}
    export ANDROID_KEY_PASS
elif [ -n "${ANDROID_KEYSTORE:-}" ]; then
    die "there is no $ANDROID_KEYSTORE"
else
    KEYSTORE=
fi

clear_out() { for n in "$@"; do rm -rf "${B:?}/${n:?}"; done; }        # folders of build/release that hold nothing but what is made here

# ---- the source ------------------------------------------------------------------------------------------------------------------------
[ -z "${CLEAN:-}" ] || clear_out game tree engine gen
clear_out new out log failed
mkdir -p "$DIST" "$OUT" "$LOG"
settle() {                              # new/ into a folder: only what differs is written, so the rest is not compiled again
    mkdir -p "$1"
    rsync -rlp --checksum --delete "$B/new/" "$1/"
    clear_out new
}
NSHVC_REV=$(git -C "$NSHVC" rev-parse --verify "${NSHVC_REV:-HEAD}^{commit}")
mkdir -p "$B/new"
if [ "${REV:-}" = work ]; then
    git ls-files -co --exclude-standard | while IFS= read -r f; do [ ! -f "$f" ] || printf '%s\n' "$f"; done > "$B/files.txt"
    rsync -lp --files-from="$B/files.txt" "$ROOT/" "$B/new/"
    rm "$B/files.txt"
else
    REV=$(git rev-parse --verify "${REV:-HEAD}^{commit}")
    git archive "$REV" | tar -x -C "$B/new"
fi
settle "$T"
mkdir -p "$B/new"
git -C "$NSHVC" archive "$NSHVC_REV" | tar -x -C "$B/new"
settle "$E"
mkdir -p "$T/native/som/assets"         # (where a developer's build has the data)
[ -z "$(ls "$T/native/som/assets")" ] || die "native/som/assets holds files at $REV"
S=$T/release

VERSION=${VERSION:-$(cat "$S/VERSION")}
case $VERSION in
    *[!0-9.]*|*.*.*|.*|*.) die "VERSION is MAJOR.MINOR (got $VERSION)";;
    *.*) ;;
    *) die "VERSION is MAJOR.MINOR (got $VERSION)";;
esac
MAJOR=${VERSION%%.*}
MINOR=$(echo "${VERSION#*.}" | sed 's/^0*\([0-9]\)/\1/')
VERSION_CODE=$((MAJOR * 1000 + MINOR))
NAME=SecretOfMana-$VERSION
echo "$TITLE $VERSION, from $REV, nativeshvc $NSHVC_REV"

# ---- the converter's lists, and what it makes of each ROM: the first launch compares its own work with that ------------------------------
V=$T/native/som/tools/convert
G=$B/gen                                # what is compiled into every system's game
K=$B/data                               # what is not
mkdir -p "$G" "$K"
keep() { if cmp -s "$1" "$2"; then rm "$1"; else mv "$1" "$2"; fi; }      # (what is the same is not compiled again)
python3 "$T/native/som/tools/lists.py" "$K/lists.c"
clang -O2 -Wall -Wextra -I"$V" "$V"/*.c "$K/lists.c" -o "$K/convert"
"$K/convert" us "$ROM_US" "$K/us.dat" >/dev/null
"$K/convert" jp "$ROM_JP" "$K/jp.dat" >/dev/null
"$K/convert" fr "$ROM_FR" "$K/fr.dat" >/dev/null
"$K/convert" de "$ROM_DE" "$K/de.dat" >/dev/null
"$K/convert" art "$K/us.dat" "$K/art.dat" >/dev/null
"$K/convert" art "$K/us.dat" "$K/art_both.dat" "$K/jp.dat" >/dev/null
python3 "$T/native/som/setup/parts.py" "$K/parts.h" "$K/us.dat" "$K/jp.dat" "$K/fr.dat" "$K/de.dat" "$K/art.dat" "$K/art_both.dat"
printf '#define SOM_VERSION "%s"\n#define SOM_VERSION_MAJOR %s\n#define SOM_VERSION_MINOR %s\n' "$VERSION" "$MAJOR" "$MINOR" > "$K/version.h"
for f in lists.c parts.h version.h; do keep "$K/$f" "$G/$f"; done

# ---- the game for each system, all at once, the processors shared out among them ----------------------------------------------------------
TARGETS=
! want macos || TARGETS="$TARGETS macos-arm64 macos-x86_64"
! want ios || TARGETS="$TARGETS ios"
! want windows || TARGETS="$TARGETS windows"
! want linux || TARGETS="$TARGETS linux-x86_64 linux-aarch64"
! want android || TARGETS="$TARGETS android-arm64-v8a android-x86_64"
JOBS=$(($(sysctl -n hw.ncpu) / $(echo $TARGETS | wc -w) + 1))
sysroot() { if [ "$1" = aarch64 ]; then echo "$ARM_SYSROOT"; else echo "$TOOLCHAINS/linux/sysroot"; fi; }
gtk_flags() {                           # GTK's headers, the same for either processor; the C library's are the sysroot's own
    r=$TOOLCHAINS/linux/sysroot
    PKG_CONFIG_SYSROOT_DIR=$r PKG_CONFIG_LIBDIR=$r/usr/lib/x86_64-linux-gnu/pkgconfig:$r/usr/share/pkgconfig \
        pkg-config --cflags gtk+-3.0 | sed "s|-I$r/usr/include ||"
}
game() {                                # target
    d=$B/game/$1
    case $1 in
        macos-*) set -- -DNSHVC_HOST=macos -DNSHVC_RENDER=metal -DCMAKE_OSX_ARCHITECTURES="${1#macos-}" \
                     -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0;;
        ios) set -- -DNSHVC_HOST=ios -DNSHVC_RENDER=metal -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
                     -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
                     -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0;;
        android-*) set -- -DNSHVC_HOST=android -DNSHVC_RENDER=vulkan -DANDROID_ABI="${1#android-}" \
                     -DANDROID_PLATFORM=android-26 -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake";;
        windows) set -- -DNSHVC_HOST=windows -DNSHVC_RENDER=d3d12 -DCMAKE_SYSTEM_NAME=Windows \
                     -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres;;
        linux-*) set -- -DNSHVC_HOST=linux -DNSHVC_RENDER=vulkan -DCMAKE_TOOLCHAIN_FILE="$S/linux/toolchain.cmake" \
                     -DCPU="${1#linux-}" -DSYSROOT="$(sysroot "${1#linux-}")" -DLLD="$LLD" -DLLVM="$LLVM" -DSOM_GTK_CFLAGS="$(gtk_flags)";;
    esac
    # (no file is named by where it is on this machine, in an assertion or a message)
    cmake -S "$T/native/som" -B "$d" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNSHVC_ROOT="$E" -DSOM_SETUP="$G" \
        -DCMAKE_C_FLAGS="-ffile-prefix-map=$B=." -DCMAKE_OBJC_FLAGS="-ffile-prefix-map=$B=." "$@" &&
        cmake --build "$d" -j $JOBS
}
mkdir "$B/failed"
for t in $TARGETS; do
    { if game "$t" > "$LOG/$t.log" 2>&1; then echo "built $t"; else : > "$B/failed/$t"; fi; } &
done
wait
for f in $(ls "$B/failed"); do
    grep -iE "error|undefined" "$LOG/$f.log" | head -10 >&2
    echo "build.sh: $f did not build ($LOG/$f.log)" >&2
done
[ -z "$(ls "$B/failed")" ] || exit 1

# ---- packaged --------------------------------------------------------------------------------------------------------------------------
# Whoever plays a game where it is packaged has the saves beside it: those are never deleted, and never go into a download
fresh() {                               # a folder emptied but for what the game keeps
    mkdir -p "$1"
    find "$1" -mindepth 1 -maxdepth 1 ! -name 'saves*' ! -name 'data*' ! -name "$TITLE Data" -exec rm -rf {} +
}
WHY=                                    # why they are not to be published
why() { WHY="$WHY$1
"; echo "build.sh: $1" >&2; }
[ $# = 0 ] && [ "$REV" != work ] || why "not all of them, or not from a commit"
[ -n "$NSHVC_REV" ] || die "no commit of nativeshvc"

if want macos; then
    fresh "$P/macos"
    APP="$P/macos/$TITLE.app"
    C=$APP/Contents
    mkdir -p "$C/MacOS" "$C/Resources"
    lipo -create "$B/game/macos-arm64/som.app/Contents/MacOS/som" "$B/game/macos-x86_64/som.app/Contents/MacOS/som" -output "$C/MacOS/$EXE"
    strip -Sx "$C/MacOS/$EXE"
    cp "$B/game/macos-arm64/som.app/Contents/Resources/AppIcon.icns" "$C/Resources/"
    sed "s/@VERSION@/$VERSION/g" "$S/macos/Info.plist" > "$C/Info.plist"
    printf 'APPL????' > "$C/PkgInfo"
    plutil -lint -s "$C/Info.plist"
    if [ "$MAC_IDENTITY" = - ]; then
        why "the Mac's app is not signed (MAC_IDENTITY)"
        codesign --force --sign - "$APP"
    else
        codesign --force --sign "$MAC_IDENTITY" --options runtime --timestamp "$APP"
    fi
    codesign --verify --deep --strict "$APP"
    ditto -c -k --norsrc --keepParent "$APP" "$OUT/$NAME-macOS.zip"
fi
if want windows; then
    fresh "$P/windows/$TITLE"
    x86_64-w64-mingw32-strip -o "$P/windows/$TITLE/$EXE.exe" "$B/game/windows/som.exe"
    sed "s/@PROGRAM@/$EXE.exe/g" "$S/README.txt" | perl -pe 's/\n/\r\n/' > "$P/windows/$TITLE/README.txt"
    (cd "$P/windows" && zip -qX "$OUT/$NAME-Windows.zip" "$TITLE/$EXE.exe" "$TITLE/README.txt")
fi
if want linux; then
    for ARCH in x86_64 arm64; do
        [ $ARCH = arm64 ] && CPU=aarch64 || CPU=x86_64
        D=$P/linux-$ARCH/$TITLE
        fresh "$D"
        "$LLVM/llvm-strip" -o "$D/$EXE" "$B/game/linux-$CPU/som"
        chmod 755 "$D/$EXE"
        cp "$B/game/linux-$CPU/icon.png" "$B/game/linux-$CPU/icon.argb" "$D/"
        sed "s/@PROGRAM@/$EXE/g" "$S/README.txt" > "$D/README.txt"
        COPYFILE_DISABLE=1 tar --no-xattrs --uid 0 --gid 0 --uname root --gname root -czf "$OUT/$NAME-Linux-$ARCH.tar.gz" -C "$P/linux-$ARCH" \
            "$TITLE/$EXE" "$TITLE/README.txt" "$TITLE/icon.png" "$TITLE/icon.argb"
    done
fi
if want ios; then
    fresh "$P/ios"
    D=$P/ios/Payload/$TITLE.app
    mkdir -p "$D"
    cp "$B/game/ios/som.app/som" "$D/$EXE"
    xcrun vtool -show-build "$D/$EXE" | grep -q 'platform IOS$' || die "the iPhone's game is not a device's"
    xcrun strip -Sx "$D/$EXE"
    cp "$B/game/ios/som.app/Assets.car" "$D/"
    sed "s/@VERSION@/$VERSION/g" "$S/ios/Info.plist" > "$D/Info.plist"
    printf 'APPL????' > "$D/PkgInfo"
    plutil -lint -s "$D/Info.plist"
    (cd "$P/ios" && zip -qrX "$OUT/$NAME-iOS.ipa" Payload)
fi
if want android; then
    BT=$ANDROID_HOME/build-tools/35.0.0
    JAR=$ANDROID_HOME/platforms/android-35/android.jar
    clear_out apk
    A=$B/apk
    mkdir -p "$A/res/mipmap-nodpi" "$A/res/mipmap-anydpi-v26" "$A/res/values" "$A/classes"
    # the icon's picture is all inside what every launcher shows of it, 72 of 108
    sips -z 432 432 "$T/native/som/icon/icon.png" --padToHeightWidth 648 648 --padColor 1C3A20 \
        --out "$A/res/mipmap-nodpi/icon_front.png" >/dev/null 2>&1
    cp "$S/android/icon.xml" "$A/res/mipmap-anydpi-v26/icon.xml"
    cp "$S/android/colors.xml" "$S/android/style.xml" "$A/res/values/"
    "$BT/aapt2" compile --dir "$A/res" -o "$A/res.zip"
    "$BT/aapt2" link -o "$A/base.apk" -I "$JAR" --manifest "$S/android/AndroidManifest.xml" \
        --min-sdk-version 26 --target-sdk-version 35 --version-code $VERSION_CODE --version-name "$VERSION" "$A/res.zip"
    javac --release 11 -Xlint:all,-options -Werror -cp "$JAR" -d "$A/classes" $(find "$T/native/som/setup/java" -name '*.java' | grep -v ' ')
    find "$A/classes" -name '*.class' -exec "$BT/d8" --release --min-api 26 --lib "$JAR" --output "$A" {} +
    (cd "$A" && zip -qX base.apk classes.dex)
    if [ -z "$KEYSTORE" ]; then
        why "the Android apps are signed with a test key (release/android_key.sh makes the real one)"
        KEYSTORE=$B/test.keystore ANDROID_KEY_ALIAS=test ANDROID_KEY_PASS=testkey
        export ANDROID_KEY_PASS
        [ -f "$KEYSTORE" ] || keytool -genkeypair -keystore "$KEYSTORE" -storepass:env ANDROID_KEY_PASS -keypass:env ANDROID_KEY_PASS \
            -alias test -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=test" 2>/dev/null
    fi
    for ARCH in arm64 x86_64; do        # a package for each processor, the same but for the game's code
        [ $ARCH = arm64 ] && ABI=arm64-v8a || ABI=x86_64
        mkdir -p "$A/$ARCH/lib/$ABI"
        "$LLVM/llvm-strip" --strip-unneeded -o "$A/$ARCH/lib/$ABI/libsom.so" "$B/game/android-$ABI/apk/lib/$ABI/libsom.so"
        cp "$A/base.apk" "$A/$ARCH/game.apk"
        (cd "$A/$ARCH" && zip -q -0 -rX game.apk lib)       # (as it is: the system maps the library from the file)
        "$BT/zipalign" -f -P 16 4 "$A/$ARCH/game.apk" "$OUT/$NAME-Android-$ARCH.apk"
        "$BT/apksigner" sign --ks "$KEYSTORE" --ks-pass env:ANDROID_KEY_PASS --ks-key-alias "$ANDROID_KEY_ALIAS" \
            --key-pass env:ANDROID_KEY_PASS "$OUT/$NAME-Android-$ARCH.apk" 2> "$LOG/apksigner.log"
        "$BT/apksigner" verify "$OUT/$NAME-Android-$ARCH.apk" 2>> "$LOG/apksigner.log"
        rm -f "$OUT/$NAME-Android-$ARCH.apk.idsig"
    done
fi

# ---- looked through ----------------------------------------------------------------------------------------------------------------------
look() {                                # a download: none of the cartridges' data, nothing that starts a program, no name of this machine's
    n=$(basename "$1")
    {
        python3 "$S/check_payload.py" --data "$ROM_US" "$ROM_JP" "$ROM_FR" "$ROM_DE" "$K/us.dat" "$K/jp.dat" "$K/fr.dat" "$K/de.dat" \
            "$K/art.dat" "$K/art_both.dat" --in "$1" &&
            python3 "$S/check_starts.py" "$LLVM" "$1" &&
            python3 "$S/check_names.py" "$HOME" "/$(id -un)/" -- "$1"
    } > "$LOG/look-$n.log" 2>&1 || : > "$B/failed/$n"
    sed "s/^/$n: /" "$LOG/look-$n.log"
}
for f in "$OUT"/*; do look "$f" & done
wait
[ -z "$(ls "$B/failed")" ] || die "not packaged"

# the Mac's app sent to Apple's notary service and fetched back with its ticket, into notary/done: as an archive Xcode would make, which it
# sends with the Apple account it is signed in to, so no password or key is kept for this
notarize() {
    W=$B/notary
    AR=$W/som.xcarchive
    clear_out notary
    mkdir -p "$AR/Products/Applications"
    ditto "$APP" "$AR/Products/Applications/$TITLE.app"
    TEAM=$(codesign -dvv "$APP" 2>&1 | sed -n 's/^TeamIdentifier=//p')
    TOP='<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>'
    cat > "$AR/Info.plist" <<EOF
$TOP
<key>ApplicationProperties</key><dict>
<key>ApplicationPath</key><string>Applications/$TITLE.app</string>
<key>CFBundleIdentifier</key><string>$ID</string>
<key>CFBundleShortVersionString</key><string>$VERSION</string>
<key>CFBundleVersion</key><string>$VERSION</string>
<key>Team</key><string>$TEAM</string>
</dict>
<key>ArchiveVersion</key><integer>2</integer>
<key>CreationDate</key><date>$(date -u +%Y-%m-%dT%H:%M:%SZ)</date>
<key>Name</key><string>$TITLE</string>
<key>SchemeName</key><string>$TITLE</string>
</dict></plist>
EOF
    cat > "$W/options.plist" <<EOF
$TOP
<key>method</key><string>developer-id</string>
<key>destination</key><string>upload</string>
<key>teamID</key><string>$TEAM</string>
<key>signingStyle</key><string>manual</string>
<key>signingCertificate</key><string>$MAC_IDENTITY</string>
</dict></plist>
EOF
    xcodebuild -exportArchive -archivePath "$AR" -exportOptionsPlist "$W/options.plist" -exportPath "$W/sent" || return 1
    for n in $(seq 1 60); do            # (usually a minute; it fails until Apple has answered)
        xcodebuild -exportNotarizedApp -archivePath "$AR" -exportPath "$W/done" && return 0
        sleep 10
    done
    return 1
}
if want macos; then
    if [ -n "${NOTARIZE:-}" ] && [ "$MAC_IDENTITY" != - ]; then
        notarize > "$LOG/notary.log" 2>&1 || { tail -30 "$LOG/notary.log" >&2; die "not notarized ($LOG/notary.log)"; }
        APP="$B/notary/done/$TITLE.app"
        codesign --verify --deep --strict "$APP"
        xcrun stapler validate -q "$APP"
        Z=$OUT/$NAME-macOS.zip
        rm "$Z"
        ditto -c -k --norsrc --keepParent "$APP" "$Z"
        look "$Z"
        [ -z "$(ls "$B/failed")" ] || die "not packaged"
        clear_out notary
        echo "notarized"
    else
        why "the Mac's app is not notarized (NOTARIZE=1)"
    fi
fi

# ---- the downloads -----------------------------------------------------------------------------------------------------------------------
: > "$DIST/REV"
for f in "$OUT"/*; do
    n=$(basename "$f")
    find "$DIST" -maxdepth 1 -type f -name "SecretOfMana-*-${n#"$NAME"-}" -delete       # (an earlier one)
    mv "$f" "$DIST/"
done
clear_out out failed
if [ $# = 0 ] && [ "$REV" != work ]; then echo "$REV $NSHVC_REV" > "$DIST/REV"; fi
if [ -n "$WHY" ]; then printf '%s' "$WHY" > "$DIST/NOT-READY"; else rm -f "$DIST/NOT-READY"; fi
ls -la "$DIST"
