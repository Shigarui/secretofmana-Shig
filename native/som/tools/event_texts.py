#!/usr/bin/env python3
"""Writes src/data/event_texts.inc: which Japanese, French and German text belongs to which one of the American events.

    python3 tools/event_texts.py game.dat               as tools/convert.py makes it of all four ROMs

The game runs the American version's events in every language and takes only what is said from the other ones. A passage is what lies
between two other orders of an event: texts, and the waits for a button between them. The versions' events are the same orders but
for some that were moved, mended or timed anew, so passages are paired by the orders round them. Where another version says
something at a place where the American one does not stop, the event is taken from it whole. The table has places in the sets and numbers
of events, and nothing of the texts.
"""
import difflib
import os
import struct
import sys

SOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'data')
EVENTS, HALF = 2048, 1024
FIRST_TEXT, WAIT_BUTTON = 0x50, b'\x28\x00'
LENGTHS = ([1] * 16 + [2] * 32 + [3, 3, 3, 3, 3, 1, 3, 3, 2, 4, 4, 2, 2, 0, 0, 0]
           + [5, 5, 3, 3, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 0])
WINDOW_ORDERS = (0x50, 0x51, 0x52, 0x5D, 0x5E)
ASKING = (0x38, 0x3B, 0x3C, 0x42, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E)
SPECIALS_GOING_ON = (0, 1, 2, 5, 6, 8, 9, 10, 11, 12, 16)


CANNON = range(0xCD, 0xFF)          # the cannons: the American version has other places and prices, and every flight says the same
LANGUAGES = ('JP', 'FR', 'DE')      # the versions behind the American one, 1 to 3


def names_of(file, macro):
    with open(os.path.join(SOURCES, file)) as lines:
        return [line.split('(')[1].split(')')[0] for line in lines if line.startswith(macro)]


class Data:
    """The events of one version of game.dat."""

    def __init__(self, whole, version):
        parts = [struct.unpack_from('<2I', whole, 32 + 8 * i) for i in range(sum(struct.unpack_from('<2I', whole, 20)))]
        tables = struct.unpack_from('<I', whole, 20)[0]
        parts = [whole[at:at + size] for at, size in parts]
        order = table_order()
        names = names_of('sets.inc', 'DATA_SET')
        self.japanese = version == 1
        self.starts = [parts[order.index('event_starts_low')], parts[order.index('event_starts_high')]]
        self.halves = [parts[tables + names.index('EVENTS_FIRST')], parts[tables + names.index('EVENTS_SECOND')]]


def read_versions(path):
    with open(path, 'rb') as file:
        whole = file.read()
    versions, at = {}, 0
    while whole[at:at + 8] == b'SOMGDATA':
        _, version, size = struct.unpack_from('<3I', whole, at + 8)
        versions[version] = Data(whole[at:at + size], version)
        at += size
    if sorted(versions) != [0, 1, 2, 3]:
        sys.exit('%s has not all four versions' % path)
    return versions


def table_order():
    import re
    with open(os.path.join(SOURCES, 'tables.h')) as file:
        body = file.read()
    body = re.sub(r'/\*.*?\*/', '', body[body.index('typedef struct DataTables'):], flags=re.S)
    names = []
    for line in body.split(';'):
        names += re.findall(r'\*\s*(?:const\s+)?(\w+)\s*(?:\[[^\]]*\])*', line) or re.findall(r'\(\*\s*(?:const\s*)?(\w+)\s*\)', line)
    return names


