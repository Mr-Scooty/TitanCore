#!/usr/bin/env python3
"""Check terrain and collision files used by the 7.3.5 Alliance introduction."""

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


def read_exact(file, size):
    data = file.read(size)
    if len(data) != size:
        raise ValueError(f"truncated record at byte {file.tell() - len(data)}")
    return data


def read_index(path):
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
            if display in MODELS and not any(map(math.isnan, bounds)):
                models.setdefault(display, (name.decode(), wmo, bounds))


def check_model(vmaps, display, indexed):
    if indexed:
        name, wmo, bounds = indexed
        if not wmo or not any(bounds) or not name or Path(name).name != name:
            raise ValueError("invalid WMO index entry")
    else:
        names = MODELS[display]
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


def terrain_files():
    for map_id, tiles in TILES.items():
        yield f"vmaps/{map_id:04}.vmtree", VMAP + b"NODE"
        for x, y in tiles:
            yield f"maps/{map_id:04}_{x:02}_{y:02}.map", b"MAPSv1.9"
            yield f"vmaps/{map_id:04}_{y:02}_{x:02}.vmtile", VMAP


def check(root):
    for relative, magic in terrain_files():
        try:
            with (root / relative).open("rb") as file:
                if file.read(len(magic)) != magic or not file.read(1):
                    yield f"{relative} has an invalid header"
        except OSError as error:
            yield f"{relative} - {error.strerror}"

    vmaps = root / "vmaps"
    try:
        index = read_index(vmaps / "GameObjectModels.dtree")
    except (OSError, ValueError) as error:
        yield f"vmaps/GameObjectModels.dtree - {error}"
        return

    for display in MODELS:
        try:
            check_model(vmaps, display, index.get(display))
        except (OSError, ValueError) as error:
            yield f"game object display {display} - {error}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data_dir", type=Path, help="worldserver DataDir containing maps and vmaps")
    root = parser.parse_args().data_dir
    errors = list(check(root))
    if errors:
        print(*errors, sep="\n", file=sys.stderr)
        return 1
    print(f"Checked terrain headers on {len(TILES)} maps and collision headers for {len(MODELS)} displays.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
