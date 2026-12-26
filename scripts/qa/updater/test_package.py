#!/usr/bin/env python3
# GeneralsX @feature Jarrod Strachan 24/12/2026 Tries a whole Windows package: what is in it, the updater with it, and the start of the game
"""test_package.py PACKAGE.zip PICTURE_FOLDER [without-vulkan]      (on Windows)

There is no game data here. So the game can only get as far as opening its window and starting the graphics driver, and then has
to say what is wrong. That still shows that nothing is missing which it needs to run.

without-vulkan: only the start, on a computer that has no Vulkan yet.
"""
import ctypes
import ctypes.wintypes as w
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import time
import uuid
import zipfile

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from test_updater import LIST, UP_TO_DATE, UPDATED, Server  # noqa: E402

GAME = 'FireAndManoeuvreZH.exe'
NEEDED = [GAME, 'PlayFireAndManoeuvre.exe', 'SDL3.dll', 'vcruntime140.dll', 'msvcp140.dll', 'fonts/LICENSE.barlow',
          'upscaler/FamUpscaler.bin', 'LICENSE-FireAndManoeuvre.md', 'LICENSE-libraries.txt']
REPORTED = 0x0FAD0001  # CrashNote.h
good = bad = 0


def check(what, ok, more=''):
    global good, bad
    print(('ok    ' if ok else 'FAIL  ') + what + (f'\n      {more}' if more and not ok else ''), flush=True)
    good, bad = good + bool(ok), bad + (not ok)


def windows_of(pid):
    """The windows of a process, with the words in them"""
    user, found = ctypes.windll.user32, []
    kind = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)

    def text(h):
        n = ctypes.create_unicode_buffer(2000)
        user.GetWindowTextW(h, n, 2000)
        return n.value

    def one(h, _):
        owner = w.DWORD()
        user.GetWindowThreadProcessId(h, ctypes.byref(owner))
        if owner.value == pid and user.IsWindowVisible(h):
            words = [text(h)]
            user.EnumChildWindows(h, kind(lambda c, _: words.append(text(c)) or True), 0)
            found.append((h, [x for x in words if x]))
        return True

    user.EnumWindows(kind(one), 0)
    return found


def fonts(folder):
    """The names in render2dsentence.cpp that Windows has to know our fonts by"""
    gdi, user = ctypes.WinDLL('gdi32'), ctypes.WinDLL('user32')
    gdi.CreateFontW.restype = gdi.CreateCompatibleDC.restype = gdi.SelectObject.restype = ctypes.c_void_p
    gdi.CreateFontW.argtypes = [ctypes.c_int] * 5 + [w.DWORD] * 8 + [w.LPCWSTR]
    gdi.CreateCompatibleDC.argtypes, gdi.SelectObject.argtypes = [ctypes.c_void_p], [ctypes.c_void_p] * 2
    gdi.GetTextFaceW.argtypes = [ctypes.c_void_p, ctypes.c_int, w.LPWSTR]
    del user
    for file, face in (('barlowmedium', 'Barlow Medium'), ('barlowsemibold', 'Barlow SemiBold'),
                       ('barlowcondensedsemibold', 'Barlow Condensed SemiBold')):
        n = gdi.AddFontResourceExW(str(folder / 'fonts' / (file + '.ttf')), 0x10, None)
        dc = gdi.CreateCompatibleDC(None)
        gdi.SelectObject(dc, gdi.CreateFontW(-20, 0, 0, 0, 400, 0, 0, 0, 1, 0, 0, 4, 2, face))
        got = ctypes.create_unicode_buffer(64)
        gdi.GetTextFaceW(dc, 64, got)
        check(f'Windows knows the font {face}', n > 0 and got.value == face, f'it took {got.value}')


