"""Build the nine Gen2 module enclosures. Dimensions are in millimetres."""
import argparse
import json
import math
from pathlib import Path

import cadquery as cq
import trimesh


ROOT = Path(__file__).resolve().parent
FLOOR = 2.6
BOARD_BOTTOM = 5.6
BOARD_TOP = 7.2
SIDE_CLEARANCE = 0.9
WALL = 2.0
ROOF = 2.2
EXTERIOR = SIDE_CLEARANCE + WALL

# S = south (Y−), N = north (Y+), W = west (X−), E = east (X+).
DESIGNS = {
    "body": {
        "name": "体感压力", "color": "#72978a", "height": 20.3,
        "side": {"W": "J1"}, "top": ["J2 J3 J4 J5"],
        "feature": "同侧排布四路探头，盖板开长槽便于逐一插拔。",
        "ports": "左侧 J1 核心｜上方 J2–J5 四路探头｜开盖设置 JP1",
        "external": "将压力传感片贴在目标部位，线束从上盖长槽引出。",
    },
    "heartbeat": {
        "name": "心跳", "color": "#a9737e", "height": 20.3,
        "side": {"W": "J1", "E": "J2 J3"}, "top": [],
        "feature": "右侧分别接 PA 2P 马达和独立电源，上盖标出马达位置。",
        "ports": "左侧 J1 核心｜右侧 J2 独立供电、J3 马达｜开盖切换供电",
        "external": "马达单独贴装在胸口内侧，让振动通过接触面传出。",
    },
    "audio": {
        "name": "音频", "color": "#648fa6", "height": 20.3,
        "side": {"W": "J1", "E": "J2"}, "top": [],
        "feature": "底座声孔对准 PCB 麦克风，上盖封闭，扬声器独立出线。",
        "ports": "左侧 J1 核心｜右侧 J2 扬声器｜底部 Ø3.4 毫米声道",
        "external": "让底部声孔朝向娃娃的开孔。用薄泡棉环连接 PCB 与声道口，保持中孔通畅。扬声器单独找安装面。",
    },
    "heater": {
        "name": "加温控制", "color": "#b87f59", "height": 25.3,
        "side": {"W": "J1", "E": "J6 J7"}, "top": ["J3", "J4", "J5", "J6", "J7"],
        "feature": "上盖开散热缝，探头与电源从上面插，右侧端子留进线和拧紧空间。",
        "ports": "左侧 J1 控制｜上方 J3/J4 探头、J5 12V｜右侧 J6 过温断开、J7 加热片",
        "external": "外壳供控制板试装。加热片与机械过温断开器独立安装。通电装入娃娃前用实物确认温升及断开动作。",
    },
    "motion": {
        "name": "四路舵机", "color": "#838aae", "height": 20.3,
        "side": {"W": "J1", "S": "J3"}, "top": ["J4 J5 J6 J7"],
        "feature": "盖板同侧开四路舵机槽，前侧用 PA 3P 插接独立电源。",
        "ports": "左侧 J1 控制｜前方 J3 PA 3P 独立 5V｜上方 J4–J7 四个舵机",
        "external": "舵机单独固定在关节支架。靠近转动部位的一端留活动线长。",
    },
    "hub8": {
        "name": "一扩八", "color": "#5a9895", "height": 20.3,
        "side": {"W": "J1 J2", "N": "J3 J4 J5 J6", "S": "J7 J8 J9 J10"}, "top": [],
        "feature": "八路分成前后各四口，两排各走一条侧窗。",
        "ports": "左侧 J1 上游、J2 独立供电｜后方 CH0–3｜前方 CH4–7｜开盖设地址和供电",
        "external": "两排线束朝不同方向分流，装入娃娃时两侧都留插拔与弯线空间。",
    },
    "uart": {
        "name": "双 UART", "color": "#92906b", "height": 20.3,
        "side": {"W": "J1", "E": "J2 J3"}, "top": [],
        "feature": "上游和两个下游分居两侧，两个下游插口分开。",
        "ports": "左侧 J1 上游 I²C｜右侧 J2/J3 两路 UART",
        "external": "两路 UART 线束用各自的标签，装入布袋后仍可从右侧检修。",
    },
    "camera": {
        "name": "摄像头", "color": "#7b89a7", "height": 20.3,
        "side": {"W": "J1"}, "top": ["J2"],
        "feature": "小型转接板盒，上方留镜头线插口。",
        "ports": "左侧 J1 核心｜上方 J2 镜头线",
        "external": "B0400 镜头单独装在头部并对准视窗。转接盒可放在侧面或后方。",
    },
    "eyes": {
        "name": "动画眼睛", "color": "#8c76ac", "height": 25.3,
        "side": {"W": "J1 J2"}, "top": ["J3", "J4"],
        "feature": "加高容纳 Pico 与排母，后侧留 USB，右上两槽分别走双屏线。",
        "ports": "左侧 J1 控制、J2 独立供电｜后侧 Pico USB｜上方 J3/J4 左右屏",
        "external": "两只圆屏单独固定在面部，安装位置按实际眼距和面部弧度确定。",
    },
}


