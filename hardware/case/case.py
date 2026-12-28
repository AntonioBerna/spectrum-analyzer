"""Builds the Blender project of the case, the STL files to print and the pictures of the README.

    blender --background --factory-startup --python hardware/case/case.py

Needs kicad-cli (KiCad 10), in the PATH or given by KICAD_CLI. It overwrites spectrum-analyzer-case.blend:
save the changes made by hand under another name, or write them here.

Millimetres. X and Y as in KiCad, seen from the display, with Y upwards; Z = 0 is the front of the board.
"""

import math
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

CASE = Path(__file__).resolve().parent
BOARD = CASE.parent / "spectrum-analyzer.kicad_pcb"
PICTURES = CASE.parent.parent / ".github" / "imgs"
MACOS_CLI = "/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli"
KICAD_CLI = os.environ.get("KICAD_CLI") or shutil.which("kicad-cli") or MACOS_CLI
ORIGIN = 100, 60  # top left corner of the board in the KiCad sheet
WIDTH, HEIGHT, THICKNESS = 62, 40, 1.6

WALL = 2.0
CORNER = 4.0
GAP = 0.2        # between the lip and its seat: raise it if the halves do not close
# Inner sides of the walls. Right: loop of the flat cable. Top: plug and wires of the battery
LEFT, RIGHT, BOTTOM, TOP = -0.4, WIDTH + 3, -HEIGHT - 0.5, 5.5
FRONT_IN, FRONT_OUT = 1.85, 4.3
BACK_IN, BACK_OUT = -9.4, -11.2
SPLIT = -3.2     # height where the halves meet, in the middle of the USB-C
BATTERY = 25, 30, 5
SCREW, SCREW_LENGTH = 2.0, 12  # self-tapping in the front half
HEAD_SEAT = BACK_OUT + 2.3     # the screws pull from here
SCREW_END = FRONT_OUT - 0.8    # bottom of the holes in the front half


def positions():
    """Centre of the parts of the board, from the KiCad file"""
    found = {}
    for block in re.split(r"\n\t\(footprint ", BOARD.read_text())[1:]:
        x, y = map(float, re.search(r"\n\t\t\(at ([\d.-]+) ([\d.-]+)", block).groups())
        found[re.search(r'\(property "Reference" "([^"]+)"', block)[1]] = x - ORIGIN[0], ORIGIN[1] - y
    return found


# ---- shapes

def collection(name, parent=None):
    new = bpy.data.collections.new(name)
    (parent or bpy.context.scene.collection).children.link(new)
    return new


def loft(name, where, layers, axis="Z"):
    """Solid through a list of (height, outline), all the outlines with the same number of points"""
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    rings = [[bm.verts.new((x, y, z)) for x, y in outline] for z, outline in layers]
    bm.faces.new(rings[0][::-1])
    bm.faces.new(rings[-1])
    for low, high in zip(rings, rings[1:]):
        for i in range(len(low)):
            j = (i + 1) % len(low)
            bm.faces.new((low[i], low[j], high[j], high[i]))
    bmesh.ops.transform(bm, verts=bm.verts, matrix={
        "Z": Matrix(), "X": Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1))),
        "Y": Matrix(((0, 1, 0, 0), (0, 0, 1, 0), (1, 0, 0, 0), (0, 0, 0, 1)))}[axis])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    new = bpy.data.objects.new(name, mesh)
    where.objects.link(new)
    return new


def rounded(x0, y0, x1, y1, radius, inset=0.0, steps=10):
    x0, y0, x1, y1, radius = x0 + inset, y0 + inset, x1 - inset, y1 - inset, max(radius - inset, 0.05)
    return [(cx + radius * math.cos(a), cy + radius * math.sin(a))
            for cx, cy, start in ((x1 - radius, y1 - radius, 0), (x0 + radius, y1 - radius, 1),
                                  (x0 + radius, y0 + radius, 2), (x1 - radius, y0 + radius, 3))
            for a in (math.pi / 2 * (start + i / steps) for i in range(steps + 1))]


