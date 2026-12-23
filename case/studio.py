"""Render the standalone unit in Blender, following the AFX-1000C studio setup.

python studio.py -- <dir with STLs and screen.png> complete exploded
"""
import os
import sys
from math import cos, pi, radians, sin
from pathlib import Path

import bpy  # isort: split

# The standalone bpy package registers bmesh and mathutils on import.
import bmesh
from mathutils import Matrix, Vector

args = sys.argv[sys.argv.index("--") + 1 :]
tmp = Path(args[0]).resolve()
dest = Path(os.environ.get("STUDIO_OUT", tmp))
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.render.threads_mode = "FIXED"
scene.render.threads = 4
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 3
scene.cycles.diffuse_bounces = 1
scene.cycles.glossy_bounces = 2
scene.cycles.use_adaptive_sampling = True
scene.cycles.sample_clamp_indirect = 2
scene.render.image_settings.file_format = "JPEG"
scene.render.image_settings.quality = 94
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast"
scene.world = bpy.data.worlds.new("Studio")
scene.world.use_nodes = True
world = scene.world.node_tree.nodes.get("Background")
world.inputs[0].default_value = (0.48, 0.59, 0.78, 1)

W, S, TILT, FRONT = 212, 140, 12, 32
D = S * cos(radians(TILT))
PI0, PI_Z, PCB = (90.7, D - 5.3), 6.4, 1.4