# Engravings are on the top of the lid and remain visible after assembly.
MARKS = {
    "body": [("FSR" + str(i), 37.4, y) for i, y in enumerate((11, 20, 29.5, 39))],
    "heartbeat": [("MOTOR", 32.8, 11), ("5V", 33.2, 24)],
    "audio": [("SPK", 46, 23)],
    "heater": [("TEMP", 24, 11), ("LIMIT", 37, 11),
               ("12V", 53, 55.8), ("CUT", 49, 27), ("HEAT", 46.8, 20)],
    "motion": [("5V SERVO", 23, 6)] + [("S" + str(i), 53, y) for i, y in enumerate((12, 23, 34, 45))],
    "hub8": [("CH" + str(i), 18 + 15 * (i % 4), 64 if i < 4 else 6) for i in range(8)],
    "uart": [("I2C", 8, 28), ("UART A", 49, 15), ("UART B", 49, 40)],
    "camera": [("CAM", 24.6, 15)],
    "eyes": [("LCD L", 54.6, 51.5), ("LCD R", 54.6, 22.4), ("USB", 32, 57)],
}


def engrave_lid(lid, key, height):
    for label, x, y in MARKS[key]:
        text = (cq.Workplane("XY", origin=(x, y, height - 0.55))
                .text(label, 3.7, 0.75, font="sans-serif", combine=False).val())
        mark = text.Volume() * (0.55 / 0.75)
        cut = lid.cut(text)
        if abs(lid.Volume() - cut.Volume() - mark) > 0.035:
            raise ValueError(f"{key} engraving {label} meets an opening")
        lid = cut
    return lid.clean()


def block(x0, y0, x1, y1, z0, z1):
    return cq.Solid.makeBox(x1 - x0, y1 - y0, z1 - z0, cq.Vector(x0, y0, z0))


def plate(width, length, inset, bottom, top, radius):
    return (
        cq.Workplane("XY", origin=(width / 2, length / 2, bottom))
        .rect(width + 2 * inset, length + 2 * inset)
        .extrude(top - bottom)
        .edges("|Z").fillet(radius).val()
    )


def cylinder(x, y, diameter, z0, z1):
    return cq.Solid.makeCylinder(diameter / 2, z1 - z0, cq.Vector(x, y, z0))


def slots_for_side(side, refs, components):
    axis = 1 if side in "WE" else 0
    intervals = sorted(
        (components[ref][1][axis] - 0.85, components[ref][1][axis + 2] + 0.85)
        for ref in refs.split()
    )
    openings = []
    for start, end in intervals:
        if openings and start - openings[-1][1] < 2.0:
            openings[-1][1] = end
        else:
            openings.append([start, end])
    return openings


def side_slot(side, lo, hi, width, length, z0, z1):
    reach = EXTERIOR + 1
    if side == "W":
        return block(-reach, lo, 1.3, hi, z0, z1)
    if side == "E":
        return block(width - 1.3, lo, width + reach, hi, z0, z1)
    if side == "S":
        return block(lo, -reach, hi, 1.3, z0, z1)
    return block(lo, length - 1.3, hi, length + reach, z0, z1)


def top_slot(refs, components, height):
    extents = [components[ref][1] for ref in refs.split()]
    return block(
        min(e[0] for e in extents) - 1.15,
        min(e[1] for e in extents) - 1.15,
        max(e[2] for e in extents) + 1.15,
        max(e[3] for e in extents) + 1.15,
        BOARD_TOP + 3, height + 1,
    )


def pcb_reference(geometry, width, length):
    points = list(dict.fromkeys(map(tuple, geometry["outline"])))
    board = (
        cq.Workplane("XY", origin=(0, 0, BOARD_BOTTOM))
        .polyline(points).close().extrude(BOARD_TOP - BOARD_BOTTOM).val()
    )
    cuts = [cylinder(x, y, d, BOARD_BOTTOM - 1, BOARD_TOP + 1) for x, y, d in geometry["holes"]]
    return board.cut(*cuts)


