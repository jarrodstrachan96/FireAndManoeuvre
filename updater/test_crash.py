#!/usr/bin/env python3
# GeneralsX @feature Jarrod Strachan 26/12/2026 Tries the crash reports of the Windows game: crashes in every way we know
"""test_crash.py PlayFireAndManoeuvre.exe fam_crash_test.exe [PICTURE_FOLDER]      (on Windows)"""
import ctypes
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import time
import zipfile

REPORTED = 0x0FAD0001
FOLDER = pathlib.Path(os.environ['LOCALAPPDATA'], 'FireAndManoeuvre', 'Crash reports')
LOGS = pathlib.Path(os.environ['LOCALAPPDATA'], 'FireAndManoeuvre', 'Logs')
# how it crashes: the game's exit code (None: whatever Windows says), the code in the report, words that have to be in it
WAYS = {
    'read': (REPORTED, '0xC0000005', ['writing address 0x0', 'used memory that is not there']),
    'divide': (REPORTED, '0xC0000094', ['divided by zero']),
    'stack': (REPORTED, '0xC00000FD', ['stack overflow']),
    'throw': (REPORTED, '', ['LAST ERRORS THROWN']),
    'abort': (REPORTED, '0xE0FAD001', ['(abort)']),
    'pure': (REPORTED, '0xE0FAD001', ['pure virtual call']),
    'parameter': (REPORTED, '0xE0FAD001', ['C library']),
    'heap': (None, '0xC0000374', ['heap corruption']),
    'thread': (REPORTED, '0xC0000005', ['used memory that is not there']),
    'giveup': (REPORTED, '0xE0FAD001', ['it said: a file is missing: <home>\\x.ini', 'LAST ERRORS THROWN']),
    'failfast': (None, '0xC0000409', ['safety check']),
    'killed': (1, '0x00000001', ['ended from outside']),
}
good = bad = 0


def check(what, ok, more=''):
    global good, bad
    print(('ok    ' if ok else 'FAIL  ') + what + (f'\n      {more}' if more and not ok else ''), flush=True)
    good, bad = good + bool(ok), bad + (not ok)


def reports():
    return set(FOLDER.glob('FireAndManoeuvre-report-*.zip'))


def wait_for(before, seconds=30):
    end = time.time() + seconds
    while time.time() < end:
        if new := reports() - before:
            time.sleep(0.5)
            return sorted(new)
        time.sleep(0.1)
    return []


