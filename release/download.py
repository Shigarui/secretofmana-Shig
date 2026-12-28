"""download.py: every file in a download, for check_payload.py and check_starts.py."""
import io
import os
import tarfile
import zipfile


def files(path, name=None, body=None):
    """(name, bytes) of a file, or of all in a folder; of what is inside an archive too, however deep (.zip, .apk, .ipa, .tar.gz)"""
    if body is None:
        if os.path.isdir(path):
            for d, _, names in sorted(os.walk(path)):
                for n in sorted(names):
                    p = os.path.join(d, n)
                    if not os.path.islink(p):
                        yield from files(p)
            return
        name = path
        with open(path, 'rb') as f:
            body = f.read()
    if body[:4] == b'PK\3\4':
        with zipfile.ZipFile(io.BytesIO(body)) as z:
            for i in z.infolist():
                if not i.is_dir():
                    yield from files(None, name + '!' + i.filename, z.read(i))
    elif body[:2] == b'\x1f\x8b':
        with tarfile.open(fileobj=io.BytesIO(body)) as t:
            for i in t:
                if i.isfile():
                    yield from files(None, name + '!' + i.name, t.extractfile(i).read())
    else:
        yield name, body
