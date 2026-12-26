#!/usr/bin/env python3
"""Makes assets/game.dat, the game's data, from your own cartridges' ROMs.

    python3 tools/convert.py [US_ROM] [JP_ROM] [FRENCH_ROM] [GERMAN_ROM]

Secret of Mana (USA) is what the game plays by. Each of the others adds its language: Seiken Densetsu 2 (Japan), with the whole of the
title's picture, Secret of Mana (France) (Rev 1) and Secret of Mana (Germany). They can come in any order, as each is known by what is in
it. One that is not named is looked for in references/ at the top of the project, unless any is named: then these are all there are. Each
has to be the pinned one, 2 MB without a copier's head. The pictures of a "New Game +" are made of the first two and lie behind them all.

The converter itself is tools/convert, in C, because the Builder (builder/) has it inside. This command checks the files, has
tools/lists.py write what the sources say the data is, compiles both with the C compiler (CC, or cc) and runs it.
"""
import glob
import hashlib
import os
import subprocess
import sys
import tempfile

TOOLS = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(TOOLS)
CONVERTER = os.path.join(TOOLS, 'convert')
OUTPUT = os.path.join(PORT, 'assets', 'game.dat')

FILES = {
    'us': ('Secret of Mana (USA).sfc', '8133041a363e3cc68cedef40b49b6d20d03c505d'),
    'jp': ('Seiken Densetsu 2 (Japan).sfc', 'b78a9a844d165345631cea1b5246c8fcbcdbc162'),
    'fr': ('Secret of Mana (France) (Rev 1).sfc', 'c1ff73ea67833748dbd4ecd393d3565e3ae1925d'),
    'de': ('Secret of Mana (Germany).sfc', 'ab8a31bfb4cf0ce19b96893a31442ffbfd8d0beb'),
}
WITHOUT = {'jp': 'Japanese', 'fr': 'French', 'de': 'German'}


def version_of(path):
    try:
        with open(path, 'rb') as file:
            found = hashlib.sha1(file.read()).hexdigest()
    except OSError as error:
        sys.exit('the file cannot be read: %s' % error)
    for version, (_, digest) in FILES.items():
        if found == digest:
            return version
    sys.exit('%s is none of the ROMs that this converter knows: %s' % (path, ', '.join(name for name, _ in FILES.values())))


def run(*command):
    try:
        done = subprocess.run(command)
    except OSError as error:
        sys.exit('%s cannot be run: %s' % (command[0], error))
    if done.returncode:
        sys.exit(1)


def main(arguments):
    if len(arguments) > len(FILES) or any(argument.startswith('-') for argument in arguments):
        sys.exit(__doc__.strip())
    folder = os.path.join(PORT, '..', '..', 'references')
    found = {}
    for path in arguments or [path for path in (os.path.join(folder, name) for name, _ in FILES.values()) if os.path.exists(path)]:
        version = version_of(path)
        if version in found:
            sys.exit('%s and %s are the same' % (found[version], path))
        found[version] = path
    if 'us' not in found:
        sys.exit('%s is needed: the game plays by it' % FILES['us'][0])
    for version, language in WITHOUT.items():
        if version not in found:
            print('without %s the game has no %s' % (FILES[version][0], language))
    files = {version: found[version] for version in FILES if version in found}     # in this order they lie in game.dat
    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        lists, converter = os.path.join(folder, 'lists.c'), os.path.join(folder, 'convert')
        run(sys.executable, os.path.join(TOOLS, 'lists.py'), lists)
        run(os.environ.get('CC', 'cc'), '-std=gnu11', '-O2', '-Wall', '-Wextra', '-I', CONVERTER,
            *sorted(glob.glob(os.path.join(CONVERTER, '*.c'))), lists, '-o', converter)
        made = {version: os.path.join(folder, version + '.dat') for version in (*files, 'art')}
        for version, path in files.items():
            run(converter, version, path, made[version])
        run(converter, 'art', made['us'], made['art'], *(made[version] for version in files if version == 'jp'))
        whole = b''
        for path in made.values():
            with open(path, 'rb') as file:
                whole += file.read()
    with open(OUTPUT + '.new', 'wb') as file:   # the American version's first, last the pictures
        file.write(whole)
    os.replace(OUTPUT + '.new', OUTPUT)
    print('%s: %d bytes' % (os.path.relpath(OUTPUT), os.path.getsize(OUTPUT)))


if __name__ == '__main__':
    main(sys.argv[1:])
