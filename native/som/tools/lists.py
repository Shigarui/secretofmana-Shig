#!/usr/bin/env python3
"""Writes lists.c for the converter (tools/convert/lists.h): what src/data/tables.h, src/data/sets.inc, src/video/video.h, the lists
src/actor/routines_*.inc and tables.csv, links.csv and routines.csv beside this file say, for each version. Of the French
and the German one only the language is read: the parts src/data/languages.inc names, and the events.

    python3 tools/lists.py OUTPUT

tools/convert.py and the Builder's build.sh run it before they compile the converter.
"""
import csv
import math
import os
import re
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(os.path.dirname(TOOLS), 'src')

NATIVE_SIZES = {'u8': 1, 's8': 1, 'u16le': 2, 's16le': 2, 'u24le': 3, 'u32le': 4, 's32le': 4,
                'DataLink': 3, 'DataWideLink': 4, 'ScreenPlace': 4}
NEED_A_WALKER = ('DataLink', 'DataWideLink', 'ScreenPlace')
TABLE_SIZES = {'made': 0, 'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u24': 3}
MOST_SETS = 0xFF

VERSIONS = ('us', 'jp', 'fr', 'de')     # the columns of the tables, in the order of enum SomVersion (tools/convert/som_convert.h)
LANGUAGE_ONLY = ('fr', 'de')
EVENT_TABLES, EVENT_SETS = ('event_starts_low', 'event_starts_high'), ('EVENTS_FIRST', 'EVENTS_SECOND')


class Stop(Exception):
    """The lists cannot be made."""


def read_source(*path):
    with open(os.path.join(SOURCE, *path), encoding='utf-8') as file:
        return file.read()


def read_rows(name):
    with open(os.path.join(TOOLS, name), encoding='utf-8', newline='') as file:
        return list(csv.DictReader(file))


def plain_code(text):
    """C without comments."""
    return re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text, flags=re.DOTALL)


def read_fields():
    """The fields of DataTables in their order, each with the type it points to and how many of them make one entry:
    1 for `const u8 *a, *b`, 32 for `const u8 (*a)[4][8]`."""
    body = re.search(r'typedef struct DataTables\s*\{(.*?)\}\s*DataTables\s*;', read_source('data', 'tables.h'), re.DOTALL)
    if body is None:
        raise Stop('tables.h: DataTables is not there')
    fields = {}
    for line in plain_code(body.group(1)).split(';'):
        line = line.strip()
        if not line:
            continue
        field = (re.fullmatch(r'const\s+(?:struct\s+)?(\w+)\s*((?:\*\s*\w+\s*,\s*)*\*\s*\w+)()', line)
                 or re.fullmatch(r'const\s+(?:struct\s+)?(\w+)\s*\(\s*\*\s*(\w+)\s*\)\s*((?:\[\s*\d+\s*\]\s*)+)', line))
        if field is None:
            raise Stop('tables.h: "%s" is no field the converter knows' % line)
        together = math.prod(int(number) for number in re.findall(r'\d+', field.group(3)))
        for name in re.findall(r'\w+', field.group(2)):
            if name in fields:
                raise Stop('tables.h: two fields %s' % name)
            fields[name] = field.group(1), together
    return fields


def read_sets():
    names = re.findall(r'DATA_SET\(\s*(\w+)\s*\)', plain_code(read_source('data', 'sets.inc')))
    if len(set(names)) != len(names) or len(names) >= MOST_SETS:
        raise Stop('sets.inc: a set is there twice, or there are too many')
    return names


def read_language():
    """The tables and the sets that are read of a version whose language alone is wanted."""
    code = plain_code(read_source('data', 'languages.inc'))
    tables, sets = (re.findall(r'%s\(\s*(\w+)\s*\)' % kind, code) for kind in ('LANGUAGE_TABLE', 'LANGUAGE_SET'))
    return {*tables, *EVENT_TABLES}, {*sets, *EVENT_SETS}


def read_enum(name):
    """The names of an enum of video.h, which count from 0."""
    body = re.search(r'typedef enum %s\s*\{([^}]*)\}' % name, read_source('video', 'video.h'))
    values = re.sub(r'/\*.*?\*/', ' ', body.group(1), flags=re.DOTALL) if body else '='
    if '=' in values:
        raise Stop('video.h: the enum %s is not there, or gives numbers of its own' % name)
    return [value.strip() for value in values.split(',') if value.strip()][:-1]     # the last one is their count


def read_routine_names():
    """All routines the data can name; the number of each is its place here and one."""
    names = []
    folder = os.path.join(SOURCE, 'actor')
    for file in sorted(os.listdir(folder)):
        if re.fullmatch(r'routines_.*\.inc', file):
            code = plain_code(read_source('actor', file))
            names += re.findall(r'\b(?:ROUTINE|TEST|CHOICE)\(\s*(\w+)\s*\)', code)
    twice = sorted({name for name in names if names.count(name) > 1})
    if twice:
        raise Stop('routines_*.inc: twice in the lists: %s' % ', '.join(twice))
    return names