def read_text(data, code, at):
    """The place behind a text and the orders of its answers (none: b'')."""
    answers = 0
    before = 0x50
    while code[at] >= FIRST_TEXT:
        this, length = code[at], 1
        if this == 0x5B:
            return at + 3 + 2 * answers, code[at + 1:at + 3 + 2 * answers]
        if this == 0x58:
            answers = 0
        elif 0x54 <= this <= 0x57 or this in (0x59, 0x5A, 0x5C):
            answers += this == 0x5A
            length = 2
        elif this == 0x7D:
            length = code.index(0x7E, at) + 1 - at
        elif data.japanese and 0x5F <= this <= 0x7E and not (this == 0x5F and before in WINDOW_ORDERS):     # there it prints the money
            length = 2 + (this & (7 if this < 0x68 else 3))
        at += length
        before = this
    return at, b''


def ends(order):
    """Whether an event never goes on behind an order."""
    return (order[0] in (0x00, 0x02, 0x1C) or 0x10 <= order[0] <= 0x17
            or (order[0] == 0x1F and order[1] not in SPECIALS_GOING_ON) or LENGTHS[order[0]] == 0)


def read_event(data, number):
    """The event as [orders that are no passage] and [(how many orders stand before it, place, end, orders of the answers)]."""
    half = number // HALF
    code = data.halves[half]
    at = struct.unpack_from('<H', data.starts[half], number % HALF * 2)[0]
    orders, passages = [], []
    passed_to = 0                       # an order that asks for something goes on here when the answer is no
    while at < len(code):
        first, answers = at, b''
        texts = 0
        while code[at] >= FIRST_TEXT or code[at:at + 2] == WAIT_BUTTON:
            if code[at] >= FIRST_TEXT:
                at, answers = read_text(data, code, at)
                texts += 1
                if answers:
                    break
            else:
                at += 2
        if texts:
            passages.append((len(orders), first, at, answers))
        if answers:
            orders += [answers[i:i + 2] for i in range(0, len(answers), 2)]
            if all(ends(answers[i:i + 2]) for i in range(0, len(answers), 2)):
                break
            continue
        order = code[at]
        length = LENGTHS[order]
        what = code[at + 1] if at + 1 < len(code) else 0
        if order == 0x2D and (what in (5, 6) or 0x80 <= what < 0x90):
            length = 4
        whole = bytes(code[at:at + max(length, 1)])
        orders.append(whole)
        if ends(whole if len(whole) > 1 else whole + bytes([what])):
            if passed_to <= at:
                break
            at = passed_to
            continue
        at += length
        if order in ASKING:
            passed_to = at + 2
    return orders, passages


class Events:
    """All events of one version, and the same with what the other version has in one piece."""

    def __init__(self, data):
        self.data = data
        self.all = [read_event(data, number) for number in range(EVENTS)]

    def empty(self, number):
        orders, passages = self.all[number]
        return not passages and (not orders or orders[0][0] == 0)

    def joined(self, number, other, seen=()):
        """An event with those in the place of a jump which only this version has; and their numbers."""
        orders, passages = [], []
        numbers = [number]
        theirs = sorted(self.all[number][1])
        for index, order in enumerate(self.all[number][0] + [None]):
            passages += [(len(orders),) + passage[1:] + (number,) for passage in theirs if passage[0] == index]
            target = (order[0] & 7) << 8 | order[1] if order and 0x10 <= order[0] <= 0x17 else number
            if target != number and target not in seen and other.empty(target) and not self.empty(target):
                more, their_passages, their_numbers = self.joined(target, other, seen + (number,))
                passages += [(len(orders) + place, *rest) for place, *rest in their_passages]
                orders += more
                numbers += their_numbers
            elif order:
                orders.append(order)
        return orders, passages, numbers


