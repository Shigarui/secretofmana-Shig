#!/usr/bin/env python3
"""check_starts.py: prove that no program of a release can start another one.

    check_starts.py LLVMBIN DOWNLOAD...

Goes through each DOWNLOAD (a file or a folder; archives are looked into, download.py), and for the program in it lists what it takes
from the system (LLVMBIN's llvm-nm and llvm-readobj, for any system's). It fails on a call that starts a process, taken or only named (a
program can look a call up by its name); on the name of a shell or a terminal, in ASCII or in Windows' UTF-16; and on a script or a second
program among the files.
"""
import os
import re
import subprocess
import sys
import tempfile

from download import files

CALLS = re.compile(r'^_?(CreateProcess\w*|ShellExecute\w*|WinExec|posix_spawnp?|v?fork|exec(l|le|lp|v|ve|vp|vpe|vP)|fexecve|'
                   r'system|_?w?system|_?w?popen|_?w?(exec|spawn)[lv]p?e?|wordexp|AllocConsole|g_spawn\w*|'
                   r'_?OBJC_CLASS_\$_(NSTask|NSUserUnixTask|NSAppleScript|NSUserAppleScriptTask))$')
NAMED = [b'CreateProcess', b'ShellExecute', b'WinExec', b'posix_spawn', b'popen', b'execv', b'g_spawn', b'NSTask', b'NSAppleScript',
         b'Runtime;->exec', b'Ljava/lang/Runtime;', b'ProcessBuilder']
SHELLS = [b'powershell', b'pwsh', b'cmd.exe', b'conhost', b'wscript', b'cscript', b'rundll32', b'/bin/sh', b'/bin/bash', b'osascript',
          b'gnome-terminal', b'xterm', b'xdg-open']      # (none with a letter after it: the Xterminator is a gamepad)
PROGRAM = (b'\x7fELF', b'\xcf\xfa\xed\xfe', b'\xca\xfe\xba\xbe')
SCRIPT = ('.sh', '.ps1', '.bat', '.cmd', '.vbs', '.js', '.command', '.py', '.desktop')


def is_program(body):
    return body[:4] in PROGRAM or body[:2] == b'MZ'


def taken(tools, body):
    """the names it takes from the system"""
    with tempfile.NamedTemporaryFile() as f:
        f.write(body)
        f.flush()

        def run(tool, *a):
            return subprocess.run([os.path.join(tools, tool), *a, f.name], capture_output=True, text=True, check=True).stdout
        if body[:2] == b'MZ':
            names = re.findall(r'Symbol: (\S+)', run('llvm-readobj', '--coff-imports'))
        elif body[:4] == b'\x7fELF':
            names = run('llvm-nm', '-D', '--undefined-only', '-j').split()
        else:                                   # (of every processor in it)
            names = [n for n in run('llvm-nm', '--undefined-only', '-j', '--arch=all').splitlines() if n and ' ' not in n and n[-1] != ':']
    return sorted({n.split('@')[0] for n in names})


def has(body, word):
    return word in body or word.decode().encode('utf-16-le') in body


def has_shell(low, word):
    return re.search(re.escape(word) + b'(?![a-z])', low) or re.search(re.escape(word.decode().encode('utf-16-le')) + b'(?![a-z]\0)', low)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    bad = 0
    for path in sys.argv[2:]:
        programs = 0
        for name, body in files(path):
            say = []
            if name.lower().endswith(SCRIPT) or body[:2] == b'#!':
                say.append('is a script')
            if is_program(body):
                programs += 1
                names = taken(sys.argv[1], body)
                if len(names) < 20:
                    say.append('takes only %d names from the system: not read right' % len(names))
                say += ['can call ' + n for n in names if CALLS.match(n)]
                print('%s: takes %d names from the system' % (os.path.basename(name), len(names)))
            if is_program(body) or body[:4] == b'dex\n':
                say += ['names ' + w.decode() for w in NAMED if has(body, w)]
                say += ['names ' + w.decode() for w in SHELLS if has_shell(body.lower(), w)]
            for s in say:
                print('%s: %s' % (name, s))
            bad += len(say)
        if programs != 1:
            sys.exit('check_starts: %s has %d programs, and is to have one' % (path, programs))
    if bad:
        sys.exit('check_starts: a release starts no other program')
    print('check_starts: nothing that starts another program')


if __name__ == '__main__':
    main()