def read_tables(version, wanted):
    """An address can have a count of its own behind it, `C77449*60`; `-`: this version has no such table."""
    tables = {}
    seen = set()
    for row in read_rows('tables.csv'):
        name, kind, count, place = row['name'], row['type'], int(row['count']), row[version]
        if name in seen:
            raise Stop('tables.csv: %s is there twice' % name)
        seen.add(name)
        if kind not in TABLE_SIZES or count < 1:
            raise Stop('tables.csv: %s: %s,%d is no form of a table' % (name, kind, count))
        if place == '-' or name not in wanted:
            if name not in wanted and place:
                raise Stop('tables.csv: %s: "%s", but this is not read of the version %s' % (name, place, version))
            continue
        place, _, own_count = place.partition('*')
        count = int(own_count or count)
        if not re.fullmatch(r'' if kind == 'made' else r'[0-9A-F]{6}(\+[0-9A-F]+)?', place):
            raise Stop('tables.csv: %s: "%s" is no address, or it is made and has one' % (name, place))
        block, _, offset = place.partition('+')
        tables[name] = (TABLE_SIZES[kind], count, int(block, 16) if offset else -1, int(offset or block or '0', 16))
    return tables


def read_links(version, wanted):
    tables = {}
    last = None
    for row in read_rows('links.csv'):
        name, place = row['table'], row[version]
        if name not in wanted:
            if place:
                raise Stop('links.csv: %s: "%s", but this is not read of the version %s' % (name, place, version))
            continue
        if name != last and name in tables:
            raise Stop('links.csv: the rows of %s do not stand together' % name)
        last = name
        links = tables.setdefault(name, [])
        if int(row['index']) != len(links) or links and links[0][0] != row['set']:
            raise Stop('links.csv: %s: the numbers do not go up from 0, or the rows have several sets' % name)
        if place != '-' and not re.fullmatch(r'[0-9A-F]{6}', place):
            raise Stop('links.csv: %s: "%s" is no address' % (row['entry'], place))
        links.append((row['set'], -1 if place == '-' else int(place, 16)))
    return tables


def read_routines(version, names):
    """Every routine of the reference: by its address its name, and the bytes it takes. Two addresses can have one name:
    the native game has one function for both."""
    numbers = {name: i + 1 for i, name in enumerate(names)}
    routines = {}
    for row in read_rows('routines.csv'):
        if not row[version]:
            continue
        at, size = int(row[version], 16), int(row[version + '_bytes'] or 0)
        known = row['name'], 0 if row['empty'] else numbers.get(row['name'], -1)
        before = routines.setdefault(at, (known, size))
        if before[0] != known:
            raise Stop('routines.csv: two routines at %06X' % at)
        routines[at] = known, max(size, before[1])
    return sorted(routines.items())


def write_version(version):
    fields, sets, names = read_fields(), read_sets(), read_routine_names()
    whole = version not in LANGUAGE_ONLY
    wanted, wanted_sets = (fields.keys(), set(sets)) if whole else read_language()
    if wanted - fields.keys() or wanted_sets - set(sets):
        raise Stop('languages.inc: not in tables.h or in sets.inc: %s' % ', '.join(sorted(wanted - fields.keys() | wanted_sets - set(sets))))
    tables, links, tile_sets = read_tables(version, wanted), read_links(version, wanted), read_enum('TileSet')
    routines = read_routines(version, names) if whole else []
    named = tables.keys() | links.keys()
    missing = {row['name'] for row in read_rows('tables.csv') if row[version] == '-'}
    for wrong, message in ((tables.keys() & links.keys(), 'in tables.csv and in links.csv'), (named - fields.keys(), 'not in tables.h'),
                           (wanted - named - missing, 'neither in tables.csv nor in links.csv')):
        if wrong:
            raise Stop('version %s: tables that are %s: %s' % (version, message, ', '.join(sorted(wrong))))

    lines, counts = [], []

    def write(kind, name, rows):
        if rows:
            lines.append('static const %s%s_%s[] = {' % (kind, version, name))
            lines.extend('    %s,' % row for row in rows)
            lines.append('};')
        counts.append(len(rows))

    write('ListField ', 'fields', ['{ "%s", %d, %d, %d }' % (name, NATIVE_SIZES.get(kind, 1) * together, kind in NEED_A_WALKER, name in named)
                                   for name, (kind, together) in fields.items()])
    write('ListTable ', 'tables', ['{ "%s", %d, %d, %s, 0x%X }' % (name, size, count, block if block < 0 else '0x%X' % block, at)
                                   for name, (size, count, block, at) in tables.items()])
    write('ListLink ', 'links', ['{ "%s", "%s", %s }' % (name, into, to if to < 0 else '0x%X' % to)
                                 for name, rows in links.items() for into, to in rows])
    write('ListRoutine ', 'routines', ['{ 0x%X, %d, %d, "%s" }' % (at, size, number, name) for at, ((name, number), size) in routines])
    write('ListSet ', 'sets', ['{ "%s", %d }' % (name, name in wanted_sets) for name in sets])
    for name, entries in (('tile_sets', tile_sets), ('routine_names', names if whole else [])):
        write('char *const ', name, ['"%s"' % entry for entry in entries])
    entry = '    { %s,\n      %s }' % (', '.join('%s_%s' % (version, name) if count else 'NULL' for name, count in zip((
        'fields', 'tables', 'links', 'routines', 'sets', 'tile_sets', 'routine_names'), counts)), ', '.join(map(str, counts)))
    return lines, entry


def main(arguments):
    if len(arguments) != 1:
        raise Stop(__doc__.strip())
    versions = [write_version(version) for version in VERSIONS]
    lines = ['/* Made by tools/lists.py. */', '#include "lists.h"', '', '#include <stddef.h>', '',
             *(line for lines, _ in versions for line in lines),
             'const Lists som_lists[SOM_VERSIONS] = {', *(entry + ',' for _, entry in versions), '};', '']
    with open(arguments[0], 'w', encoding='utf-8') as file:
        file.write('\n'.join(lines))


if __name__ == '__main__':
    try:
        main(sys.argv[1:])
    except Stop as stop:
        sys.exit(str(stop))