def circle(x, y, radius, steps=48):
    return [(x + radius * math.cos(2 * math.pi * i / steps), y + radius * math.sin(2 * math.pi * i / steps))
            for i in range(steps)]


def cylinder(name, where, x, y, *layers):
    return loft(name, where, [(z, circle(x, y, radius)) for z, radius in layers])


def box(name, where, x0, y0, z0, x1, y1, z1):
    return loft(name, where, [(z, [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]) for z in (z0, z1)])


def engrave(name, where, body, x, y, size):
    """Text cut 0.4 mm deep in the back, to be read from behind"""
    curve = bpy.data.curves.new(name, "FONT")
    curve.body, curve.size, curve.align_x, curve.align_y, curve.extrude = body, size, "CENTER", "CENTER", 0.4
    new = bpy.data.objects.new(name, curve)
    where.objects.link(new)
    new.matrix_world = Matrix.Translation((x, y, BACK_OUT)) @ Matrix.Rotation(math.pi, 4, "Y")
    bpy.context.view_layer.update()
    mesh = bpy.data.meshes.new_from_object(new.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    mesh.transform(new.matrix_world)
    bpy.data.objects.remove(new)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4)
    bm.to_mesh(mesh)
    bm.free()
    where.objects.link(bpy.data.objects.new(name, mesh))


def combine(target, *steps):
    """Live modifiers: moving an object of these collections changes the case"""
    for operation, operands in steps:
        modifier = target.modifiers.new(operands.name, "BOOLEAN")
        modifier.operation, modifier.operand_type, modifier.collection = operation, "COLLECTION", operands
        modifier.solver = "EXACT"
        for item in operands.objects:
            item.parent = target  # to move the whole half


# ---- the case