def component_envelopes(key, components):
    groups = {"connector": [], "chip": [], "passive": [], "pico": []}
    for ref, (device, bounds) in components.items():
        if ref == "TP12":
            continue
        x0, y0, x1, y1 = bounds
        if min(x1 - x0, y1 - y0) < 0.1:
            continue
        if device.startswith("S0") and "PASK" in device:
            group, above = "connector", 7.7
        elif "-XH-A" in device:
            group, above = "connector", 7.2
        elif device.startswith("B2P-VH"):
            group, above = "connector", 9.4
        elif device.startswith("KF301"):
            group, above = "connector", 10.0
        elif ref.startswith("J"):
            group, above = "connector", (8.5 if key == "eyes" and ref in {"J5", "J6"} else 5.5)
        elif ref.startswith("U"):
            group, above = "chip", 1.5
        else:
            group, above = "passive", 1.05
        groups[group].append((ref, block(x0, y0, x1, y1, BOARD_TOP, BOARD_TOP + above)))
    if key == "eyes":
        groups["pico"] += [
            ("Pico", block(21.5, 9.97, 42.5, 60.97, BOARD_TOP + 8.5, BOARD_TOP + 9.5)),
            ("Pico USB", block(28, 57.6, 36, 62.3, BOARD_TOP + 9.5, BOARD_TOP + 12.4)),
        ]
    return groups


def check_part(shape, name):
    if not shape.isValid() or len(shape.Solids()) != 1:
        raise ValueError(f"{name} is not a valid single solid")


def check_clear(shape, envelope, name):
    volume = shape.intersect(envelope).Volume()
    if volume > 0.007:
        raise ValueError(f"{name} has a {volume:.3f} mm³ interference")


def build(key, geometry):
    d = DESIGNS[key]
    components = geometry["components"]
    height = d["height"]
    seam = height - ROOF
    width, length = [round(max(p[axis] for p in geometry["outline"]), 2) for axis in (0, 1)]
    mounts = geometry["holes"]

    base = plate(width, length, EXTERIOR, 0, seam, 3.6).cut(
        plate(width, length, SIDE_CLEARANCE, FLOOR, seam + 1, 1.6)
    )
    lid = plate(width, length, EXTERIOR, seam, height, 3.6)
    lower_posts, upper_posts, fastener_cuts, pin_references = [], [], [], []
    for x, y, hole in mounts:
        m3 = hole > 3
        clearance = 3.4 if m3 else 2.4
        post = 6.4 if m3 else 5.0
        head = 5.7 if m3 else 4.0
        across_flats = 5.8 if m3 else 4.25
        pocket_depth = 2.5 if m3 else 1.85
        lower_posts.append(cylinder(x, y, post + 0.7, FLOOR - 0.1, BOARD_BOTTOM))
        upper_posts.append(cylinder(x, y, post, BOARD_TOP, seam + 0.1))
        hex_pocket = (
            cq.Workplane("XY", origin=(x, y, -0.1))
            .polygon(6, across_flats / math.cos(math.pi / 6))
            .extrude(pocket_depth + 0.1).val()
        )
        fastener_cuts.extend([cylinder(x, y, clearance, -1, height + 1), hex_pocket])
        screw_head = cylinder(x, y, head, height, height + 0.8)
        screw_head = screw_head.cut(block(x-head/3, y-0.25, x+head/3, y+0.25, height+0.45, height+1))
        pin_references.append(screw_head)

    if key == "audio":
        x, y = 34.73234, 7.28195
        lower_posts.append(cylinder(x, y, 7.8, FLOOR - 0.1, BOARD_BOTTOM - 0.6))
        fastener_cuts.append(cylinder(x, y, 3.4, -1, BOARD_BOTTOM + 1))

    side_cuts = []
    for side, refs in d["side"].items():
        for start, end in slots_for_side(side, refs, components):
            side_cuts.append(side_slot(side, start, end, width, length, BOARD_TOP - 0.7, seam + 0.08))
    if key == "eyes":
        side_cuts.append(side_slot("N", 23.5, 40.5, width, length, BOARD_TOP + 7.4, seam + 0.08))

    lid_cuts = [top_slot(refs, components, height) for refs in d["top"]]
    if key == "heater":
        for y in (31, 35.6, 40.2, 44.8, 49.4):
            slit = (cq.Workplane("XY", origin=(35.5, y, seam - 0.4))
                    .slot2D(24, 2.2).extrude(ROOF + 0.8).val())
            lid_cuts.append(slit)

    base = base.fuse(*lower_posts).cut(*fastener_cuts, *side_cuts, *lid_cuts).clean()
    lid = lid.fuse(*upper_posts).cut(*fastener_cuts, *lid_cuts).clean()
    lid = engrave_lid(lid, key, height)
    board = pcb_reference(geometry, width, length)
    envelopes = component_envelopes(key, components)

    check_part(base, f"{key} base")
    check_part(lid, f"{key} lid")
    check_clear(base, lid, f"{key} base & lid")
    shell_parts = cq.Compound.makeCompound([base, lid])
    check_clear(shell_parts, board, f"{key} PCB")
    for group in envelopes.values():
        for ref, envelope in group:
            check_clear(shell_parts, envelope, f"{key} {ref}")

    # Test that the same rectangular envelopes can pass through their intended openings.
    for side, refs in d["side"].items():
        for ref in refs.split():
            x0, y0, x1, y1 = components[ref][1]
            if side == "W": x0 = -EXTERIOR - 5
            if side == "E": x1 = width + EXTERIOR + 5
            if side == "S": y0 = -EXTERIOR - 5
            if side == "N": y1 = length + EXTERIOR + 5
            check_clear(shell_parts, block(x0, y0, x1, y1, BOARD_TOP+0.4, BOARD_TOP+7.7), f"{key} {ref} side path")
    for refs in d["top"]:
        for ref in refs.split():
            x0, y0, x1, y1 = components[ref][1]
            check_clear(shell_parts, block(x0, y0, x1, y1, BOARD_TOP+0.4, height+5), f"{key} {ref} top path")
    if key == "eyes":
        check_clear(shell_parts, block(26, length - 2.5, 38, length + 10, BOARD_TOP + 8.6, BOARD_TOP + 14.1), "eyes USB plug path")

    groups = {group: [shape for _, shape in models] for group, models in envelopes.items()}
    groups["pcb"] = [board]
    groups["screw"] = pin_references
    groups["base"] = [base]
    groups["lid"] = [lid]
    metadata = {k: d[k] for k in ("name", "color", "feature", "ports", "external")}
    metadata.update({
        "key": key, "size": [round(width + 2 * EXTERIOR, 2), round(length + 2 * EXTERIOR, 2), height],
        "pcbSize": [width, length], "mount": ("M3" if mounts[0][2] > 3 else "M2") + f"×{round(height)}",
        "volumesCm3": [round(part.Volume() / 1000, 2) for part in (base, lid)],
    })
    return metadata, groups


