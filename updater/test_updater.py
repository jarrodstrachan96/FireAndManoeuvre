#!/usr/bin/env python3
# GeneralsX @feature Jarrod Strachan 24/12/2026 Tries the Windows updater against a web server on this computer
"""test_updater.py PlayFireAndManoeuvre.exe [--through wine]

--through runs it by another program (Wine, CrossOver), where files are not locked as on Windows; those tests are left out then.
No game data is needed: the files are made up.
"""
import argparse
import hashlib
import http.server
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import threading

LIST = 'FireAndManoeuvre-files.txt'
UP_TO_DATE, FAILED, SKIPPED, NO_GAME, RUNNING, UPDATED = 0, 1, 2, 3, 4, 10


class Server:
    """Answers like GitHub: every download is first sent on to another address"""

    def __init__(self):
        self.files, self.asked, self.short = {}, [], set()
        outer = self

        class Handler(http.server.BaseHTTPRequestHandler):
            def do_GET(self):
                if not self.path.startswith('/held/'):
                    self.send_response(302)
                    self.send_header('Location', '/held' + self.path)
                    self.send_header('Content-Length', '0')
                    self.end_headers()
                    return
                path = self.path[len('/held'):]
                outer.asked.append(path)
                data = outer.files.get(path)
                self.send_response(200 if data is not None else 404)
                data = data or b''
                self.send_header('Content-Length', str(len(data)))
                self.end_headers()
                if path in outer.short:
                    self.wfile.write(data[:len(data) // 2])
                    self.wfile.flush()
                    self.connection.close()
                else:
                    self.wfile.write(data)

            def log_message(self, *_):
                pass

        self.server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
        self.address = f'http://127.0.0.1:{self.server.server_port}/'
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def offer(self, version, files, extra='', start='FireAndManoeuvreZH.exe'):
        text = f'FireAndManoeuvre files 1\nversion {version}\nstart {start}\n'
        for path, data in files.items():
            digest = hashlib.sha256(data).hexdigest()
            text += f'file {digest} {len(data)} v{version} {path}\n'
            self.files[f'/download/v{version}/{digest}'] = data
        self.files['/latest/download/' + LIST] = (text + extra).encode()
        self.asked.clear()
        self.short.clear()


class Test:
    def __init__(self, program, through):
        self.program, self.through = program, through
        self.server, self.good, self.bad = Server(), 0, 0
        self.root = pathlib.Path(tempfile.mkdtemp(prefix='fam updater '))

    def folder(self, name, files):
        f = self.root / name
        f.mkdir()
        self.put(f, files)
        return f

    @staticmethod
    def put(folder, files):
        for path, data in files.items():
            (folder / path).parent.mkdir(parents=True, exist_ok=True)
            (folder / path).write_bytes(data)

    def run(self, folder, *more, source=None, program=None):
        where = str(folder)
        if self.through:
            where = 'Z:' + where.replace('/', '\\')
        self.server.asked.clear()
        command = ([self.through] if self.through else []) + [str(program or self.program), '--quiet', '--source', source or self.server.address,
                                                              '--folder', where, *(more or ['--no-start'])]
        r = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=120)
        self.said = r.stdout.decode(errors='replace').strip()
        return r.returncode

    def check(self, what, ok):
        print(('ok    ' if ok else 'FAIL  ') + what + ('' if ok else f'\n      it said: {self.said}'))
        self.good, self.bad = self.good + bool(ok), self.bad + (not ok)

    def same(self, folder, files):
        return all((folder / p).is_file() and (folder / p).read_bytes() == d for p, d in files.items())

    def tidy(self, folder):
        w = folder / 'FamUpdate'
        return not (w / 'swap.txt').exists() and not (w / 'new').exists() and not (w / 'next').exists() and not list(w.glob('old-*'))

    def everything(self):
        s = self.server
        game = os.urandom(3_000_000)
        one = {'FireAndManoeuvreZH.exe': game, 'SDL3.dll': b'sdl one', 'fonts/barlow medium.ttf': b'font', 'fonts/LICENSE.barlow': b'licence',
               'menu-pictures/a.jpg': b'a' * 5000, 'menu-pictures/b.jpg': b'a' * 5000, 'upscaler/FamUpscaler.bin': b'model', 'msvcp140.dll': b'ours'}
        theirs = {'INIZH.big': b'original data', 'Generals.exe': b'original program', 'Data/x.ini': b'original'}

        f = self.folder('elsewhere', {'photo.jpg': b'x'})
        s.offer('1.0', one)
        self.check('a folder without the game is left alone', self.run(f) == NO_GAME and [p.name for p in f.iterdir()] == ['photo.jpg'])

        f = self.folder('Zero Hour', {**theirs, 'msvcp140.dll': b'somebody else'})
        self.check('first installation', self.run(f) == UPDATED and self.same(f, one))
        self.check('the original game is untouched', self.same(f, theirs))
        self.check('a file that was there before is kept', self.same(f, {'FamUpdate/before/msvcp140.dll': b'somebody else'}))
        self.check('nothing is left lying around', self.tidy(f))
        self.check('the same content is fetched once', len(s.asked) == len(set(one.values())) + 1)
        self.check('up to date: nothing is fetched but the list', self.run(f) == UP_TO_DATE and len(s.asked) == 1)

        two = {**one, 'SDL3.dll': b'sdl two', 'menu-pictures/new/c.jpg': b'c'}
        del two['upscaler/FamUpscaler.bin'], two['menu-pictures/b.jpg']
        self.put(f, {'menu-pictures/b.jpg': b'changed by the player'})
        s.offer('1.1', two)
        self.check('a new version', self.run(f) == UPDATED and self.same(f, two))
        self.check('only what is new is fetched', len(s.asked) == 3)
        self.check('files that are no longer needed go', not (f / 'upscaler/FamUpscaler.bin').exists())
        self.check('but not if the player changed them', self.same(f, {'menu-pictures/b.jpg': b'changed by the player'}))
        self.check('the original game is still untouched', self.same(f, theirs) and self.tidy(f))

        self.put(f, {'SDL3.dll': b'damaged'})
        (f / 'fonts/barlow medium.ttf').unlink()
        self.check('damaged and missing files are put right', self.run(f) == UPDATED and self.same(f, two))

        three = {**two, 'SDL3.dll': b'sdl three' * 1000, 'z.dll': b'z three'}
        s.offer('1.2', three)
        address = '/download/v1.2/' + hashlib.sha256(three['SDL3.dll']).hexdigest()
        s.files[address] = b'x' * len(three['SDL3.dll'])
        self.check('a wrong download changes nothing', self.run(f) == FAILED and self.same(f, two) and not (f / 'z.dll').exists())
        s.files[address] = three['SDL3.dll'] + b'more'
        self.check('nor does one that is too long', self.run(f) == FAILED and self.same(f, two))
        s.files[address] = three['SDL3.dll']
        s.short.add(address)
        self.check('nor one that breaks off', self.run(f) == FAILED and self.same(f, two))
        s.short.clear()
        del s.files[address]
        self.check('nor one that is not there', self.run(f) == FAILED and self.same(f, two))
        self.check('without a connection it goes on', self.run(f, source='http://127.0.0.1:9/') == FAILED and self.same(f, two))
        self.check('addresses that are not safe are refused', self.run(f, source='http://example.com/') == FAILED and 'https' in self.said)

        digest = hashlib.sha256(b'bad').hexdigest()
        for path in ('../outside.txt', 'a/../../outside.txt', 'C:/outside.txt', '/outside.txt', 'a\\..\\..\\outside.txt', 'INIZH.big', 'generals.exe',
                     'Data/x.ini', 'con.txt', 'x.txt.', 'x.txt:hidden', 'x.bat', 'FamUpdate/../../outside.txt', '.hidden.txt'):
            s.offer('1.3', two, f'file {digest} 3 v1.3 {path}\n')
            s.files[f'/download/v1.3/{digest}'] = b'bad'
            self.check(f'a list with "{path}" is refused', self.run(f) == FAILED and self.same(f, {**two, **theirs}) and len(s.asked) == 1)
        self.check('nothing was written outside', not (self.root / 'outside.txt').exists() and not (self.root.parent / 'outside.txt').exists())
        s.files['/latest/download/' + LIST] = b'<html>sign in to this network</html>'
        self.check('a page in place of the list is refused', self.run(f) == FAILED and self.same(f, two))

        # A power cut in the middle of a swap: SDL3.dll was moved away and replaced, z.dll was put there new, no connection now
        self.put(f, {'FamUpdate/swap.txt': b'old-77\nhad SDL3.dll\nnew z.dll\nhad fonts/barlow medium.ttf\n', 'FamUpdate/old-77/0': b'sdl two',
                     'SDL3.dll': b'half', 'z.dll': b'z'})
        self.check('a swap that was broken off is undone, without a connection too',
                   self.run(f, source='http://127.0.0.1:9/') == FAILED and self.same(f, two) and not (f / 'z.dll').exists()
                   and not (f / 'FamUpdate/swap.txt').exists())
        s.offer('1.2', three)
        self.check('and the next update works', self.run(f) == UPDATED and self.same(f, three) and self.tidy(f))

        # The updater replaces itself while it runs
        own = self.program.read_bytes()
        self.put(f, {'PlayFireAndManoeuvre.exe': own})
        four = {**three, 'PlayFireAndManoeuvre.exe': own + b'\0' * 64}
        s.offer('1.4', four)
        self.check('it can replace itself', self.run(f, program=f / 'PlayFireAndManoeuvre.exe') == UPDATED and self.same(f, four))
        self.check('and the new one works', self.run(f, program=f / 'PlayFireAndManoeuvre.exe') == UP_TO_DATE and self.tidy(f))

        if not self.through:
            five = {**four, 'SDL3.dll': b'sdl five', 'a.dll': b'a', 'z.dll': b'z five'}
            s.offer('1.5', five)
            with open(f / 'z.dll', 'rb'):  # (Python lets nobody move it meanwhile)
                self.check('a file in use: all stays as it was', self.run(f) == FAILED and self.same(f, four) and not (f / 'a.dll').exists()
                           and not (f / 'FamUpdate/swap.txt').exists())
            with open(f / 'FireAndManoeuvreZH.exe', 'rb'):
                self.check('nothing is changed while the game runs', self.run(f) == RUNNING and self.same(f, four))
            self.check('afterwards it is', self.run(f) == UPDATED and self.same(f, five))

            # A virus scanner that looks at the journal just when it is to go
            held = {**five, 'a.dll': b'a held'}
            s.offer('1.5.1', held)
            journal, seen = f / 'FamUpdate/swap.txt', []

            def hold():
                for _ in range(20000):
                    try:
                        with open(journal, 'rb'):
                            seen.append(1)
                            threading.Event().wait(1.5)
                            return
                    except OSError:
                        threading.Event().wait(0.001)
            other = threading.Thread(target=hold)
            other.start()
            code = self.run(f)
            other.join()
            self.check('a journal that something holds on to for a moment does no harm', code == UPDATED and seen and self.same(f, held) and self.tidy(f))
            five = held

            shell = pathlib.Path(os.environ['SystemRoot'], 'System32', 'cmd.exe').read_bytes()
            six = {**five, 'FireAndManoeuvreZH.exe': shell}
            s.offer('1.6', six)
            code = self.run(f, '/c', 'echo', 'two words', '>', 'started.txt')
            for _ in range(50):
                if (f / 'started.txt').exists() and (f / 'started.txt').stat().st_size:
                    break
                threading.Event().wait(0.1)
            self.check('then the game starts, in its folder and with its options',
                       code == UPDATED and (f / 'started.txt').exists() and b'two words' in (f / 'started.txt').read_bytes())

        print(f'{self.good} good, {self.bad} bad')
        shutil.rmtree(self.root, ignore_errors=True)
        return self.bad


if __name__ == '__main__':
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('program', type=pathlib.Path)
    a.add_argument('--through')
    o = a.parse_args()
    sys.exit(1 if Test(o.program.resolve(), o.through).everything() else 0)
