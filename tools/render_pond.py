"""The pond, seen from straight above, rendered in Blender 5.x (Cycles).

    python tools/pond_art.py
    blender -b -P tools/render_pond.py -- [--draft]        writes tools/chassis/plate_pond.png

Dark water that reflects a painted night sky, lily leaves and two flowers round the edges, wet stones in the corners. The
middle stays empty: that is where the rings are.
"""
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector, noise

OUT = Path(__file__).resolve().parent / "chassis"
DRAFT = "--draft" in sys.argv
W, H, PPU = 1280, 628, 100.0


def lin(c):
    return tuple((v / 255 / 12.92) if v / 255 <= .04045 else ((v / 255 + .055) / 1.055) ** 2.4 for v in c)


def pos(px, py, z=0.0):
    return Vector(((px - W / 2) / PPU, (H / 2 - py) / PPU, z))


bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 64 if DRAFT else 320
scene.cycles.use_denoising = True
prefs = bpy.context.preferences.addons["cycles"].preferences
for backend in ("OPTIX", "CUDA", "HIP", "METAL"):
    try:
        prefs.compute_device_type = backend
        prefs.refresh_devices()
        if any(d.type == backend for d in prefs.devices):
            for d in prefs.devices:
                d.use = d.type == backend
            scene.cycles.device = "GPU"
            break
    except (TypeError, RuntimeError):
        continue
scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage = W, H, 100
scene.render.image_settings.color_mode = "RGB"
scene.world = bpy.data.worlds.new("Night")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.05, .08, .14, 1)
scene.world.node_tree.nodes["Background"].inputs[1].default_value = .35
scene.view_settings.view_transform = "Standard"
scene.view_settings.exposure = 0.0


def mat(name, color, rough=.5, coat=0.0, spec=.4):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*lin(color), 1)
    p.inputs["Roughness"].default_value = rough
    p.inputs["Specular IOR Level"].default_value = spec
    if coat:
        p.inputs["Coat Weight"].default_value = coat
        p.inputs["Coat Roughness"].default_value = .12
    return m


def mesh(name, verts, faces, material, uv=None, smooth=True):
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    if uv:
        layer = me.uv_layers.new()
        for loop in me.loops:
            layer.data[loop.index].uv = uv[loop.vertex_index]
    for f in me.polygons:
        f.use_smooth = smooth
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    me.materials.append(material)
    return o


# ---- water ---------------------------------------------------------------------------------------------------------------
water = bpy.data.materials.new("Water")
water.use_nodes = True
nt = water.node_tree
nt.nodes.clear()
out = nt.nodes.new("ShaderNodeOutputMaterial")
mix = nt.nodes.new("ShaderNodeMixShader")
gloss = nt.nodes.new("ShaderNodeBsdfGlossy")
deep = nt.nodes.new("ShaderNodeBsdfDiffuse")
deep.inputs["Color"].default_value = (*lin((8, 30, 40)), 1)
gloss.inputs["Roughness"].default_value = .035
gloss.inputs["Color"].default_value = (.92, .97, 1, 1)
mix.inputs[0].default_value = .72
geo = nt.nodes.new("ShaderNodeNewGeometry")
height = None
for scale, strength in ((.40, 1.0), (1.25, .20), (3.6, .022)):
    mp = nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (scale, scale * 1.9, scale)
    mp.inputs["Location"].default_value = (3.37 * scale, 7.71 * scale, .37)
    mp.inputs["Rotation"].default_value = (.5, .3, .35 + scale * .2)          # no grain along the edges of the screen
    n = nt.nodes.new("ShaderNodeTexNoise")
    n.inputs["Scale"].default_value = 1
    n.inputs["Detail"].default_value = 1.0
    n.inputs["Distortion"].default_value = .8
    nt.links.new(geo.outputs["Position"], mp.inputs["Vector"])
    nt.links.new(mp.outputs["Vector"], n.inputs["Vector"])
    mul = nt.nodes.new("ShaderNodeMath")
    mul.operation = "MULTIPLY_ADD"
    mul.inputs[1].default_value = strength
    mul.inputs[2].default_value = 0
    nt.links.new(n.outputs["Fac"], mul.inputs[0])
    if height is not None:
        nt.links.new(height, mul.inputs[2])
    height = mul.outputs[0]
bump = nt.nodes.new("ShaderNodeBump")
bump.inputs["Strength"].default_value = 1
bump.inputs["Distance"].default_value = .10
nt.links.new(height, bump.inputs["Height"])
nt.links.new(bump.outputs["Normal"], gloss.inputs["Normal"])
nt.links.new(deep.outputs[0], mix.inputs[1])
nt.links.new(gloss.outputs[0], mix.inputs[2])
nt.links.new(mix.outputs[0], out.inputs[0])
mesh("Water", [(-9, -6, 0), (9, -6, 0), (9, 6, 0), (-9, 6, 0)], [(0, 1, 2, 3)], water)