def main():
    updater, crasher = (pathlib.Path(p).resolve() for p in sys.argv[1:3])
    pictures = pathlib.Path(sys.argv[3]).resolve() if len(sys.argv) > 3 else None
    game = pathlib.Path(tempfile.mkdtemp(prefix='fam crash ')) / 'Zero Hour'
    game.mkdir()
    shutil.copy(updater, game / 'PlayFireAndManoeuvre.exe')
    shutil.copy(crasher, game / 'FireAndManoeuvreZH.exe')
    (game / 'INIZH.big').write_bytes(b'stands for the original game')
    (game / 'dbghelp.dll').write_bytes(b'the original game has an old one, which must not be used')
    LOGS.mkdir(parents=True, exist_ok=True)
    user, home, computer = os.environ['USERNAME'], os.environ['USERPROFILE'], os.environ['COMPUTERNAME']
    (LOGS / 'models.log').write_text(f'a line\nread {home}\\Maps\\one.map for {user} on {computer}, 192.168.1.20:8088, somebody@example.com\nlast line\n')
    (LOGS / 'options-clicks.log').write_text('not one of those that are taken')
    quiet = {**os.environ, 'FAM_REPORT_QUIET': '1'}
    private = [w for w in (user, computer, home, 'THE-SECRET-IN-MEMORY', '192.168.1.20', 'somebody@example.com', 'Somebody Else')]

    for way, (code, said, words) in WAYS.items():
        for old in reports():
            old.unlink()
        # As the player does: by the program that brings it up to date (here without a connection) and then starts it
        r = subprocess.run([str(game / 'PlayFireAndManoeuvre.exe'), '--source', 'http://127.0.0.1:9/', way], env=quiet, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=180)
        found = wait_for(set())
        check(f'{way}: there is one report', len(found) == 1, f'{len(found)}; exit code {r.returncode}; {r.stdout.decode(errors="replace")[-300:]}')
        if not found:
            continue
        with zipfile.ZipFile(found[0]) as z:
            check(f'{way}: the file is whole', z.testzip() is None and {'report.txt', 'logs/models.log'} <= set(z.namelist())
                  and 'logs/options-clicks.log' not in z.namelist(), str(z.namelist()))
            data = {n: z.read(n) for n in z.namelist()}
        text = data['report.txt'].decode()
        if way in ('read', 'throw', 'giveup'):
            print('\n'.join('      ' + x for x in text.splitlines()[:60]))
        told = said in text and all(w in text for w in words)
        if way == 'heap':  # (Windows notices the damage itself, or trips over it first)
            told = told or ('0xC0000005' in text and 'used memory that is not there' in text)
        check(f'{way}: it says what happened', told, text[:900])
        check(f'{way}: and on what computer', 'COMPUTER' in text and 'Windows    10.' in text)
        if way not in ('failfast', 'killed') and (way != 'heap' or 'WHERE IT WAS' in text):
            where = text.split('WHERE IT WAS\n')[1].split('\n\n')[0].splitlines() if 'WHERE IT WAS\n' in text else []
            check(f'{way}: and where', sum('FireAndManoeuvreZH.exe+0x' in x for x in where) >= 1 and len(where) >= 3, str(where))
            check(f'{way}: the map is named', 'Maps\\Test\\Test.map' in text and 'to be replaced' not in text)
            check(f'{way}: there is a dump', data.get('crash.dmp', b'')[:4] == b'MDMP', str(len(data.get('crash.dmp', b''))))
        for secret in private:
            low = secret.lower()
            hidden = [n for n, d in data.items() if low.encode() in d.lower() or low.encode('utf-16le') in d.lower()]
            check(f'{way}: nothing private ({secret[:4]}...)', not hidden, str(hidden))
        check(f'{way}: it is small', found[0].stat().st_size < 3_000_000, str(found[0].stat().st_size))

    # A game that ends as it should, and one that is started without the updater
    before = reports()
    subprocess.run([str(game / 'PlayFireAndManoeuvre.exe'), '--source', 'http://127.0.0.1:9/'], env=quiet, stdout=subprocess.DEVNULL, timeout=60)
    time.sleep(1)
    check('no report if nothing went wrong', reports() == before)
    code = subprocess.run([str(game / 'FireAndManoeuvreZH.exe'), 'read'], env=quiet, stdout=subprocess.DEVNULL, timeout=60).returncode
    check('a report without the updater having started it', len(wait_for(before)) == 1 and code == REPORTED, str(code))
    (game / 'PlayFireAndManoeuvre.exe').unlink()
    code = subprocess.run([str(game / 'FireAndManoeuvreZH.exe'), 'read'], env=quiet, stdout=subprocess.DEVNULL, timeout=60).returncode
    check('without that program it just ends', code & 0xFFFFFFFF == 0xC0000005, hex(code & 0xFFFFFFFF))
    shutil.copy(updater, game / 'PlayFireAndManoeuvre.exe')
    for i in range(14):
        (FOLDER / f'FireAndManoeuvre-report-20200101-0000{i:02}.zip').write_bytes(b'old')
    subprocess.run([str(game / 'FireAndManoeuvreZH.exe'), 'read'], env=quiet, stdout=subprocess.DEVNULL, timeout=60)
    time.sleep(3)
    check('only the last ten are kept', len(reports()) == 10, str(len(reports())))

    # The window
    if pictures:
        pictures.mkdir(parents=True, exist_ok=True)
        env = {k: v for k, v in os.environ.items() if k != 'FAM_REPORT_QUIET'}
        p = subprocess.Popen([str(game / 'FireAndManoeuvreZH.exe'), 'giveup'], env=env)
        user32, h = ctypes.windll.user32, 0
        for _ in range(200):
            if h := user32.FindWindowW('#32770', 'Fire & Manoeuvre'):
                break
            time.sleep(0.1)
        time.sleep(2)
        check('a window says so', h != 0)
        check('and the game is gone by then', p.poll() == REPORTED, str(p.poll()))
        subprocess.run(['powershell', '-NoProfile', '-Command',
                        'Add-Type -AssemblyName System.Windows.Forms,System.Drawing; $b=[Windows.Forms.Screen]::PrimaryScreen.Bounds;'
                        '$i=New-Object Drawing.Bitmap $b.Width,$b.Height; [Drawing.Graphics]::FromImage($i).CopyFromScreen(0,0,0,0,$i.Size);'
                        f"$i.Save('{pictures / 'crash-window'}.png')"], check=False)
        user32.PostMessageW(h, 0x10, 0, 0)
    print(f'{good} good, {bad} bad')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
