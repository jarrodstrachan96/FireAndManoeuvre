# Menu pictures

Makes the photographs in `assets/menu-pictures`: one for each unit and building design, shown on the
build buttons and for the selected unit.

- `make_pictures.py` makes the pictures, shows them on a contact sheet and writes the game's files.
- `designs.json` holds, for each design: what the picture shows (`prompt`), where it stands
  (`place`), how closely it follows its guide (`strength`: higher is closer), another `seed` where the usual
  one gave a bad picture and, where needed, which
  part of a soldier's picture the game shows (`crop`).

## What it needs

- An Apple silicon Mac with Python and `mflux` 0.25.0 (this brings Pillow with it).
- The Z-Image-Turbo model for mflux (listed as Apache 2.0), already on the disk. Nothing is fetched.
- The guides: a 960 x 768 PNG render of each of our own models, named after its design
  (`avleopard.png`). Never use pictures from the original game. What is behind the model stays much as
  it is, so a ship's guide needs water there, not sky.

## Steps

```bash
# 1. See what would be made
python3 scripts/tooling/menu-pictures/make_pictures.py --guides GUIDES --out OUT --dry-run
# 2. Make it: 20 to 55 seconds a picture. Stop it at any time; the same command carries on
caffeinate -i nice -n 15 python3 scripts/tooling/menu-pictures/make_pictures.py --guides GUIDES --out OUT --model MODEL
# 3. Look through the result
python3 scripts/tooling/menu-pictures/make_pictures.py --out OUT --sheet sheet.png
# 4. Write the game's files into assets/menu-pictures
python3 scripts/tooling/menu-pictures/make_pictures.py --out OUT --pack
```

To make a picture again, delete its PNG in `OUT`, change its entry in `designs.json` and repeat
step 2. Progress and failures are also written to `OUT/run.log`; a picture that fails is tried twice.

The guide must show what the unit is for, or the picture will not. Paint in what a render of the model
lacks: a gun the game mounts as a separate part, a laser beam, flames at a muzzle, a medical sign (white
on green; a red cross on white is protected).

The six pictures that set the style (`avhummer`, `abpwrplant`, `airngr_skn`, `nvovrlrd`,
`nicnsc_skn`, `uirgrd_skn`) are finished and not in `designs.json`.