def start_game(folder, pictures, name, extra, seconds=90, more=None):
    """Starts the game as a player would and watches it until it opens a message, ends, or time is up"""
    env = {**os.environ, **({'GENERALSX_GRAPHICS_DRIVER': extra} if extra else {}), **(more or {})}
    out = pictures / f'{name}.txt'
    with open(out, 'wb') as f:
        p = subprocess.Popen([str(folder / GAME), '-win'], cwd=folder, stdout=f, stderr=subprocess.STDOUT, env=env)
        begun, seen, message = time.time(), set(), []
        while p.poll() is None and time.time() - begun < seconds and not message:
            time.sleep(0.2)
            for h, words in windows_of(p.pid):
                seen.update(words[:1])
                if len(words) > 1:
                    message = words
        took = time.time() - begun
        window = 0
        if p.poll() == REPORTED:  # then another program shows what there is to say
            find = ctypes.windll.user32.FindWindowW
            find.restype, find.argtypes = w.HWND, [w.LPCWSTR, w.LPCWSTR]
            for _ in range(50):
                window = find(None, 'Fire & Manoeuvre')
                if window:
                    seen.add('Fire & Manoeuvre')
                    time.sleep(1)
                    break
                time.sleep(0.2)
        subprocess.run(['powershell', '-NoProfile', '-Command',
                        'Add-Type -AssemblyName System.Windows.Forms,System.Drawing; $b=[Windows.Forms.Screen]::PrimaryScreen.Bounds;'
                        '$i=New-Object Drawing.Bitmap $b.Width,$b.Height; [Drawing.Graphics]::FromImage($i).CopyFromScreen(0,0,0,0,$i.Size);'
                        f"$i.Save('{pictures / name}.png')"], check=False)
        if window:
            ctypes.windll.user32.PostMessageW(w.HWND(window), 0x0010, 0, 0)  # (closed again)
            time.sleep(1)
        code = p.poll()
        if code is None:
            p.kill()
            p.wait()
    said = out.read_text(errors='replace')
    print(f'--- {name}: {took:.0f} s, exit code {code}, windows {sorted(seen)}, message {message}')
    print('\n'.join('      ' + line[:220] for line in said.splitlines()[:60]), flush=True)
    return said, seen, message, code


def documents(folder=None):
    """Where Windows says the player's documents are; with a folder: they are there from now on"""
    shell = ctypes.windll.shell32
    known = (ctypes.c_byte * 16).from_buffer_copy(uuid.UUID('FDD39AD0-238F-46AF-ADB4-6C85480369C7').bytes_le)
    if folder is not None:
        if shell.SHSetKnownFolderPath(ctypes.byref(known), 0, None, ctypes.c_wchar_p(str(folder))) != 0:
            raise OSError('the documents folder cannot be moved')
        return folder
    path = ctypes.c_wchar_p()
    shell.SHGetKnownFolderPath(ctypes.byref(known), 0, None, ctypes.byref(path))
    return pathlib.Path(path.value)


def languages(folder, root, pictures):
    """A player whose name, and so the documents folder, has letters that this Windows has no code page for"""
    theirs, before = root / 'José 日本語 Іван', documents()
    game = theirs / 'Zero Hour é中文'
    shutil.copytree(folder, game)
    try:
        documents(theirs)
        said, _, message, code = start_game(game, pictures, 'languages', '', more={'FAM_PRETEND_GRAPHICS': 'basic'})
    finally:
        documents(before)
    check('letters of any language: the game starts from there', 'SDL3 window initialized cleanly' in said and (bool(message) or code is not None))
    made = [d.name for d in theirs.iterdir() if d != game]
    check('letters of any language: its folder is made there', len(made) == 1, f'there are {made}')


