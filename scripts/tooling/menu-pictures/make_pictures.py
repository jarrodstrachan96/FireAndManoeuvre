#!/usr/bin/env python3
"""Makes the photographs for the build buttons and the selected unit (assets/menu-pictures).

Each picture starts from a render of our own model (its guide) and from the words in designs.json.
A run picks up where the last one stopped: designs with a finished picture in --out are skipped.

Usage:
  make_pictures.py --guides DIR --out DIR --dry-run            list what would be made
  make_pictures.py --guides DIR --out DIR --model DIR          make what is missing
  make_pictures.py --out DIR --sheet FILE.png                  a contact sheet to look through
  make_pictures.py --out DIR --pack [--pictures DIR]           write the game's files
Add --only NAME [NAME ...] to any of them for some of the designs only.
"""
import argparse
import json
import os
import sys
import time
from pathlib import Path

os.environ["HF_HUB_OFFLINE"] = "1"  # everything is read from --model; nothing is fetched

HERE = Path(__file__).resolve().parent
WIDTH, HEIGHT, STEPS, SEED = 960, 768, 9, 7
PACKED = 512  # the game's files are square and hold a picture 1.25 times as wide as it is high
SOLDIER_CROP = (150, 60, 850, 620)  # head to belt, with what the soldier carries
SHEET_CELL, SHEET_COLUMNS = (400, 320), 6
FLAT = 6.0  # a picture whose brightness varies less than this has come out empty


def read_designs(only):
    book = json.loads((HERE / "designs.json").read_text(encoding="utf-8"))
    designs = book["designs"]
    unknown = [name for name in only if name not in designs]
    if unknown:
        sys.exit("not in designs.json: " + " ".join(unknown))
    chosen = {name: designs[name] for name in (only or designs)}
    for design in chosen.values():
        design["words"] = f"{design['prompt']}, {book['places'][design['place']]}, {book['ending']}"
    return chosen


def picture_of(folder, name):
    return folder / f"{name}.png"


def make_one(model, design, guide, target):
    from PIL import Image, ImageStat

    unfinished = target.with_name(target.stem + ".part.png")
    unfinished.unlink(missing_ok=True)
    image = model.generate_image(
        seed=design.get("seed", SEED),
        prompt=design["words"],
        width=WIDTH,
        height=HEIGHT,
        num_inference_steps=STEPS,
        image_path=str(guide),
        image_strength=design["strength"],
    )
    image.save(path=str(unfinished), export_json_metadata=False)
    with Image.open(unfinished) as made:
        if ImageStat.Stat(made.convert("L")).stddev[0] < FLAT:
            raise RuntimeError("the picture came out empty")
    os.replace(unfinished, target)


def make(designs, guides, out, model_folder, dry_run):
    missing = [name for name in designs if not picture_of(guides, name).is_file()]
    waiting = [name for name in designs if name not in missing and not picture_of(out, name).is_file()]
    if dry_run:
        for name in waiting:
            design = designs[name]
            print(f"{name}  {design['kind']}  {design['strength']}\n    {design['words']}")
    print(f"{len(waiting)} to make, {len(designs) - len(waiting) - len(missing)} done, {len(missing)} without a guide", *missing)
    if dry_run or not waiting:
        return not missing

    out.mkdir(parents=True, exist_ok=True)
    with open(out / "run.log", "a", encoding="utf-8") as log:

        def note(text):
            line = time.strftime("%Y-%m-%d %H:%M:%S  ") + text
            print(line, flush=True)
            print(line, file=log, flush=True)

        from mflux.models.common.config.model_config import ModelConfig
        from mflux.models.z_image.variants.z_image import ZImage

        model = ZImage(model_config=ModelConfig.z_image_turbo(), model_path=str(model_folder))
        note(f"model loaded, {len(waiting)} to make")
        failed = []
        for number, name in enumerate(waiting, 1):
            for attempt in (1, 2):
                start = time.time()
                try:
                    make_one(model, designs[name], picture_of(guides, name), picture_of(out, name))
                    note(f"{number}/{len(waiting)} {name}  {time.time() - start:.0f} s")
                    break
                except Exception as problem:  # one bad picture must not end the night's run
                    note(f"{number}/{len(waiting)} {name}  attempt {attempt} failed: {problem!r}")
            else:
                failed.append(name)
        note("finished, " + (f"failed: {' '.join(failed)}" if failed else "none failed"))
    return not failed and not missing


def pack(designs, out, pictures):
    from PIL import Image

    pictures.mkdir(parents=True, exist_ok=True)
    count = 0
    for name, design in designs.items():
        source = picture_of(out, name)
        if not source.is_file():
            continue
        crop = design.get("crop") or (SOLDIER_CROP if design["kind"] == "soldier" else None)
        with Image.open(source) as image:
            image = image.convert("RGB")
            if crop:
                image = image.crop(tuple(crop))
            image = image.resize((PACKED, PACKED), Image.LANCZOS)
            image.save(pictures / f"{name}.jpg", quality=90, subsampling=0)
        count += 1
    print(f"{count} of {len(designs)} written to {pictures}")
    return count == len(designs)


def sheet(designs, folder, target):
    from PIL import Image, ImageDraw

    names = [name for name in designs if picture_of(folder, name).is_file()]
    if not names:
        sys.exit(f"no pictures in {folder}")
    wide, high = SHEET_CELL
    rows = -(-len(names) // SHEET_COLUMNS)
    page = Image.new("RGB", (wide * SHEET_COLUMNS, high * rows))
    pen = ImageDraw.Draw(page)
    for place, name in enumerate(names):
        at = (place % SHEET_COLUMNS * wide, place // SHEET_COLUMNS * high)
        with Image.open(picture_of(folder, name)) as image:
            page.paste(image.convert("RGB").resize(SHEET_CELL, Image.LANCZOS), at)
        pen.text((at[0] + 6, at[1] + 5), name, fill=(255, 255, 0), stroke_width=1, stroke_fill=(0, 0, 0))
    page.save(target)
    print(f"{len(names)} of {len(designs)} on {target}")
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, required=True, help="folder of the finished pictures (png)")
    parser.add_argument("--guides", type=Path, help="folder of the guide renders, 960 x 768 png by design name")
    parser.add_argument("--model", type=Path, help="folder of the Z-Image-Turbo model for mflux")
    parser.add_argument("--pictures", type=Path, default=HERE.parents[2] / "assets" / "menu-pictures", help="where --pack writes")
    parser.add_argument("--only", nargs="+", default=[], metavar="NAME", help="these designs only")
    step = parser.add_mutually_exclusive_group()
    step.add_argument("--dry-run", action="store_true", help="list what would be made, with its words")
    step.add_argument("--pack", action="store_true", help="write the game's 512 x 512 jpg files")
    step.add_argument("--sheet", type=Path, metavar="FILE", help="write a contact sheet")
    given = parser.parse_args()

    designs = read_designs(given.only)
    if given.pack:
        good = pack(designs, given.out, given.pictures)
    elif given.sheet:
        good = sheet(designs, given.out, given.sheet)
    else:
        if given.guides is None:
            parser.error("--guides is needed")
        if not given.dry_run and (given.model is None or not given.model.is_dir()):
            parser.error("--model must be the folder of the model")
        good = make(designs, given.guides, given.out, given.model, given.dry_run)
    sys.exit(0 if good else 1)


if __name__ == "__main__":
    main()