# ---- the sky it reflects ----------------------------------------------------------------------------------------------------
sky = bpy.data.materials.new("Sky")
sky.use_nodes = True
nt = sky.node_tree
nt.nodes.clear()
out = nt.nodes.new("ShaderNodeOutputMaterial")
em = nt.nodes.new("ShaderNodeEmission")
tex = nt.nodes.new("ShaderNodeTexImage")
tex.image = bpy.data.images.load(str(OUT / "sky.png"))
tex.extension = "EXTEND"
em.inputs["Strength"].default_value = 1.15
nt.links.new(tex.outputs[0], em.inputs[0])
nt.links.new(em.outputs[0], out.inputs[0])
s = mesh("Sky", [(-7.4, -4.95, 5), (7.4, -4.95, 5), (7.4, 4.95, 5), (-7.4, 4.95, 5)], [(0, 1, 2, 3)], sky, [(0, 0), (1, 0), (1, 1), (0, 1)])
s.visible_camera = False
s.visible_diffuse = False
s.visible_shadow = False

# ---- leaves -------------------------------------------------------------------------------------------------------------------
leaf = []
for k in range(3):
    m = mat("Leaf %d" % k, (60, 110, 80), .42, .25, .5)
    t = m.node_tree.nodes.new("ShaderNodeTexImage")
    t.image = bpy.data.images.load(str(OUT / ("pad_%d.png" % k)))
    m.node_tree.links.new(t.outputs[0], m.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
    leaf.append(m)


def pad(px, py, r, turn, kind=0, z=.02):
    rng = random.Random(int(px * 7 + py * 13))
    rings, seg, gap = 14, 96, math.radians(rng.uniform(13, 24))
    verts, uv, faces = [(0, 0, 0)], [(.5, .5)], []
    for i in range(1, rings + 1):
        q = i / rings
        for j in range(seg + 1):
            a = gap / 2 + (math.tau - gap) * j / seg
            edge = 1 + .022 * math.sin(5 * a + px) + .012 * math.sin(11 * a + py)
            corner = 1 - .06 * math.exp(-(min(j, seg - j) / 3.5) ** 2) * q                # the notch has round corners
            rr = q * edge * corner
            zz = .035 * max(0, q - .86) / .14 * (.4 + .6 * math.sin(2 * a + px) ** 2) + .010 * q * math.sin(3 * a + py)
            zz += .006 * math.cos(a * 19 / 1.0) * q * (1 - q) * 2
            verts.append((rr * math.cos(a), rr * math.sin(a), zz))
            uv.append((.5 + .5 * min(1, rr) * math.cos(a), .5 + .5 * min(1, rr) * math.sin(a)))
    for j in range(seg):
        faces.append((0, 1 + j, 2 + j))
    for i in range(rings - 1):
        b, c = 1 + i * (seg + 1), 1 + (i + 1) * (seg + 1)
        for j in range(seg):
            faces.append((b + j, c + j, c + j + 1, b + j + 1))
    o = mesh("Leaf", verts, faces, leaf[kind], uv)
    o.location = pos(px, py, z)
    o.scale = (r / PPU,) * 3
    o.scale.z = 1.6
    o.rotation_euler = (0, 0, math.radians(turn))
    sol = o.modifiers.new("Thick", "SOLIDIFY")
    sol.thickness = .012
    return o


# ---- flowers --------------------------------------------------------------------------------------------------------------------
def flower(px, py, size, colour, tip, turn=0, z=.10):
    m = mat("Petal", colour, .5, .1, .4)
    nt = m.node_tree
    p = nt.nodes["Principled BSDF"]
    co = nt.nodes.new("ShaderNodeUVMap")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].color = (*lin((255, 236, 214)), 1)
    ramp.color_ramp.elements[1].color = (*lin(tip), 1)
    e = ramp.color_ramp.elements.new(.5)
    e.color = (*lin(colour), 1)
    nt.links.new(co.outputs[0], sep.inputs[0])
    nt.links.new(sep.outputs["Y"], ramp.inputs[0])
    nt.links.new(ramp.outputs[0], p.inputs["Base Color"])
    nt.links.new(ramp.outputs[0], p.inputs["Emission Color"])
    p.inputs["Emission Strength"].default_value = .16
    s = size / PPU
    for layer, (n, length, lift, width) in enumerate(((10, 1.0, 16, .30), (9, .86, 36, .29), (7, .66, 56, .25), (5, .44, 72, .20))):
        for k in range(n):
            verts, uv, faces = [], [], []
            for i in range(11):
                v = i / 10
                w = width * math.sin(math.pi * min(1, v * .93 + .05) ** .82) ** .85
                for j in range(7):
                    u = j / 6 * 2 - 1
                    verts.append((u * w, .08 + v * length, .20 * u * u * w * 4 * (1 - .3 * v) + .10 * v * v))
                    uv.append((j / 6, v))
            for i in range(10):
                for j in range(6):
                    a = i * 7 + j
                    faces.append((a, a + 1, a + 8, a + 7))
            o = mesh("Petal", verts, faces, m, uv)
            o.modifiers.new("Soft", "SUBSURF").render_levels = 2
            o.matrix_world = Matrix.Translation(pos(px, py, z)) @ Matrix.Rotation(math.radians(turn + 360 / n * (k + .5 * (layer & 1))), 4, "Z") @ Matrix.Rotation(math.radians(lift), 4, "X") @ Matrix.Scale(s, 4)
    g = mat("Heart", (255, 206, 96), .5)
    g.node_tree.nodes["Principled BSDF"].inputs["Emission Color"].default_value = (*lin((255, 190, 80)), 1)
    g.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = .9
    for k in range(26):
        a, q = k * 2.39996, .032 * math.sqrt(k)
        bpy.ops.mesh.primitive_uv_sphere_add(radius=.030 * s, location=pos(px, py, z + .34 * s) + Vector((q * s * math.cos(a), q * s * math.sin(a), 0)), segments=12, ring_count=8)
        bpy.context.object.data.materials.append(g)