def says_nothing(data, passage):
    """Whether a passage has orders of the window alone, or somebody's name."""
    _, first, end, answers, number = passage
    code = data.halves[number // HALF][first:end - len(answers)]
    at = 0
    while at < len(code):
        if 0x5F <= code[at] and code[at] not in (0x7F, 0x5F):
            return False
        at += 2 if code[at] in (0x28, 0x54, 0x55, 0x56, 0x57, 0x59, 0x5A, 0x5C) else 1
    return True


def pair(mine, theirs):
    """The passages of two events that say the same: by the orders before and behind them."""
    orders, passages, _ = mine
    their_orders, their_passages, _ = theirs
    blocks = difflib.SequenceMatcher(None, orders, their_orders, autojunk=False).get_matching_blocks()
    same = {a + i: b + i for a, b, size in blocks for i in range(size)}
    places = [passage[0] for passage in their_passages]
    found, taken = {}, set()
    for index, passage in enumerate(passages):
        place = passage[0]
        for wanted in (same.get(place - 1, -2) + 1 if place else 0, same.get(place)):
            choices = [i for i, at in enumerate(places) if at == wanted and i not in taken
                       and len(their_passages[i][3]) == len(passage[3])]
            if choices:
                found[index] = choices[0]
                taken.add(choices[0])
                break
    return found, taken


def pair_version(american, other, name):
    """The pairs of one version, by the American passage; the events that are read from it whole, with the reason."""
    pairs, whole, alone = {}, {}, []
    inner = {number for number in range(EVENTS) if other.empty(number)}
    for number in range(EVENTS):
        if american.empty(number) and not other.empty(number) and (name == 'JP' or other.all[number][1]):      # not what was only mended
            whole[number] = 'only here'
        if american.empty(number) or number in inner:
            continue
        mine, theirs = american.joined(number, other), other.joined(number, american)
        found, taken = pair(mine, theirs)
        lost = [p for i, p in enumerate(theirs[1]) if i not in taken and not says_nothing(other.data, p)]
        left = [p for i, p in enumerate(mine[1]) if i not in found and not says_nothing(american.data, p)]
        if (lost or left) and not (name == 'JP' and number in CANNON):
            for one in mine[2]:
                whole[one] = '%d texts lost, %d left' % (len(lost), len(left))
            continue
        alone += [(number, p) for p in left]
        for index, their_index in found.items():
            _, first, end, answers, event = mine[1][index]
            _, their_first, their_end, _, their_event = theirs[1][their_index]
            pairs[(event // HALF, first)] = (end, len(answers), their_event // HALF, their_first, their_end)
    print('%s: %d passages paired, %d events whole' % (name, len(pairs), len(whole)))
    for number in sorted(whole):
        print('  whole %03X: %s' % (number, whole[number]))
    for number, passage in alone:
        print('  without a partner: event %03X, %d to %d' % (number, passage[1], passage[2]))
    return pairs, whole


def main(arguments):
    if len(arguments) != 1:
        sys.exit(__doc__.strip())
    versions = read_versions(arguments[0])
    american = Events(versions[0])
    each = [pair_version(american, Events(versions[i + 1]), name) for i, name in enumerate(LANGUAGES)]
    with open(os.path.join(SOURCES, 'event_texts.inc'), 'w') as file:
        file.write('/* Made by tools/event_texts.py, which says what this is. In order. */\n'
                   '/* PASSAGE_ROW(half of the events, its place, its end; the same of the Japanese, the French and the German one, 0, 0, 0: that '
                   'has none;\n   bytes of the answers\' orders at the ends of all) */\n')
        for half, first in sorted(set().union(*(pairs for pairs, _ in each))):
            rows = [pairs.get((half, first)) for pairs, _ in each]
            (end, answers), = {row[:2] for row in rows if row}
            numbers = [half, first, end, *(number for row in rows for number in (row[2:] if row else (0, 0, 0))), answers]
            file.write('PASSAGE_ROW(%s)\n' % ', '.join(map(str, numbers)))
        file.write('/* WHOLE_EVENT(number, the languages in which it is) */\n')
        for number in sorted(set().union(*(whole for _, whole in each))):
            file.write('WHOLE_EVENT(0x%03X, %s)\n' % (number, ' | '.join(name for name, (_, whole) in zip(LANGUAGES, each) if number in whole)))


if __name__ == '__main__':
    main(sys.argv[1:])