def build(at, case, tools):
    outer = LEFT - WALL, BOTTOM - WALL, RIGHT + WALL, TOP + WALL
    inner = LEFT, BOTTOM, RIGHT, TOP
    screws = [at[f"H{i}"] for i in range(1, 5)]
    outline = lambda inset: rounded(*outer, CORNER, inset)
    usb_y, switch_x = at["J1"][1], at["SW3"][0]

    front = loft("Front", case, [(SPLIT, outline(0)), (FRONT_OUT - 0.8, outline(0)), (FRONT_OUT, outline(0.8))])
    front_space, front_adds, front_cuts = (collection(f"Front {n}", tools) for n in ("1 space", "2 adds", "3 cuts"))
    loft("Inside", front_space, [(SPLIT - 1, rounded(*inner, CORNER - WALL)), (FRONT_IN, rounded(*inner, CORNER - WALL))])
    loft("Seat of the lip", front_space, [(SPLIT - 1, outline(1)), (SPLIT + 1.7, outline(1))])
    # Window: visible area of the panel (43.72 x 23.70 mm), whose left edge is 1 mm inside the backlight
    pads_x, panel_y = at["DS1"]
    x0 = pads_x + 1.1 + 30 - 49.72 + 1
    view = x0, panel_y - 11.85, x0 + 43.72, panel_y + 11.85
    grow = lambda by: rounded(*view, 0.5 + by, -by)
    loft("Window", front_cuts, [(0.5, grow(0)), (FRONT_IN + 0.8, grow(0)), (FRONT_OUT + 0.1, grow(FRONT_OUT - FRONT_IN - 0.7))])
    for i, (x, y) in enumerate(screws, 1):
        cylinder(f"Screw boss {i}", front_adds, x, y, (0.05, 2.3), (FRONT_IN + 0.5, 2.3))
        cylinder(f"Screw hole {i}", front_cuts, x, y, (-0.5, 0.85), (SCREW_END, 0.85))
    # Sound: a tube from the hole of the board to the outside, so that the case does not resonate
    mic_x, mic_y = at["MK1"][0], at["MK1"][1] - 0.71
    cylinder("Microphone tube", front_adds, mic_x, mic_y, (0.5, 2.5), (FRONT_IN + 0.5, 2.5))
    cylinder("Microphone hole", front_cuts, mic_x, mic_y, (0, 0.75), (2.6, 0.75), (FRONT_OUT + 0.1, 1.9))

    back = loft("Back", case, [(BACK_OUT, outline(0.8)), (BACK_OUT + 0.8, outline(0)), (SPLIT, outline(0)),
                               (SPLIT, outline(1 + GAP)), (SPLIT + 1.1, outline(1 + GAP)),
                               (SPLIT + 1.5, outline(1.4 + GAP))])  # tapered, to find its seat
    back_space, back_adds, back_cuts = (collection(f"Back {n}", tools) for n in ("1 space", "2 adds", "3 cuts"))
    loft("Inside", back_space, [(BACK_IN, rounded(*inner, CORNER - WALL)), (0, rounded(*inner, CORNER - WALL))])
    for i, (x, y) in enumerate(screws, 1):
        cylinder(f"Screw post {i}", back_adds, x, y, (BACK_IN - 0.5, 2.2), (-THICKNESS - 0.15, 2.2))
        cylinder(f"Screw hole {i}", back_cuts, x, y, (BACK_OUT - 1, 2.1), (HEAD_SEAT, 2.1),
                 (HEAD_SEAT, SCREW / 2 + 0.15), (0, SCREW / 2 + 0.15))
    for part, label in (("SW1", "RESET"), ("SW2", "BOOT")):  # pressed with a paper clip
        x, y = at[part]
        cylinder(f"{label} tube", back_adds, x, y, (BACK_IN - 0.5, 2.0), (-THICKNESS - 3.1, 2.0))
        cylinder(f"{label} hole", back_cuts, x, y, (BACK_OUT - 1, 1.1), (0, 1.1))
        engrave(f"{label} text", back_cuts, label, x + 7.5, y, 2.6)
    x, y = at["D1"]
    cylinder("LED tube", back_adds, x, y, (BACK_IN - 0.5, 1.9), (-THICKNESS - 1.6, 1.9))
    cylinder("LED hole", back_cuts, x, y, (BACK_OUT - 1, 1.0), (0, 1.0))
    # Ribs that hold the battery; the wires come in from the top
    bx, by = battery_corner(at)
    box("Battery rib left", back_adds, bx - 1.2, by + 6, BACK_IN - 0.5, bx - 0.3, by + BATTERY[1] - 6, BACK_IN + 3.5)
    box("Battery rib right", back_adds, bx + BATTERY[0] + 0.3, by + 6, BACK_IN - 0.5,
        bx + BATTERY[0] + 1.2, by + BATTERY[1] - 6, BACK_IN + 3.5)
    box("Battery rib bottom", back_adds, bx + 3, by - 1.2, BACK_IN - 0.5, bx + 13, by - 0.3, BACK_IN + 3.5)

    for cuts in (front_cuts, back_cuts):
        # USB-C: room for the plastic of the plug, at most 12.35 x 6.5 mm, or it does not go all the way in
        z = -THICKNESS - 1.6
        loft("USB-C", cuts, [(x, rounded(usb_y - 6.6, z - 3.5, usb_y + 6.6, z + 3.5, 3)) for x in (LEFT - WALL - 1, LEFT + 0.1)], "X")
        # Lever of the switch, 0.8 mm out of the board, with a hollow for the nail
        z = -THICKNESS - 0.75
        slot = lambda by: [(b, a) for a, b in rounded(switch_x - 3, z - 1.3, switch_x + 3, z + 1.3, 1, -by)][::-1]
        loft("Switch", cuts, [(BOTTOM - WALL - 0.1, slot(2)), (BOTTOM - 0.6, slot(0)), (BOTTOM + 0.1, slot(0))], "Y")

    combine(front, ("DIFFERENCE", front_space), ("UNION", front_adds), ("DIFFERENCE", front_cuts))
    combine(back, ("DIFFERENCE", back_space), ("UNION", back_adds), ("DIFFERENCE", back_cuts))
    return front, back


def battery_corner(at):
    """Bottom left corner, between the connector of the display and the right side"""
    return WIDTH - BATTERY[0], -HEIGHT / 2 - BATTERY[1] / 2