def mesh_batches(shapes):
    vertices, faces = [], []
    for shape in shapes:
        shape_vertices, shape_faces = shape.tessellate(0.08, 0.19)
        offset = len(vertices) // 3
        for vertex in shape_vertices:
            vertices.extend(round(v, 3) for v in vertex.toTuple())
        for face in shape_faces:
            faces.extend(i + offset for i in face)
    return [vertices, faces]


def export(key, groups):
    directory = ROOT / "模型" / key
    directory.mkdir(parents=True, exist_ok=True)
    for group, name in (("base", "底座"), ("lid", "上盖")):
        shape = groups[group][0]
        printable = shape
        if group == "lid":
            printable = shape.rotate((0, 0, 0), (1, 0, 0), 180)
        bb = printable.BoundingBox()
        printable = printable.translate((-bb.xmin, -bb.ymin, -bb.zmin))
        stl = directory / f"{name}.stl"
        cq.exporters.export(printable, str(stl), tolerance=0.07, angularTolerance=0.17)
        mesh = trimesh.load_mesh(str(stl))
        if not mesh.is_watertight or not mesh.is_winding_consistent:
            raise ValueError(f"{stl} is not one closed, consistently oriented mesh")
        cq.exporters.export(shape, str(directory / f"{name}.step"))
    assembly = cq.Assembly(name=key)
    colors = {"base": (0.29, 0.39, 0.44), "lid": (0.55, 0.66, 0.67), "pcb": (0.10, 0.39, 0.29),
              "connector": (0.87, 0.81, 0.65), "chip": (0.20, 0.22, 0.23), "passive": (0.46, 0.40, 0.31),
              "pico": (0.21, 0.52, 0.42), "screw": (0.62, 0.68, 0.70)}
    for group, shapes in groups.items():
        if shapes:
            assembly.add(cq.Compound.makeCompound(shapes), name=group, color=cq.Color(*colors[group]))
    assembly.export(str(directory / "装配.step"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", choices=DESIGNS, help="Check one module without exporting it")
    args = parser.parse_args()
    source = json.loads((ROOT / "boards.json").read_text(encoding="utf-8-sig"))
    models = []
    for key in [args.check] if args.check else DESIGNS:
        metadata, groups = build(key, source[key])
        if not args.check:
            export(key, groups)
            metadata["mesh"] = {label: mesh_batches(shapes) for label, shapes in groups.items() if shapes}
        models.append(metadata)
        print(f"{key:10} {metadata['size']}  {metadata['mount']}  {metadata['volumesCm3']} cm³", flush=True)
    if not args.check:
        out = json.dumps(models, separators=(",", ":"), ensure_ascii=False)
        (ROOT / "shell-data.js").write_text(f"globalThis.moduleShells={out};\n", encoding="utf-8")


if __name__ == "__main__":
    main()

