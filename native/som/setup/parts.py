#!/usr/bin/env python3
"""Writes parts.h: size and MD5 of each part of game.dat, which the first launch compares what it has made with.

  parts.py OUT US.dat JP.dat FR.dat DE.dat ART.dat ART_BOTH.dat"""
import hashlib
import pathlib
import sys


def entry(file):
    data = pathlib.Path(file).read_bytes()
    return '{ %d, "%s" }' % (len(data), hashlib.md5(data).hexdigest())


out, *files = sys.argv[1:]
us, jp, fr, de, art, both = map(entry, files)
pathlib.Path(out).write_text('/* parts.h: made by setup/parts.py */\n'
                             'static const setup_part setup_part_of[] = { %s,\n    %s,\n    %s,\n    %s };\n'
                             'static const setup_part setup_part_art = %s, setup_part_art_both = %s;\n' % (us, jp, fr, de, art, both))
