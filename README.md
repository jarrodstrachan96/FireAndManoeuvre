# Fire & Manoeuvre

A fan-made, modern engine for a classic real-time strategy game: new lighting, weather, water, smoke, models and menus, for
Windows and for Macs with Apple silicon. It runs with your own copy of Zero Hour, and is built on the source code that Electronic
Arts released under the GNU General Public License.

This place holds the Windows version and the files for its automatic updates.

**You need your own copy of the game.** Nothing of the original game is here: no maps, sounds, models or pictures.

## Installing on Windows

1. Get [`PlayFireAndManoeuvre.exe`](../../releases/latest/download/PlayFireAndManoeuvre.exe) from the [latest release](../../releases/latest).
2. Put it into the folder of your own Zero Hour installation, the one with `INIZH.big` in it.
3. Start it there. It gets everything else, and from then on you always start the game with it.

It needs 64-bit Windows 10 or later. All of the new graphics need a graphics card and driver with Vulkan 1.3; without that the
game falls back to a plainer picture through Direct3D, and tells you so.

Windows may say that it does not know the program, as it is not signed.

## How updates work

`PlayFireAndManoeuvre.exe` looks here for a list of the newest version's files and their checksums, gets only the files that differ,
and checks each one before it is used. Either all of them are swapped or none, and none of the original game's files are touched.
Without a connection the game just starts. Nothing about you or your computer is sent. What it did is in
`%LOCALAPPDATA%\FireAndManoeuvre\Logs\updater.log`.

## If the game crashes

A window says so, and a report is saved on your computer. **Send the report in** opens a page here with the details filled in, and
the folder with the file: drag it onto the page and press *Create*. That page is public and needs a free GitHub account. **Only show
me the file** is there if you would rather hand it on in another way.

Nothing is sent unless you do it. The report says where in the program it stopped, what the game was doing, and what kind of
computer it is. Your name, your computer's name, addresses and the names of your folders are taken out of it; **Show me what is in
it** lets you read it first. The last ten reports are in `%LOCALAPPDATA%\FireAndManoeuvre\Crash reports`.

If something is wrong but nothing crashed, [tell us here](../../issues).

## Source code of the updater

It is in the [updater](updater) folder, with the part that writes the reports:

```
cmake -S updater -B build -A x64
cmake --build build --config Release
python updater/test_updater.py build/Release/PlayFireAndManoeuvre.exe
python updater/test_crash.py build/Release/PlayFireAndManoeuvre.exe build/Release/fam_crash_test.exe pictures
```

## Licence

GNU General Public License, version 3 or later, with the additional terms in [LICENSE.md](LICENSE.md).

Fire & Manoeuvre is made by fans. It is not connected with or endorsed by Electronic Arts.