def reference(at, where):
    before = set(bpy.data.objects)
    with tempfile.TemporaryDirectory() as directory:
        model = Path(directory) / "board.glb"
        subprocess.run([KICAD_CLI, "pcb", "export", "glb", "--force", "--include-silkscreen", "--include-soldermask", "--include-pads",
                        "--user-origin", f"{ORIGIN[0]}x{ORIGIN[1]}mm", "-o", model, BOARD], check=True, capture_output=True)
        bpy.ops.import_scene.gltf(filepath=str(model))
    bpy.context.view_layer.update()
    imported = [item for item in bpy.data.objects if item not in before]
    parts = []
    for item in imported:
        if item.type != "MESH":
            continue
        item.data = item.data.copy()
        # KiCad exports the back of the board at Z = 0; the importer has already converted metres to millimetres
        item.data.transform(Matrix.Translation((0, 0, -THICKNESS + 0.045)) @ item.matrix_world)
        name = item.parent.name if item.parent else item.name
        solid = bpy.data.objects.new(name, item.data)
        where.objects.link(solid)
        parts.append(solid)
    for item in imported:
        bpy.data.objects.remove(item)
    sizes = [[max(v.co[k] for v in part.data.vertices) - min(v.co[k] for v in part.data.vertices) for k in range(2)] for part in parts]
    if len(parts) < 20 or not any(abs(x - WIDTH) < 0.1 and abs(y - HEIGHT) < 0.1 for x, y in sizes):
        raise SystemExit("the board was not imported in millimetres: the check would mean nothing")
    x, y = battery_corner(at)
    top = -THICKNESS - 1.5  # over the flat cable, on foam tape
    battery = loft("Battery 502530", where, [(z, rounded(x, y, x + BATTERY[0], y + BATTERY[1], 1.5)) for z in (top - BATTERY[2], top)])
    parts.append(battery)
    return parts


# ---- checks

def solid(item):
    """Mesh of an object with its modifiers"""
    bm = bmesh.new()
    bm.from_object(item, bpy.context.evaluated_depsgraph_get())
    bmesh.ops.triangulate(bm, faces=bm.faces)
    return bm


def tree_of(item, lower=0.0):
    bm = solid(item)
    bm.transform(Matrix.Translation((0, 0, lower)))
    tree = BVHTree.FromBMesh(bm)
    bm.free()
    return tree


def check(front, back, parts):
    errors = []
    trees = {}
    tip = HEAD_SEAT + SCREW_LENGTH
    print(f"Screws: {tip:.1f} mm of thread in the plastic, {SCREW_END - tip:.1f} mm free under the tip")
    if tip < 1.5 * SCREW or SCREW_END - tip < 0.3:
        errors.append("the screws do not hold, or touch the bottom before closing the case")
    for item in (front, back):
        bm = solid(item)
        if any(not edge.is_manifold for edge in bm.edges):
            errors.append(f"{item.name}: open mesh")
        pieces, todo = 0, set(bm.verts)
        while todo:
            pieces, stack = pieces + 1, [todo.pop()]
            while stack:
                for edge in stack.pop().link_edges:
                    for vertex in edge.verts:
                        if vertex in todo:
                            todo.remove(vertex)
                            stack.append(vertex)
        if pieces != 1:
            errors.append(f"{item.name}: {pieces} separate pieces")
        print(f"{item.name}: {bm.calc_volume() / 1000:.1f} cm3, "
              + " x ".join(f"{max(v.co[k] for v in bm.verts) - min(v.co[k] for v in bm.verts):.1f}" for k in range(3)) + " mm")
        trees[item.name] = BVHTree.FromBMesh(bm)
        bm.free()
    # Closing: the board goes into the front from below, then the back. Closed, the rims lie on each other: stop 0.05 mm before
    fixed = {"Front": trees["Front"], **{part.name: tree_of(part) for part in parts}}
    for step in range(60):
        lower = -0.05 - 0.2 * step
        moving = tree_of(back, lower)
        errors += [f"closing, {-lower:.2f} mm to go: Back hits {name}" for name, other in fixed.items() if moving.overlap(other)]
        errors += [f"board going in, {-lower:.2f} mm to go: {part.name} hits Front" for part in parts
                   if trees["Front"].overlap(tree_of(part, lower))]
    errors += [f"{name} touches {part.name}" for name, other in trees.items() for part in parts if other.overlap(fixed[part.name])]
    if errors:
        raise SystemExit("\n".join(errors))