def mat(name, rgb, rough=0.42, metal=0, emit=0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = (*rgb, 1)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metal
    if emit:
        b.inputs["Emission Color"].default_value = (*rgb, 1)
        b.inputs["Emission Strength"].default_value = emit
    return m


black = mat("Graphite", (0.018, 0.024, 0.033), 0.38, 0.17)
top = mat("Lid", (0.036, 0.047, 0.062), 0.40, 0.17)
rubber = mat("Satin black", (0.011, 0.015, 0.019), 0.5)
dark = mat("Recess", (0.003, 0.004, 0.007))
glass = mat("Glass", (0.004, 0.005, 0.007), 0.12)
metal = mat("Brushed steel", (0.37, 0.43, 0.51), 0.31, 0.83)
alu = mat("Heatsink", (0.55, 0.60, 0.66), 0.36, 0.7)
gold = mat("Brass", (0.75, 0.4, 0.068), 0.31, 0.78)
accent = mat("Accent", (1.0, 0.60, 0.02), 0.34)
white = mat("Ink", (0.8, 0.86, 0.9))
green = mat("FR4", (0.013, 0.115, 0.06), 0.4)
blue = mat("USB 3", (0.02, 0.12, 0.42))
chip = mat("Package", (0.022, 0.025, 0.03), 0.45)
floor = mat("Sweep", (0.021, 0.033, 0.053), 0.64)
lit = mat("Screen", (0, 0, 0), 0.18)
tree = lit.node_tree
picture = tree.nodes.new("ShaderNodeTexImage")
picture.image = bpy.data.images.load(str(tmp / "screen.png"))
shader = tree.nodes["Principled BSDF"]
tree.links.new(picture.outputs["Color"], shader.inputs["Emission Color"])
shader.inputs["Emission Strength"].default_value = 1.15

DESK = Matrix.Identity(4)
SLOPE = Matrix.Translation((0, 0, FRONT)) @ Matrix.Rotation(radians(TILT), 4, "X")
BOARD = Matrix.Translation((*PI0, PI_Z)) @ Matrix.Rotation(pi, 4, "Z")
groups, group, frame = {}, "base", DESK


def add(data, m, x=0, y=0, z=0, turn=Matrix.Identity(4), bevel=0):
    o = bpy.data.objects.new(group, data)
    scene.collection.objects.link(o)
    if not data.materials:
        data.materials.append(m)
    o.matrix_world = frame @ Matrix.Translation((x, y, z)) @ turn
    groups.setdefault(group, []).append((o, o.location.z))
    if bevel:
        b = o.modifiers.new("Edge", "BEVEL")
        b.width, b.segments, b.harden_normals = bevel, 3, True
    return o


def stl(name, m, bevel=0):
    bpy.ops.object.select_all(action="DESELECT")
    if hasattr(bpy.ops.wm, "stl_import"):
        bpy.ops.wm.stl_import(filepath=str(tmp / (name + ".stl")))
    else:
        bpy.ops.import_mesh.stl(filepath=str(tmp / (name + ".stl")))
    source = bpy.context.object
    data = source.data
    bpy.data.objects.remove(source, do_unlink=True)
    return add(data, m, bevel=bevel)


# x, y, z is the low corner, matching the OpenSCAD source.
def box(x, y, z, w, h, d, m, bevel=0):
    data = bpy.data.meshes.new("box")
    b = bmesh.new()
    bmesh.ops.create_cube(b, size=1)
    bmesh.ops.scale(b, vec=(w, h, d), verts=b.verts)
    b.to_mesh(data)
    b.free()
    return add(data, m, x + w / 2, y + h / 2, z + d / 2, bevel=bevel)


def cyl(x, y, z, dia, h, m, bevel=0, n=48, turn=Matrix.Identity(4)):
    data = bpy.data.meshes.new("cyl")
    b = bmesh.new()
    bmesh.ops.create_cone(b, cap_ends=True, segments=n, radius1=dia / 2, radius2=dia / 2, depth=h)
    b.to_mesh(data)
    b.free()
    for f in data.polygons:
        f.use_smooth = n > 8 and abs(f.normal.z) < 0.1
    return add(data, m, x, y, z + h / 2, turn, bevel)


def label(x, y, z, body, size, m, align="LEFT"):
    data = bpy.data.curves.new("Legend", "FONT")
    data.body, data.size, data.align_x, data.align_y = body, size, align, "CENTER"
    data.font = bpy.data.fonts.load("/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf", check_existing=True)
    add(data, m, x, y, z)


def lamp(x, y, z, energy, size, color):
    data = bpy.data.lights.new("Softbox", "AREA")
    data.energy, data.shape, data.size, data.color = energy, "DISK", size, color
    data.cycles.max_bounces = 2
    o = bpy.data.objects.new("Softbox", data)
    scene.collection.objects.link(o)
    o.location = (x, y, z)
    o.rotation_euler = (Vector((106, 68, 25)) - o.location).to_track_quat("-Z", "Y").to_euler()
    return data


group = "floor"
box(-1800, -1800, -13, 3600, 3600, 10, floor)
group = "feet"
for x in (16, W - 16):
    for y in (15, D - 15):
        cyl(x, y, -3, 12, 3.8, rubber, 0.6)

group = "base"
stl("base", black)

# Raspberry Pi 4 Model B, in its own drawing coordinates.
group, frame = "pi", BOARD
box(0, 0, 0, 85, 56, PCB, green, 0.3)
for x in (3.5, 61.5):
    for y in (3.5, 52.5):
        cyl(x, y, PCB, 5.8, 0.08, gold)
        cyl(x, y, PCB + 0.08, 4.6, 1.7, metal, 0.3)
        cyl(x, y, PCB + 1.75, 2.1, 0.06, dark, n=6)
z = PCB
box(6.7, -1.3, z, 9, 7.4, 3.2, metal, 0.8)
box(7.6, -1.4, z + 0.7, 7.2, 0.3, 1.8, dark, 0.1)
for x in (26, 39.5):
    box(x - 3.3, -1.4, z, 6.6, 7.6, 3, metal, 0.4)
    box(x - 2.6, -1.5, z + 0.7, 5.2, 0.3, 1.6, dark, 0.1)
box(50.5, 0, z, 7, 12.5, 6, rubber, 0.3)
box(66.6, 37.8, z, 21.3, 15.9, 13.5, metal, 0.35)
box(87.8, 39.8, z + 2, 0.2, 12, 8.5, dark, 0.03)
for y, tongue in ((9, chip), (27, blue)):
    box(70.4, y - 6.6, z, 17.5, 13.2, 16, metal, 0.35)
    for level in (1.7, 9.1):
        box(87.8, y - 5.9, z + level, 0.2, 11.8, 5.2, dark, 0.03)
        box(87.8, y - 5.2, z + level + 2.7, 0.4, 10.4, 1.4, tongue, 0.05)
box(7.1, 49.9, z, 50.8, 5.1, 2.5, rubber, 0.2)
for i in range(20):
    for j in range(2):
        box(8.05 + 2.54 * i, 50.9 + 2.54 * j, z + 2.5, 0.64, 0.64, 6, gold)
box(1.5, 17, z, 3.9, 22.3, 5.5, white, 0.2)  # display connector
box(45, 0.5, z, 3.9, 22.3, 5.5, white, 0.2)  # camera connector
box(6.6, 36.3, z, 10.8, 12.8, 1.4, metal, 0.2)
box(21.7, 25, z, 15, 15, 2.4, metal, 0.2)
box(39, 25, z, 11.5, 15, 1, chip, 0.1)
box(55.5, 20, z, 8, 8, 1, chip, 0.1)
box(55.5, 35, z, 6, 6, 1, chip, 0.1)
box(7.4, 9.7, z, 5, 5, 0.9, chip, 0.1)
for i in range(9):
    box(20 + 3.1 * i, 11 + i % 2 * 3, z, 1.7, 0.9, 0.7, gold)

# Stick-on heatsink, and a 40 mm fan on the rear wall.
box(21.7, 25, z + 2.4, 15, 15, 1.5, alu, 0.1)
for i in range(6):
    box(21.7 + 2.76 * i, 25, z + 3.9, 1.2, 15, 8.5, alu)
group = "fan"
frame = Matrix.Translation((125, D - 2.4, 24.4)) @ Matrix.Rotation(pi / 2, 4, "X")
for x, y, w, h in ((-20, -20, 40, 1.4), (-20, 18.6, 40, 1.4), (-20, -20, 1.4, 40), (18.6, -20, 1.4, 40)):
    box(x, y, 0, w, h, 10, chip, 0.3)
for x in (-16, 16):
    for y in (-16, 16):
        cyl(x, y, 0, 7.6, 10, chip)
cyl(0, 0, 0.6, 16, 9, chip, 0.4)
for i in range(7):
    a = 2 * pi * i / 7
    turn = Matrix.Rotation(a, 4, "Z") @ Matrix.Rotation(0.7, 4, "X")
    data = box(0, -4, 0, 10.5, 8, 0.9, chip).data
    o, _ = groups[group].pop()
    bpy.data.objects.remove(o)
    add(data, chip, 7.5 * cos(a), 7.5 * sin(a), 5, turn)

group = "bracket"
for x, turn in ((6.8, 0), (W - 6.8, pi)):
    frame = SLOPE @ Matrix.Translation((x, S / 2, -12.76)) @ Matrix.Rotation(turn, 4, "Z")
    stl("bracket", black)

group, frame = "display", SLOPE
x0, y0 = (W - 189.32) / 2, (S - 120.24) / 2
box(x0, y0, -1, 189.32, 120.24, 0.7, glass, 0.2)
box(W / 2 - 87.3, S / 2 - 49.9, -6.27, 168.6, 99.8, 5.2, metal, 0.8)
box(W / 2 - 59, S / 2 - 16.4, -8.3, 98, 32.7, 2, chip, 0.3)
box(W / 2 - 21, S / 2 - 10.7, -9, 8.9, 21.4, 2.7, white, 0.2)
for x in (-37.8, 20.2):
    for y in (-24.5, 24.5):
        cyl(W / 2 + x, S / 2 + y, -15.2, 5, 9, gold)
for x in (-70, 70):
    for y in (-35.36, 35.36):
        box(W / 2 + x - 4.3, S / 2 + y - 7.5, -9.76, 8.6, 15, 3.6, metal, 0.6)
aw, ah = 154.56, 86.94
data = bpy.data.meshes.new("Screen")
data.from_pydata([(-aw / 2, -ah / 2, 0), (aw / 2, -ah / 2, 0), (aw / 2, ah / 2, 0), (-aw / 2, ah / 2, 0)], [], [(0, 1, 2, 3)])
layer = data.uv_layers.new()
for i, p in enumerate([(0, 0), (1, 0), (1, 1), (0, 1)]):
    layer.data[i].uv = p
add(data, lit, W / 2, S / 2, -0.28)

group = "lid"
frame = SLOPE @ Matrix.Translation((0, S, 2.6)) @ Matrix.Rotation(pi, 4, "X")  # exported face down
stl("lid", top)
frame = SLOPE
box(14, 128.6, 2.6, 1.6, 6, 0.12, accent, 0.04)
label(18, 131.5, 2.68, "AFX-STANDALONE", 6.2, white)
label(W - 14, 131.5, 2.68, "STEREO EFFECTS", 4.2, mat("Caption", (0.42, 0.44, 0.47)), "RIGHT")
group = "screws"
for x in (5.8, W - 5.8):
    for y in (5.8, S - 5.8):
        cyl(x, y, 2.6, 5.7, 1.65, metal, 0.5)
        cyl(x, y, 4.22, 2.3, 0.08, dark, n=6)
        cyl(x, y, -7.4, 2.9, 10, metal, n=24)

lights = [
    lamp(-20, -20, 400, 1500000, 260, (1, 0.94, 0.84)),
    lamp(330, -120, 240, 900000, 220, (0.65, 0.82, 1)),
    lamp(-40, 330, 170, 700000, 190, (0.76, 0.87, 1)),
]
camera_data = bpy.data.cameras.new("Camera")
camera = bpy.data.objects.new("Camera", camera_data)
scene.collection.objects.link(camera)
scene.camera = camera
camera_data.type, camera_data.clip_end = "ORTHO", 5000


def render(name, lift, center, eye, width, size, ambient, samples):
    for g, objects in groups.items():
        for o, z0 in objects:
            o.location.z = z0 + lift.get(g, 0)
    point = Vector(center)
    camera.location = point + Vector(eye)
    camera.rotation_euler = (point - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera_data.ortho_scale = width
    world.inputs[1].default_value = ambient
    scale = float(os.getenv("STUDIO_SCALE", "1"))
    scene.cycles.samples = int(os.getenv("STUDIO_SAMPLES", samples))
    scene.render.resolution_x, scene.render.resolution_y = round(size[0] * scale), round(size[1] * scale)
    scene.render.filepath = str(dest / (name + ".jpg"))
    bpy.ops.render.render(write_still=True)


if "complete" in args:
    render("complete", {}, (106, 68, 22), (-190, -400, 430), 335, (2400, 1500), 0.55, 64)
if "exploded" in args:
    lift = dict(feet=-30, fan=60, pi=104, bracket=168, display=214, lid=332, screws=368)
    render("exploded", dict(floor=-30, **lift), (106, 68, 207), (-190, -430, 300), 565, (1800, 2600), 1.15, 64)
