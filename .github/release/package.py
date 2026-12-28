"""Portable x64 flat ZIP with explicit UTF-8 filenames (ZIP bit 11)."""
import hashlib
import sys
import zipfile
from pathlib import Path

src, dest = map(Path, sys.argv[1:])
files = sorted(src.iterdir(), key=lambda f: f.name.encode())
assert all(f.is_file() and not f.is_symlink() for f in files)
assert all(f.suffix.lower() not in ('.ini', '.json', '.log', '.bak') for f in files)
names = [f.name for f in files]
assert {'JunePromise.exe', '使用说明.txt', 'WINDOWS.md', 'SHA256SUMS'} <= set(names)
with zipfile.ZipFile(dest, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for path in files:
        z.write(path, path.name)
with zipfile.ZipFile(dest) as z:
    assert z.testzip() is None and z.namelist() == names
    for info in z.infolist():
        assert info.filename.isascii() or (info.flag_bits & (1 << 11))
    manifest = z.read('SHA256SUMS').decode('utf-8').splitlines()
    digests = {line.split('  ', 1)[1]: line.split('  ', 1)[0] for line in manifest}
    assert set(digests) == set(names) - {'SHA256SUMS'}
    for name, expected in digests.items():
        assert hashlib.sha256(z.read(name)).hexdigest() == expected
print('Verified hashes and UTF-8 ZIP filename flags for', len(files), 'files')
