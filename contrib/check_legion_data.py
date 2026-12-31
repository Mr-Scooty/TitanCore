#!/usr/bin/env python3
"""Check terrain and collision files for the 7.3.5 introductory quests."""

import argparse
import math
from pathlib import Path
import struct
import sys


# Tiles with campaign spawns, in the same X,Y order as Map::LoadMap.
TILES = {
    0: [(47, 29), (47, 31), (48, 29), (48, 30), (52, 34), (52, 35), (52, 36), (53, 35), (53, 36)],
    1220: [(33, 23)],
    1460: [(29, 27), (29, 28), (30, 27), (30, 28), (31, 27), (31, 28)],
    1529: [(28, 27)],
    1579: [(28, 32), (29, 32)],
}

# Keep the fallback order in sync with broken_isles_script_loader.cpp. Some older
# extractors exported these models without entering them in the object index.
MODELS = {
    12843: ["Transport_Alliance_Battleship.wmo"],
    18022: ["Transport_Alliance_Battleship_Sunken.wmo"],
    28177: ["7An_Alliancegunship.wmo"],
    9150: ["File00056A7B.xxx", "Nd_Alliancegunship_Icecrown.wmo", "7An_Alliancegunship.wmo"],
    30511: ["7Lg_Legion_Gatewaysmall01_Noblending.wmo"],
    35175: ["Dalaran2.wmo"],
    36419: ["File001609C3.xxx"],
}
VMAP = b"VMAP_4.8"

# Both routes to Dawn's Blossom. Stormwind's Skyfire is over open water
# and its collision tile comes from terrain 1066, not the base map.
JADE_FOREST_TILES = {
    0: [(47, 30), (47, 31)],
    1: [(28, 40), (28, 42)],
    870: [
        (25, 32), (25, 33), (26, 32), (26, 33), (27, 32), (27, 33),
        (28, 32), (28, 33), (29, 32), (29, 33), (29, 34), (29, 35),
        (30, 32), (30, 35), (31, 34), (31, 36), (31, 37),
        (32, 34), (32, 35), (32, 36), (32, 37), (32, 38),
        (33, 34), (33, 35), (33, 36), (33, 37),
    ],
    971: [(33, 34)],
    972: [(30, 35)],  # Intact Serpent's Heart on the way to Dawn's Blossom
    1066: [(46, 29)],
    1074: [(28, 42)],
    1076: [(25, 32), (25, 33), (26, 32), (26, 33)],
}
JADE_FOREST_MODELS = {9563: ["Orc_Ship_01.wmo"]}  # Stygian Scar


def read_exact(file, size):
    data = file.read(size)
    if len(data) != size:
        raise ValueError(f"truncated record at byte {file.tell() - len(data)}")
    return data


def read_index(path, displays=MODELS):
    models = {}
    with path.open("rb") as file:
        if read_exact(file, 8) != VMAP:
            raise ValueError("wrong VMAP version")
        while True:
            header = file.read(9)
            if not header:
                return models
            if len(header) != 9:
                raise ValueError("truncated model header")
            display, wmo, size = struct.unpack("<IBI", header)
            if size >= 500:
                raise ValueError(f"invalid filename length for display {display}")
            name = read_exact(file, size)
            bounds = struct.unpack("<6f", read_exact(file, 24))
            if display in displays and not any(map(math.isnan, bounds)):
                models.setdefault(display, (name.decode(), wmo, bounds))


def check_model(vmaps, display, indexed, models=MODELS):
    if indexed:
        name, wmo, bounds = indexed
        if not wmo or not any(bounds) or not name or Path(name).name != name:
            raise ValueError("invalid WMO index entry")
    else:
        names = models[display]
        name = next((n for n in names if (vmaps / (n + ".vmo")).is_file()), None)
        if not name:
            raise ValueError("missing " + " or ".join(n + ".vmo" for n in names))

    path = vmaps / (name + ".vmo")
    with path.open("rb") as file:
        header = file.read(28)
        if (len(header) != 28 or not header.startswith(VMAP + b"WMOD")
                or header[20:24] != b"GMOD" or not struct.unpack_from("<I", header, 24)[0]
                or not file.read(1)):
            raise ValueError(f"invalid or empty model {path.name}")


def terrain_files(maps=TILES):
    for map_id, tiles in maps.items():
        yield f"vmaps/{map_id:04}.vmtree", VMAP + b"NODE"
        for x, y in tiles:
            yield f"maps/{map_id:04}_{x:02}_{y:02}.map", b"MAPSv1.9"
            yield f"vmaps/{map_id:04}_{y:02}_{x:02}.vmtile", VMAP


def check(root, maps=TILES, models=MODELS):
    for relative, magic in terrain_files(maps):
        try:
            with (root / relative).open("rb") as file:
                if file.read(len(magic)) != magic or not file.read(1):
                    yield f"{relative} has an invalid header"
        except OSError as error:
            yield f"{relative} - {error.strerror}"

    vmaps = root / "vmaps"
    try:
        index = read_index(vmaps / "GameObjectModels.dtree", models)
    except (OSError, ValueError) as error:
        yield f"vmaps/GameObjectModels.dtree - {error}"
        return

    for display in models:
        try:
            check_model(vmaps, display, index.get(display), models)
        except (OSError, ValueError) as error:
            yield f"game object display {display} - {error}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data_dir", type=Path, help="worldserver DataDir containing maps and vmaps")
    parser.add_argument("--jade-forest", action="store_true",
                        help="check the Pandaria introductions (default is the Alliance Legion introduction)")
    args = parser.parse_args()
    maps, models = (JADE_FOREST_TILES, JADE_FOREST_MODELS) if args.jade_forest else (TILES, MODELS)
    errors = list(check(args.data_dir, maps, models))
    if errors:
        print(*errors, sep="\n", file=sys.stderr)
        return 1
    noun = "display" if len(models) == 1 else "displays"
    print(f"Checked terrain headers on {len(maps)} maps and collision headers for {len(models)} {noun}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