def main():
    package, pictures = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
    pictures.mkdir(parents=True, exist_ok=True)
    root = pathlib.Path(tempfile.mkdtemp(prefix='fam package '))
    made = root / 'made'
    with zipfile.ZipFile(package) as z:
        z.extractall(made)
    if sys.argv[3:] == ['without-vulkan']:
        starts(made, pictures, [('none', '', 'd3d11', {})])
        return done()
    names = {f.relative_to(made).as_posix(): f.stat().st_size for f in made.rglob('*') if f.is_file()}
    print(f'{len(names)} files, {sum(names.values()) / 1e6:.0f} MB')
    for n in sorted(names):
        if '/' not in n:
            print(f'      {names[n]:12,}  {n}')
    lower = {n.lower() for n in names}
    for n in NEEDED:
        check(f'{n} is there', n.lower() in lower)
    check('147 menu pictures', sum(n.startswith('menu-pictures/') for n in names) == 147)
    check('nothing of the original game', not [n for n in names if n.lower().endswith(('.w3d', '.ini', '.map', '.bik', '.wnd')) or
                                               (n.lower().endswith('.big') and n != 'generalsx.big')])

    offer = root / 'offer'
    r = subprocess.run([sys.executable, str(HERE.parents[1] / 'tooling/release/make_update.py'), '--package', str(made), '--version', '1.0',
                        '--release', 'v1.0', '--out', str(offer)], capture_output=True, text=True)
    check('the list for the updater can be made', r.returncode == 0, r.stdout + r.stderr)
    print('      ' + r.stdout.strip())
    server = Server()
    for f in offer.iterdir():
        server.files[('/latest/download/' if f.name == LIST else '/download/v1.0/') + f.name] = f.read_bytes()

    folder = root / 'Zero Hour'
    folder.mkdir()
    (folder / 'INIZH.big').write_bytes(b'stands for the original game')
    shutil.copy(made / 'PlayFireAndManoeuvre.exe', folder)

    def update():
        return subprocess.run([str(folder / 'PlayFireAndManoeuvre.exe'), '--quiet', '--no-start', '--source', server.address, '--folder', str(folder)],
                              stdout=subprocess.PIPE, timeout=300).returncode

    wanted = {n: (made / n).read_bytes() for n in names if not n.lower().endswith('.pdb')}

    def complete():
        return [n for n, d in wanted.items() if not (folder / n).is_file() or (folder / n).read_bytes() != d]

    begun = time.time()
    code = update()
    check('the updater installs the whole package', code == UPDATED and not complete(), f'exit code {code}, wrong: {complete()[:5]}')
    print(f'      in {time.time() - begun:.0f} s')
    check('then it is up to date', update() == UP_TO_DATE)
    (folder / GAME).write_bytes(b'damaged')
    (folder / 'SDL3.dll').unlink()
    check('it repairs a damaged game', update() == UPDATED and not complete())
    check('the original data is untouched', (folder / 'INIZH.big').read_bytes() == b'stands for the original game')
    (folder / 'INIZH.big').unlink()

    fonts(folder)
    starts(folder, pictures, (('best', '', 'enhanced', {}), ('d3d11', 'd3d11', 'd3d11', {}),
                              ('old', '', 'd3d11', {'FAM_PRETEND_GRAPHICS': 'basic'})))
    languages(folder, root, pictures)
    return done()


def done():
    print(f'{good} good, {bad} bad')
    return bad != 0


def starts(folder, pictures, ways):
    for name, driver, title, more in ways:
        said, seen, message, code = start_game(folder, pictures, name, driver, more=more)
        if title == 'enhanced' or driver:
            check(f'{name}: nothing to explain', 'not all of the graphics' not in said)
        else:
            check(f'{name}: it says why the graphics are reduced', 'INFO: not all of the graphics: ' in said and 'Vulkan' in said.split('not all of the graphics: ')[1].split('\n')[0])
        check(f'{name}: the game opens its window', 'SDL3 window initialized cleanly' in said)
        check(f'{name}: with the graphics driver {title}', f'INFO: graphics driver: {title}' in said)
        check(f'{name}: under our own name', any('Fire & Manoeuvre' in x for x in seen) and not any('Command' in x for x in seen), str(seen))
        check(f'{name}: nothing that it needs is missing', code not in (0xC0000135, 0xC0000139, 0xC000007B, -1073741515, -1073741511), str(code))
        check(f'{name}: without the data it says so or ends', bool(message) or code is not None, 'it hangs')
        if code == REPORTED:
            reports = pathlib.Path(os.environ['LOCALAPPDATA'], 'FireAndManoeuvre', 'Crash reports')
            check(f'{name}: and there is a report to send in', any(reports.glob('*.zip')))
            print((reports / 'last report.txt').read_text(encoding='utf-8', errors='replace')[:3000], flush=True)


if __name__ == '__main__':
    sys.exit(main())