# ---- pictures

def material(name, color, roughness=0.5):
    new = bpy.data.materials.new(name)
    shader = next(node for node in new.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = roughness
    new.diffuse_color = (*color, 1)
    return new


def studio(where):
    scene = bpy.context.scene
    world = scene.world or bpy.data.worlds.new("World")
    scene.world = world
    next(node for node in world.node_tree.nodes if node.type == "BACKGROUND").inputs[0].default_value = (0.75, 0.78, 0.85, 1)
    next(node for node in world.node_tree.nodes if node.type == "BACKGROUND").inputs[1].default_value = 0.5
    for name, place, size, power in (("Key", (-60, -120, 170), 120, 700e3), ("Fill", (160, 60, 120), 150, 300e3)):
        light = bpy.data.lights.new(name, "AREA")
        light.size, light.energy = size, power
        new = bpy.data.objects.new(name, light)
        where.objects.link(new)
        new.location = place
        new.rotation_euler = (Vector((32, -17, 0)) - new.location).to_track_quat("-Z", "Y").to_euler()
    camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    camera.data.lens, camera.data.clip_end = 70, 5000
    where.objects.link(camera)
    scene.camera = camera
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 96
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1600, 1000
    scene.view_settings.view_transform = "Standard"
    return camera


def picture(camera, name, place, target):
    camera.location = place
    camera.rotation_euler = (Vector(target) - camera.location).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.render.filepath = str(PICTURES / name)
    bpy.ops.render.render(write_still=True)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    units = bpy.context.scene.unit_settings
    units.system, units.scale_length, units.length_unit = "METRIC", 0.001, "MILLIMETERS"
    at = positions()
    case, board, tools, pictures = (collection(name) for name in ("Case", "Board", "Tools", "Pictures"))
    parts = reference(at, board)
    front, back = build(at, case, tools)
    tools.hide_render = True
    bpy.context.view_layer.layer_collection.children["Tools"].hide_viewport = True

    plastic = material("Plastic", (0.045, 0.05, 0.06), 0.45)
    for item in (front, back):
        item.data.materials.append(plastic)
    parts[-1].data.materials.append(material("Battery", (0.55, 0.57, 0.6), 0.3))
    check(front, back, parts)

    # The faces that lie on the printer are the outside of the front and of the back
    for item, turn in ((front, Matrix.Rotation(math.pi, 4, "X")), (back, Matrix())):
        mesh = bpy.data.meshes.new_from_object(item.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        mesh.transform(turn)
        mesh.transform(Matrix.Translation((0, 0, -min(v.co.z for v in mesh.vertices))))
        printed = bpy.data.objects.new("printed", mesh)
        bpy.context.scene.collection.objects.link(printed)
        bpy.ops.object.select_all(action="DESELECT")
        printed.select_set(True)
        bpy.ops.wm.stl_export(filepath=str(CASE / f"{item.name.lower()}.stl"), export_selected_objects=True)
        bpy.data.objects.remove(printed)

    camera = studio(pictures)
    picture(camera, "case.png", (-50, -185, 150), (32, -17, -6))
    picture(camera, "case-back.png", (80, 95, -210), (32, -17, -4))
    front.location.z, back.location.z = 26, -30
    picture(camera, "case-open.png", (-98, -300, 160), (32, -17, -8))
    front.location.z = back.location.z = 0
    camera.location = -50, -185, 150
    camera.rotation_euler = (Vector((32, -17, -6)) - camera.location).to_track_quat("-Z", "Y").to_euler()
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(CASE / "spectrum-analyzer-case.blend"), compress=True)


main()
