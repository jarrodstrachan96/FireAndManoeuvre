#!/usr/bin/env python3
# GeneralsX @feature Jarrod Strachan 26/12/2026 Reads a player's crash report from Windows
"""read_crash_report.py REPORT.zip|report.txt [SYMBOLS_FOLDER]

Prints the report with the functions and lines that its addresses in the game stand for. Their names are kept with each version
in the source repository (publish_windows_update.sh); they are fetched once with gh, or taken from a folder that holds the
version's FireAndManoeuvreZH.exe and .pdb.
"""
import bisect
import os
import pathlib
import re
import struct
import subprocess
import sys
import zipfile

REPO = os.environ.get('FAM_SOURCE_REPO', 'jarrodstrachan96/fire-and-manoeuvre')
KEPT = pathlib.Path.home() / 'Library/Caches/FireAndManoeuvre/symbols'
PLACE = re.compile(r'FireAndManoeuvreZH\.exe\+0x([0-9a-f]+)', re.I)


def u16(b, at):
    return struct.unpack_from('<H', b, at)[0]


def u32(b, at):
    return struct.unpack_from('<I', b, at)[0]


def text(b, at):
    return b[at:b.index(b'\0', at)].decode('utf-8', 'replace')


class Symbols:
    """Functions and lines from a .pdb (its layout: https://llvm.org/docs/PDB/index.html)"""

    def __init__(self, exe, pdb):
        self.sections = self.read_sections(exe.read_bytes()[:4096])
        self.data = pdb.read_bytes()
        if not self.data.startswith(b'Microsoft C/C++ MSF 7.00\r\n\x1aDS'):
            sys.exit(f'{pdb} is not a .pdb')
        self.block = u32(self.data, 32)
        size, at = u32(self.data, 44), u32(self.data, 52) * self.block
        directory = self.gather([u32(self.data, at + 4 * i) for i in range(-(-size // self.block))], size)
        sizes = [u32(directory, 4 + 4 * i) for i in range(u32(directory, 0))]
        self.streams, at = [], 4 + 4 * len(sizes)
        for size in sizes:
            size = 0 if size == 0xFFFFFFFF else size
            count = -(-size // self.block)
            self.streams.append(([u32(directory, at + 4 * i) for i in range(count)], size))
            at += 4 * count
        self.names = self.stream(self.named('/names'))
        self.functions, self.lines = [], []
        self.read_modules()
        self.functions.sort()
        self.lines.sort()

    @staticmethod
    def read_sections(head):
        pe = u32(head, 60)
        first = pe + 24 + u16(head, pe + 20)
        return [u32(head, first + 40 * i + 12) for i in range(u16(head, pe + 6))]

    def gather(self, blocks, size):
        return b''.join(self.data[b * self.block:(b + 1) * self.block] for b in blocks)[:size]

    def stream(self, index):
        return self.gather(*self.streams[index])

    def named(self, name):
        info = self.stream(1)
        words = info[32:32 + u32(info, 28)]
        at = 32 + len(words)
        count = u32(info, at)
        at += 8
        for _ in range(2):  # (which places of the table are taken, and which were given up)
            at += 4 + 4 * u32(info, at)
        for i in range(count):
            if text(words, u32(info, at + 8 * i)) == name:
                return u32(info, at + 8 * i + 4)
        sys.exit(f'the .pdb has no {name}')

    def place(self, section, offset):
        return self.sections[section - 1] + offset if 0 < section <= len(self.sections) else None

    def read_modules(self):
        dbi = self.stream(3)
        at, end = 64, 64 + u32(dbi, 24)
        while at < end:
            index, symbols, c11, c13 = u16(dbi, at + 34), u32(dbi, at + 36), u32(dbi, at + 40), u32(dbi, at + 44)
            after = dbi.index(b'\0', dbi.index(b'\0', at + 64) + 1) + 1
            at = (after + 3) & ~3
            if index != 0xFFFF:
                module = self.stream(index)
                self.read_functions(module[:symbols])
                self.read_lines(module[symbols + c11:symbols + c11 + c13])

    def read_functions(self, b):
        at = 4
        while at + 4 <= len(b):
            if u16(b, at + 2) in (0x110F, 0x1110, 0x1146, 0x1147):  # S_LPROC32, S_GPROC32 and their _ID kinds
                start = self.place(u16(b, at + 36), u32(b, at + 32))
                if start is not None:
                    self.functions.append((start, u32(b, at + 16), text(b, at + 39)))
            at += 2 + u16(b, at)

    def read_lines(self, b):
        parts, at = [], 0
        while at + 8 <= len(b):
            size = u32(b, at + 4)
            parts.append((u32(b, at), b[at + 8:at + 8 + size]))
            at += 8 + ((size + 3) & ~3)
        files = next((p for kind, p in parts if kind == 0xF4), b'')
        for kind, p in parts:
            if kind != 0xF2:
                continue
            start, size, at = self.place(u16(p, 4), u32(p, 0)), u32(p, 8), 12
            while start is not None and at + 12 <= len(p):
                file, count, whole = u32(p, at), u32(p, at + 4), u32(p, at + 8)
                for i in range(count):
                    self.lines.append((start + u32(p, at + 12 + 8 * i), u32(p, at + 16 + 8 * i) & 0xFFFFFF, u32(files, file), start + size))
                at += whole

    def at(self, address):
        i = bisect.bisect_right(self.functions, (address, 1 << 32, '')) - 1
        name = self.functions[i][2] if i >= 0 and address < self.functions[i][0] + self.functions[i][1] else None
        i = bisect.bisect_right(self.lines, (address, 1 << 32, 0, 0)) - 1
        if i >= 0 and address < self.lines[i][3]:
            file = re.sub(r'^[A-Za-z]:/a/[^/]+/[^/]+/', '', text(self.names, 12 + self.lines[i][2]).replace('\\', '/'))
            return f'{name or "?"}  {file}:{self.lines[i][1]}'
        return name


def symbols_of(version):
    folder = KEPT / version
    if not (folder / 'FireAndManoeuvreZH.pdb').exists():
        folder.mkdir(parents=True, exist_ok=True)
        env = {k: v for k, v in os.environ.items() if k not in ('GITHUB_TOKEN', 'GH_TOKEN')}
        got = subprocess.run(['gh', 'release', 'download', f'symbols-{version}', '--repo', REPO, '--pattern', 'symbols.zip', '--clobber', '--dir', str(folder)],
                             env=env, check=False)
        if got.returncode != 0:
            sys.exit(f'No symbols are kept of version {version}.')
        with zipfile.ZipFile(folder / 'symbols.zip') as z:
            for name in ('FireAndManoeuvreZH.exe', 'FireAndManoeuvreZH.pdb'):
                z.extract(name, folder)
        (folder / 'symbols.zip').unlink()
    return folder


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    path = pathlib.Path(sys.argv[1])
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            report = z.read('report.txt').decode('utf-8', 'replace')
    else:
        report = path.read_text(encoding='utf-8', errors='replace')
    version = re.search(r'^\s*version\s+([0-9]+(?:\.[0-9]+){1,3})\s*$', report, re.M)
    if len(sys.argv) == 2 and not version:
        sys.exit(report + '\nThe report does not say which version it is from.')
    folder = pathlib.Path(sys.argv[2]) if len(sys.argv) == 3 else symbols_of(version.group(1))
    symbols = Symbols(folder / 'FireAndManoeuvreZH.exe', folder / 'FireAndManoeuvreZH.pdb')
    first = True
    for line in report.splitlines():
        print(line)
        if line and not line.startswith(' '):
            first = True  # (a new list: its first address is where it was, the others are where it would go on)
        for place in PLACE.finditer(line):
            name = symbols.at(int(place.group(1), 16) - (0 if first else 1))
            if name:
                print('        = ' + name)
            first = False


if __name__ == '__main__':
    main()
