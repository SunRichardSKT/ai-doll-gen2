"""Extract mechanical board geometry from EasyEDA PCB dumps in millimetres."""
import argparse
import json
from pathlib import Path


MODULES = ("body", "heartbeat", "audio", "heater", "motion", "hub8", "uart", "camera", "eyes")
MM_PER_MIL = 0.0254


def xy_bounds(bbox):
    return [round(bbox[key] * MM_PER_MIL, 3) for key in ("minX", "minY", "maxX", "maxY")]


def extract(board):
    points = [[round(value * MM_PER_MIL, 3) for value in point] for point in board["outline"]["points"]]
    holes = []
    for fill in board["copper"]["fills"]:
        if fill.get("net") or fill["layer"] != 12:
            continue
        x0, y0, x1, y1 = xy_bounds(fill["bbox"])
        holes.append([round((x0+x1)/2, 3), round((y0+y1)/2, 3), 3.2 if x1-x0 > 3 else 2.2])
    if len(holes) != 4:
        raise ValueError(f"Expected four outline cutouts, found {holes}")
    components = {}
    for c in board["components"]:
        if c["layer"] != 1 or not c.get("bbox"):
            continue
        components[c["designator"]] = [c.get("device") or "", xy_bounds(c["bbox"])]
    return {
        "outline": points,
        "holes": sorted(holes),
        "components": components,
        "edaGeometry": board["semanticSha256"],
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dumps", type=Path)
    args = parser.parse_args()
    geometry = {
        key: extract(json.loads((args.dumps / f"{key}.json").read_text(encoding="utf-8-sig")))
        for key in MODULES
    }
    data = json.dumps(geometry, ensure_ascii=False, separators=(",", ":"))
    Path(__file__).with_name("boards.json").write_text(data + "\n", encoding="utf-8")

