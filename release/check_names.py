#!/usr/bin/env python3
"""check_names.py: prove that no file of a download names the machine it was made on.

    check_names.py NAME... -- DOWNLOAD...
"""
import sys

from download import files

cut = sys.argv.index('--') if '--' in sys.argv else sys.exit(__doc__)
names = [n.encode() for n in sys.argv[1:cut]]
bad = 0
for path in sys.argv[cut + 1:]:
    for name, body in files(path):
        for n in names:
            if n in body or n.decode().encode('utf-16-le') in body:
                at = body.find(n)
                print('%s names a folder of this machine: %r' % (name, body[max(at - 20, 0):at + 100]))
                bad += 1
if bad:
    sys.exit('check_names: a download names this machine\'s folders')
print('check_names: clean')
