#!/usr/bin/env python3
# GeneralsX @feature Jarrod Strachan 24/12/2026 Turns a folder with the Windows game into what the updater needs
"""make_update.py --package FOLDER --version 1.5.1 --release v1.5.1 --out FOLDER [--previous LIST]

Writes to the out folder:
  FireAndManoeuvre-files.txt   the list of this version's files (also copied into the package, as what is installed)
  <sha256>                     each file that no earlier release holds yet, named by its checksum
"""
import argparse
import hashlib
import pathlib
import re
import shutil
import sys

LIST = 'FireAndManoeuvre-files.txt'
KINDS = {'.exe', '.dll', '.txt', '.md', '.jpg', '.png', '.bin', '.ttf', '.otf', '.json'}


def allowed(path):  # (a first check; the updater's own rules are in Core/Tools/Updater/UpdateList.h)
    low = path.lower()
    return (re.fullmatch(r'[0-9A-Za-z._+ /-]{1,160}', path) and (pathlib.PurePosixPath(low).suffix in KINDS or low.startswith('fonts/license.')
            or low == 'generalsx.big') and low not in ('generals.exe', 'worldbuilder.exe'))


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--package', type=pathlib.Path, required=True)
    a.add_argument('--version', required=True)
    a.add_argument('--release', required=True)
    a.add_argument('--out', type=pathlib.Path, required=True)
    a.add_argument('--previous', type=pathlib.Path)
    a.add_argument('--start', default='FireAndManoeuvreZH.exe')
    o = a.parse_args()
    held = {}
    if o.previous and o.previous.exists():
        for line in o.previous.read_text(encoding='utf-8').splitlines():
            if line.startswith('file '):
                _, digest, _, release, _ = line.split(' ', 4)
                held[digest] = release
    o.out.mkdir(parents=True, exist_ok=True)
    lines, new, total = [], 0, 0
    for f in sorted(o.package.rglob('*')):
        path = f.relative_to(o.package).as_posix()
        if f.is_dir() or path == LIST or f.suffix.lower() == '.pdb':
            continue
        if not allowed(path):
            sys.exit(f'{path}: not a kind of file that may be sent out')
        data = f.read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        if digest not in held:
            held[digest] = o.release
            shutil.copyfile(f, o.out / digest)
            new += 1
            total += len(data)
        lines.append(f'file {digest} {len(data)} {held[digest]} {path}\n')
    if not any(line.endswith(f' {o.start}\n') for line in lines):
        sys.exit(f'{o.start} is not in the package')
    text = f'FireAndManoeuvre files 1\nversion {o.version}\nstart {o.start}\n' + ''.join(lines)
    for folder in (o.out, o.package):
        (folder / LIST).write_text(text, encoding='utf-8', newline='\n')
    print(f'{len(lines)} files, {new} of them new ({total / 1e6:.1f} MB)')


if __name__ == '__main__':
    main()