# ---- stones ----------------------------------------------------------------------------------------------------------------------
stone_m = mat("Stone", (52, 58, 66), .34, .5, .5)
nt = stone_m.node_tree
n = nt.nodes.new("ShaderNodeTexNoise")
n.inputs["Scale"].default_value = 5
n.inputs["Detail"].default_value = 9
r = nt.nodes.new("ShaderNodeValToRGB")
r.color_ramp.elements[0].color = (*lin((26, 30, 38)), 1)
r.color_ramp.elements[1].color = (*lin((96, 102, 108)), 1)
nt.links.new(n.outputs["Fac"], r.inputs[0])
nt.links.new(r.outputs[0], nt.nodes["Principled BSDF"].inputs["Base Color"])


def stone(px, py, rx, ry, turn, seed, tall=.35):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=5, radius=1)
    o = bpy.context.object
    for v in o.data.vertices:
        d = 1 + .10 * noise.noise(v.co * 1.1 + Vector((seed, 0, 0))) + .018 * noise.noise(v.co * 5 + Vector((0, seed, 0)))
        v.co *= d
    for f in o.data.polygons:
        f.use_smooth = True
    o.scale = (rx / PPU, ry / PPU, tall)
    o.location = pos(px, py, tall * .1)
    o.rotation_euler = (0, 0, math.radians(turn))
    o.data.materials.append(stone_m)


stone(1262, 640, 150, 96, 14, 1.3)
stone(1130, 664, 92, 62, -8, 4.1, .28)
stone(1290, 508, 58, 74, 10, 8.8, .26)
stone(-22, -6, 124, 84, 24, 2.2)
stone(98, -30, 74, 52, -12, 6.0, .24)

pad(64, 452, 88, 205, 0)
pad(170, 566, 74, 20, 1, .03)
pad(10, 580, 66, 300, 2, .05)
pad(262, 628, 46, 110, 0)
pad(40, 330, 38, 140, 1)
pad(1206, 96, 92, 118, 0)
pad(1086, 26, 62, 200, 2, .04)
pad(1262, 226, 54, 60, 1, .03)
pad(1166, 196, 34, 320, 2)
pad(960, -4, 40, 250, 1)
pad(430, 640, 34, 60, 2)
pad(330, 12, 30, 10, 0)
flower(112, 492, 54, (246, 160, 196), (232, 92, 156), 10)
flower(1168, 58, 46, (240, 226, 250), (186, 150, 236), 33)


def area(loc, power, colour, sx, sy, aim=(0, 0, 0)):
    bpy.ops.object.light_add(type="AREA", location=loc)
    o = bpy.context.object
    o.rotation_euler = (Vector(aim) - o.location).to_track_quat("-Z", "Y").to_euler()
    o.data.energy, o.data.color, o.data.shape, o.data.size, o.data.size_y = power, colour, "RECTANGLE", sx, sy
    o.visible_glossy = False                             # the water shows only the sky


area((6, 7, 4.5), 330, (.72, .84, 1.0), 4, 2)          # moonlight from the top right
area((-9, -5, 3.0), 120, (1.0, .74, .56), 3, 2)        # a lantern somewhere at the bottom left
area((0, 0, 14), 90, (.7, .9, 1.0), 10, 6)
bpy.ops.object.camera_add(location=(0, 0, 30))
cam = bpy.context.object
cam.data.type, cam.data.ortho_scale, cam.data.clip_end = "ORTHO", W / PPU, 100
scene.camera = cam
scene.render.filepath = str(OUT / ("draft_pond.png" if DRAFT else "plate_pond.png"))
bpy.ops.render.render(write_still=True)
