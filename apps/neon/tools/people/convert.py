"""saltlight (tool): makes the city's people from Microsoft Rocketbox, as .glb files the engine reads.

    python3 -m venv <somewhere> && <somewhere>/bin/pip install numpy pillow
    <somewhere>/bin/python apps/neon/tools/people/convert.py <folder for what is fetched> <folder for the people> [name ...]

It fetches what it needs (about 75 MB a person) from a fixed version of the library. In the files it makes: metres, y up,
looking towards -z; 22 bones by name, whose axes are the world's in the pose the person was made in; the movements
"walk <metres a second>" and "stand"; for those with an umbrella a node "umbrella" in the fist, y along the pole.
"""

import io
import json
import math
import os
import struct
import sys
import urllib.request

import numpy as np
from PIL import Image

from fbx import Scene, matrix, properties, quaternion

SOURCE = "https://raw.githubusercontent.com/microsoft/Microsoft-Rocketbox/0943055db6ec570bcef9f2c8b41c9e5467c808f9/"
NOTICE = """The people in this folder are made from the Microsoft Rocketbox avatar library,
https://github.com/microsoft/Microsoft-Rocketbox, under the licence in LICENSE.md. They were changed: other file format,
fewer bones, smaller images, names on clothes painted over, feet held to the ground, an arm raised for an umbrella.
"""
# Folder, the images' names, whose movements, walk, how they stand; and whether they carry an umbrella.
PEOPLE = {
    "Female_Adult_04": ("Adults", "f", "walk_fast_01", "idle_neutral_02", False),
    "Female_Adult_05": ("Adults", "f", "walk_neutral_01", "umbrella_idle_01", True),
    "Female_Adult_06": ("Adults", "f", "walk_slow_01", "idle_neutral_01", False),
    "Female_Adult_07": ("Adults", "f", "walk_neutral_02", "umbrella_idle_01", True),
    "Female_Adult_09": ("Adults", "f", "walk_neutral", "umbrella_idle_01", True),
    "Female_Adult_14": ("Adults", "f", "walk_neutral_03", "umbrella_idle_01", True),
    "Female_Adult_15": ("Adults", "f", "walk_stroll_01", "idle_neutral_03", False),
    "Business_Female_02": ("Professions", "f", "walk_neutral_02", "umbrella_idle_01", True),
    "Male_Adult_03": ("Adults", "m", "walk_slow_01", "umbrella_idle_01", True),
    "Male_Adult_04": ("Adults", "m", "walk_stroll_01", "idle_neutral_02", False),
    "Male_Adult_07": ("Adults", "m", "walk_neutral", "umbrella_idle_01", True),
    "Male_Adult_10": ("Adults", "m", "walk_fast_01", "idle_neutral_01", False),
    "Male_Adult_17": ("Adults", "m", "walk_neutral_01", "idle_neutral_03", False),
    "Male_Adult_18": ("Adults", "m", "walk_slow_02", "idle_neutral_04", False),
    "Male_Adult_20": ("Adults", "m", "walk_neutral_02", "idle_neutral_01", False),
    "Business_Male_02": ("Professions", "m", "walk_neutral_02", "umbrella_idle_01", True),
}
# Pixels along a side of the colour; bumps, roughness and hair have half.
SIDE = 1024

# The bones that stay, each with the one it hangs on; every other one is folded into the nearest above it that stays.
BONES = [("Pelvis", -1), ("Spine", 0), ("Spine1", 1), ("Spine2", 2), ("Neck", 3), ("Head", 4)]
for side in "LR":
    b = len(BONES)
    BONES += [(f"{side} Clavicle", 3), (f"{side} UpperArm", b), (f"{side} Forearm", b + 1), (f"{side} Hand", b + 2)]
for side in "LR":
    b = len(BONES)
    BONES += [(f"{side} Thigh", 0), (f"{side} Calf", b), (f"{side} Foot", b + 1), (f"{side} Toe0", b + 2)]
AT = {name: i for i, (name, _) in enumerate(BONES)}
# From the library's centimetres, looking towards +z.
FLIP, METRE = np.diag([-1.0, 1.0, -1.0]), 0.01


def fetch(path, folder):
    to = os.path.join(folder, os.path.basename(path))
    if not os.path.exists(to):
        with urllib.request.urlopen(SOURCE + path) as r, open(to + ".part", "wb") as f:
            f.write(r.read())
        os.replace(to + ".part", to)
    return to


class Person:
    """The shape as it was made: corners, triangles, which bone holds what, and where each bone was."""

    def __init__(self, path):
        scene = Scene(path)
        self.scene = scene
        shape = next(o for o in scene.objects if o.name == "Geometry")
        mesh = next(o for o in scene.objects if o.name == "Model" and o.values[2] == "Mesh")
        places = scene.places()
        turn, at = places[scene.name(mesh)]
        by = [float(x) for x in properties(mesh).get("GeometricTranslation", [0, 0, 0])]
        self.corners = (shape.get("Vertices").values[0].reshape(-1, 3) + by) @ turn.T + at
        self.bind, self.holds = dict(places), {}
        clusters = {o.values[0]: o for o in scene.objects if o.name == "Deformer" and o.values[2] == "Cluster"}
        for _, bone, cluster in [c[:3] for c in scene.links]:
            if cluster in clusters and bone in scene.ids:
                o, name = clusters[cluster], scene.ids[bone]
                m = np.array(o.get("TransformLink").values[0], float).reshape(4, 4).T
                self.bind[name] = (m[:3, :3], m[:3, 3])
                if o.get("Indexes"):
                    self.holds[name] = (o.get("Indexes").values[0], o.get("Weights").values[0])
        index = shape.get("PolygonVertexIndex").values[0].copy()
        ends = index < 0
        if not ends[2::3].all() or ends.sum() * 3 != len(index):
            raise ValueError(f"{path}: not all of it is triangles")
        index[ends] = ~index[ends]
        self.index = index
        self.normals = shape.get("LayerElementNormal").get("Normals").values[0].reshape(-1, 3) @ turn.T
        uv = shape.get("LayerElementUV")
        self.uv = uv.get("UV").values[0].reshape(-1, 2)[uv.get("UVIndex").values[0]]
        m = shape.get("LayerElementMaterial")
        same = m.get("MappingInformationType").values[0] == "AllSame"
        self.material = np.zeros(len(index) // 3, int) if same else m.get("Materials").values[0]
        self.materials = [
            scene.name(scene.by[c[1]]) for c in scene.links
            if c[2] == mesh.values[0] and scene.kind(c[1]) == "Material"
        ]
        # Where the bones that stay are, and each against the one it hangs on.
        self.joints = np.array([FLIP @ self.bind[n][1] * METRE for n, _ in BONES])
        self.offsets = np.array([p - (self.joints[u] if u >= 0 else 0) for p, (_, u) in zip(self.joints, BONES)])

    def keeper(self, bone):
        while bone not in AT:
            bone = self.scene.parent.get(bone, "Pelvis")
        return bone


class Movement:
    """By key: every bone's turn against the pose the person was made in, and where the hips are. It goes on the spot."""

    def __init__(self, path, person, goes):
        scene, bind = Scene(path), person.bind
        times = max((c[0] for c in scene.curves.values()), key=len)
        self.turns, self.hips = np.zeros((len(times), len(BONES), 4)), np.zeros((len(times), 3))
        long = lambda p: sum(np.linalg.norm(p[a][1] - p[b][1]) for a, b in (("L Calf", "L Thigh"), ("L Foot", "L Calf")))
        size = long(bind) / long(scene.places(times[0]))
        for i, t in enumerate(times):
            now = scene.places(t)
            world = [FLIP @ now[n][0] @ bind[n][0].T @ FLIP for n, _ in BONES]
            for j, (_, u) in enumerate(BONES):
                self.turns[i, j] = quaternion(world[j] if u < 0 else world[u].T @ world[j])
            self.hips[i] = FLIP @ now["Pelvis"][1] * METRE * size
        self.times = times - times[0]
        part = self.times / self.times[-1]
        way = (self.hips[-1] - self.hips[0]) * [1, 0, 1]
        self.speed = -way[2] / self.times[-1] if goes else 0.0
        self.hips -= np.outer(part, way)
        self.hips -= [self.hips[:-1, 0].mean(), 0, self.hips[:-1, 2].mean()]
        # The end goes over into the beginning: what is between them is spread over all of it.
        self.hips -= np.outer(part, self.hips[-1] - self.hips[0])
        for j in range(len(BONES)):
            rest = quaternion(matrix(self.turns[-1, j]).T @ matrix(self.turns[0, j]))
            for i, p in enumerate(part):
                self.turns[i, j] = quaternion(matrix(self.turns[i, j]) @ matrix(share(rest, p)))
        self.smooth()

    def smooth(self):
        """A turn and its opposite are the same: neighbours have the same sign."""
        for i in range(1, len(self.turns)):
            self.turns[i][(self.turns[i] * self.turns[i - 1]).sum(1) < 0] *= -1

    def pose(self, i, offsets):
        turns, places = [], []
        for j, (_, u) in enumerate(BONES):
            r = matrix(self.turns[i, j])
            turns.append(r if u < 0 else turns[u] @ r)
            places.append(self.hips[i] if u < 0 else places[u] + turns[u] @ offsets[j])
        return turns, places


def share(q, k):
    """The part `k` of a turn."""
    q = q if q[3] >= 0 else -q
    a = math.acos(min(1.0, q[3]))
    if math.sin(a) < 1e-9:
        return np.array([0.0, 0.0, 0.0, 1.0])
    return np.append(q[:3] / math.sin(a) * math.sin(a * k), math.cos(a * k))


def aside(movement, person):
    """
    The arm with the umbrella goes out to the side, round the upright through the shoulder, until the fist is a hand's
    breadth beside it: else the pole stands before the face.
    """
    arm, above = AT["L UpperArm"], AT["L Clavicle"]
    for i in range(len(movement.times)):
        turns, at = movement.pose(i, person.offsets)
        reach = at[AT["L Hand"]] - at[arm]
        far = math.hypot(reach[0], reach[2])
        # (A little of the way there is the palm's; the way to the front is what it had.)
        wanted = math.asin(min(1.0, 0.09 / far))
        a = math.atan2(-reach[0], -reach[2])
        c, s = math.cos(wanted - a), math.sin(wanted - a)
        out = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
        movement.turns[i, arm] = quaternion(turns[above].T @ out @ turns[arm])
    movement.smooth()


def plant(walk, person):
    """
    The feet that are down stand still: `walk` gets the speed that fits them best, and the legs bend for what is left (up
    to 2 cm). As it was recorded a foot slides by up to 5 cm in a step.
    """
    n, dt, offsets = len(walk.times) - 1, walk.times[1], person.offsets
    toes = np.array([[walk.pose(i, offsets)[1][AT[s + " Toe0"]] for s in "LR"] for i in range(n)])
    speeds = (np.roll(toes, -1, 0) - np.roll(toes, 1, 0)) / (2 * dt)
    fast = np.percentile(speeds[..., 2], 90)
    down = (toes[..., 1] < toes[..., 1].min(0) + 0.012) & (speeds[..., 2] > fast * 0.72)
    walk.speed = float(np.median(speeds[..., 2][down]))
    moves = np.zeros((n, 2, 3))
    for s in range(2):
        d = down[:, s]
        for i in range(n):
            d[i] |= d[i - 1] and d[(i + 1) % n]
        first = next(i for i in range(n) if d[i] and not d[i - 1])
        run = [first]
        while d[(run[-1] + 1) % n]:
            run.append((run[-1] + 1) % n)
        ground = np.array([toes[i, s] - [0, 0, walk.speed * dt * k] for k, i in enumerate(run)])
        goal = ground.mean(0)
        goal[1] = person.joints[AT["LR"[s] + " Toe0"]][1]
        moves[run, s] = goal - ground
        # In the air it goes over from the one to the other.
        last, rest = run[-1], n - len(run)
        for k in range(rest):
            t = min(max((k - 1) / (rest - 4), 0), 1)
            t = t * t * (3 - 2 * t)
            moves[(last + 1 + k) % n, s] = moves[last, s] * (1 - t) + moves[run[0], s] * t
    for i in range(n):
        for s, side in enumerate("LR"):
            bend(walk, i, AT[side + " Thigh"], moves[i, s], offsets)
    walk.turns[-1] = walk.turns[0]
    walk.smooth()


def bend(walk, i, j, by, offsets):
    """Moves the foot of the leg that begins with bone `j`; the knee stays in its plane, the foot keeps its turn."""
    turns, at = walk.pose(i, offsets)
    hip, knee, foot = at[j : j + 3]
    upper, lower = np.linalg.norm(knee - hip), np.linalg.norm(foot - knee)
    way = foot + by - hip
    long = min(np.linalg.norm(way), (upper + lower) * 0.9995)
    way /= np.linalg.norm(way)
    out = knee - hip - way * ((knee - hip) @ way)
    out /= np.linalg.norm(out)
    c = (upper**2 + long**2 - lower**2) / (2 * upper * long)
    to, bent = hip + way * long, hip + way * upper * c + out * upper * math.sqrt(max(0.0, 1 - c * c))
    before = np.cross(np.cross(foot - hip, knee - hip), foot - hip)

    def axes(a, b, y):
        z = (b - a) / np.linalg.norm(b - a)
        x = np.cross(y, z)
        x /= np.linalg.norm(x)
        return np.array([x, np.cross(z, x), z]).T

    thigh = axes(hip, bent, out) @ axes(hip, knee, before).T @ turns[j]
    calf = axes(bent, to, out) @ axes(knee, foot, before).T @ turns[j + 1]
    walk.turns[i, j] = quaternion(turns[0].T @ thigh)
    walk.turns[i, j + 1] = quaternion(thigh.T @ calf)
    walk.turns[i, j + 2] = quaternion(calf.T @ turns[j + 2])


def clean(image, name, part):
    """Names on clothes are painted over with the cloth beside them; places in the library's 2048 pixels."""
    a = np.asarray(image.convert("RGB")).astype(float)
    grown = lambda m: m | np.roll(m, 1, 0) | np.roll(m, -1, 0) | np.roll(m, 1, 1) | np.roll(m, -1, 1)

    def smear(x0, y0, x1, y1):
        a[y0:y1, x0:x1] = (a[y0:y1, x0 - 4 : x0].mean(1) + a[y0:y1, x1 : x1 + 4].mean(1))[:, None] / 2

    if (name, part) == ("Male_Adult_17", "body"):
        r = a[1012:1062, 1066:1152]
        letters = grown(r.mean(2) > np.median(r.mean(2)) + 14)
        r[letters] = np.median(r[~letters], 0)
    if (name, part) == ("Male_Adult_18", "body"):
        for box in ((180, 78, 230, 106), (568, 2004, 626, 2026), (1422, 2004, 1480, 2026)):
            smear(*box)
    if (name, part) == ("Male_Adult_10", "body"):
        # A red tongue on either side of each shoe.
        for x0, x1 in ((528, 566), (672, 712), (1348, 1386), (1494, 1532)):
            r = a[1876:1966, x0:x1]
            red = r[..., 0] > r[..., 1] * 1.12
            for _ in range(2):
                red = grown(red)
            r[red] = np.median(r[~red], 0)
    if (name, part) == ("Male_Adult_07", "body"):
        smear(156, 30, 198, 56)
    if (name, part) == ("Male_Adult_04", "body"):
        # The shirt between two rows goes over from the colour above the print to the one below it.
        r = a[1000:1180, 820:1240]
        shirt = r.max(2) - r.min(2) > 20
        above, below = np.median(r[4:16][shirt[4:16]], 0), np.median(r[-16:-4][shirt[-16:-4]], 0)
        wide = grown(shirt)
        for y in range(16, len(r) - 16):
            t = (y - 16) / (len(r) - 32)
            r[y][wide[y]] = above * (1 - t) + below * t
    return Image.fromarray(a.clip(0, 255).astype(np.uint8))


class Glb:
    def __init__(self):
        self.bytes, self.views, self.lists, self.images, self.textures = bytearray(), [], [], [], []

    def view(self, data):
        self.bytes.extend(b"\0" * (-len(self.bytes) % 4))
        self.views.append({"buffer": 0, "byteOffset": len(self.bytes), "byteLength": len(data)})
        self.bytes.extend(data)
        return len(self.views) - 1

    def put(self, values, kind, type_=np.float32, limits=False):
        a = np.ascontiguousarray(values, type_)
        number = {np.float32: 5126, np.uint16: 5123, np.uint32: 5125}[type_]
        o = {"bufferView": self.view(a.tobytes()), "componentType": number, "count": len(a), "type": kind}
        if limits:
            o.update(min=np.atleast_1d(a.min(0)).tolist(), max=np.atleast_1d(a.max(0)).tolist())
        self.lists.append(o)
        return len(self.lists) - 1

    def image(self, image, clear=False, quality=90):
        out = io.BytesIO()
        if clear:
            image.save(out, "PNG")
        else:
            image.convert("RGB").save(out, "JPEG", quality=quality, subsampling=0)
        kind = "image/png" if clear else "image/jpeg"
        self.images.append({"bufferView": self.view(out.getvalue()), "mimeType": kind})
        self.textures.append({"source": len(self.images) - 1})
        return {"index": len(self.images) - 1}

    def save(self, path, rest):
        self.bytes.extend(b"\0" * (-len(self.bytes) % 4))
        doc = {
            "asset": {"version": "2.0", "copyright": "Microsoft Rocketbox, (c) 2020 Microsoft, MIT; changed"},
            "buffers": [{"byteLength": len(self.bytes)}],
            "bufferViews": self.views,
            "accessors": self.lists,
            "images": self.images,
            "textures": self.textures,
            **rest,
        }
        text = json.dumps(doc, separators=(",", ":")).encode()
        text += b" " * (-len(text) % 4)
        with open(path, "wb") as f:
            f.write(struct.pack("<4sII", b"glTF", 2, 28 + len(text) + len(self.bytes)))
            f.write(struct.pack("<I4s", len(text), b"JSON") + text)
            f.write(struct.pack("<I4s", len(self.bytes), b"BIN\0") + self.bytes)


def dress(glb, person, name, folder):
    """Body and head on one image, side by side; hair that one sees through on its own."""
    stem = person.materials[0].rsplit("_", 1)[0]

    def both(kind, side):
        out = Image.new("RGB", (side * 2, side))
        for i, part in enumerate(("body", "head")):
            image = Image.open(os.path.join(folder, f"{stem}_{part}_{kind}.tga"))
            image = clean(image, name, part) if kind == "color" else image.convert("RGB")
            out.paste(image.resize((side, side), Image.LANCZOS), (i * side, 0))
        return out

    shine = np.asarray(both("specular", SIDE // 2).convert("L"), float) / 255
    rough = np.zeros((*shine.shape, 3), np.uint8)
    rough[..., 1] = np.clip(0.86 - 0.9 * shine, 0.32, 1.0) * 255
    body = {
        "name": "body",
        "pbrMetallicRoughness": {
            "baseColorTexture": glb.image(both("color", SIDE)),
            "metallicRoughnessTexture": glb.image(Image.fromarray(rough)),
            "metallicFactor": 0,
        },
        "normalTexture": glb.image(both("normal", SIDE // 2), quality=93),
    }
    hair = [i for i, m in enumerate(person.materials) if m.endswith("opacity")]
    if not np.isin(person.material, hair).any():
        return [body], hair
    image = Image.open(os.path.join(folder, f"{stem}_opacity_color.tga")).convert("RGBA")
    look = glb.image(image.resize((SIDE // 2, SIDE // 2), Image.LANCZOS), clear=True)
    return [body, {
        "name": "hair",
        "pbrMetallicRoughness": {"baseColorTexture": look, "metallicFactor": 0, "roughnessFactor": 0.6},
        "alphaMode": "MASK",
        "alphaCutoff": 0.35,
        "doubleSided": True,
    }], hair


def shape(glb, person, right, left, materials, hair):
    """The triangles. The fingers lie as they do in `right` and `left`, for good; the face never moves by itself."""
    corners, count = person.corners, len(person.corners)
    weights, shift, turn = np.zeros((count, len(BONES))), np.zeros((count, 3)), np.zeros((count, 3, 3))
    for bone, (at, much) in person.holds.items():
        keeper = person.keeper(bone)
        np.add.at(weights, (at, np.full(len(at), AT[keeper])), much)
        if "Finger" in bone:
            now = left if bone[0] == "L" else right
            back = person.bind[keeper][0] @ now[keeper][0].T
            r = back @ now[bone][0] @ person.bind[bone][0].T
            t = back @ (now[bone][1] - now[keeper][1]) + person.bind[keeper][1] - r @ person.bind[bone][1]
            shift[at] += much[:, None] * (corners[at] @ r.T + t - corners[at])
            turn[at] += much[:, None, None] * (r - np.eye(3))
    normals = np.einsum("nij,nj->ni", np.eye(3) + turn[person.index], person.normals)
    normals = normals / np.linalg.norm(normals, axis=1)[:, None] @ FLIP
    corners = (corners + shift) @ FLIP * METRE
    # (A few corners that no triangle has hang on nothing.)
    weights[weights.sum(1) < 1e-6, 0] = 1
    four = np.argsort(-weights, 1)[:, :4]
    much = np.take_along_axis(weights, four, 1)
    much /= much.sum(1)[:, None]
    head = [i for i, m in enumerate(person.materials) if m.endswith("head")]
    body = [i for i, m in enumerate(person.materials) if m.endswith(("body", "head"))]
    parts = []
    for k in range(len(materials)):
        used = np.repeat(np.isin(person.material, hair if k == 1 else body), 3)
        index, uv = person.index[used], person.uv[used].copy()
        if k == 0:
            uv[:, 0] = (uv[:, 0] + np.repeat(np.isin(person.material, head), 3)[used]) / 2
        uv[:, 1] = 1 - uv[:, 1]
        rows = np.hstack([corners[index], normals[used], uv, index[:, None]]).astype(np.float32)
        _, first, order = np.unique(np.round(rows, 5), axis=0, return_index=True, return_inverse=True)
        rows, index = rows[first], index[first]
        parts.append({
            "attributes": {
                "POSITION": glb.put(rows[:, :3], "VEC3", limits=True),
                "NORMAL": glb.put(rows[:, 3:6], "VEC3"),
                "TEXCOORD_0": glb.put(rows[:, 6:8], "VEC2"),
                "JOINTS_0": glb.put(four[index], "VEC4", np.uint16),
                "WEIGHTS_0": glb.put(much[index], "VEC4"),
            },
            "indices": glb.put(order.reshape(-1), "SCALAR", np.uint32),
            "material": k,
        })
    return parts


def fist(person, now):
    """Where a pole goes through the left fist: from the little finger's knuckle up to the first's."""
    turn, at = now["L Hand"][0] @ person.bind["L Hand"][0].T, now["L Hand"][1]
    first, last = now["L Finger1"][1], now["L Finger4"][1]
    middle = (first + last + now["L Finger12"][1] + now["L Finger42"][1]) / 4
    y = FLIP @ turn.T @ (first - last)
    y /= np.linalg.norm(y)
    x = np.cross(y, [0, 0, 1.0])
    x /= np.linalg.norm(x)
    return FLIP @ turn.T @ (middle - at) * METRE, quaternion(np.array([x, y, np.cross(x, y)]).T)


def convert(name, source, out):
    group, sex, walks, stands, umbrella = PEOPLE[name]
    folder, moves = os.path.join(source, name), os.path.join(source, "moves")
    os.makedirs(folder, exist_ok=True)
    os.makedirs(moves, exist_ok=True)
    base = f"Assets/Avatars/{group}/{name}/"
    person = Person(fetch(f"{base}Export/{name}.fbx", folder))
    # (One wears glasses, with images of their own: without them she costs no more than others.)
    for m in [m for m in person.materials if not m.endswith("glasses")]:
        kinds = ("color",) if m.endswith("opacity") else ("color", "normal", "specular")
        for kind in kinds:
            fetch(f"{base}Textures/{m}_{kind}.tga", folder)
    motion = "Assets/Animations/all_animations_max_motextr_"
    walking = fetch(f"{motion}xy/{sex}_{walks}.max.fbx", moves)
    standing = fetch(f"{motion}static/{sex}_{stands}.max.fbx", moves)
    walk, stand = Movement(walking, person, True), Movement(standing, person, False)
    right = Scene(walking).places(0.0)
    left = Scene(standing).places(0.0) if umbrella else right
    if umbrella:
        aside(stand, person)
        for bone in ("L Clavicle", "L UpperArm", "L Forearm", "L Hand"):
            walk.turns[:, AT[bone]] = stand.turns[0, AT[bone]]
    plant(walk, person)
    # Ten keys a second are enough for somebody who stands.
    for what in ("times", "turns", "hips"):
        a = getattr(stand, what)
        setattr(stand, what, np.concatenate([a[:-1:3], a[-1:]]))

    glb = Glb()
    materials, hair = dress(glb, person, name, folder)
    parts = shape(glb, person, right, left, materials, hair)
    nodes = [
        {"name": n, "translation": person.offsets[j].tolist(), "children": [k for k, b in enumerate(BONES) if b[1] == j]}
        for j, (n, _) in enumerate(BONES)
    ]
    nodes.append({"name": "body", "mesh": 0, "skin": 0})
    if umbrella:
        at, turn = fist(person, left)
        nodes.append({"name": "umbrella", "translation": at.tolist(), "rotation": turn.tolist()})
        nodes[AT["L Hand"]]["children"].append(len(nodes) - 1)
    for n in nodes:
        if not n.get("children", [0]):
            del n["children"]
    back = np.tile(np.eye(4), (len(BONES), 1, 1))
    back[:, 3, :3] = -person.joints
    skin = {"joints": list(range(len(BONES))), "inverseBindMatrices": glb.put(back.reshape(-1, 16), "MAT4")}
    animations = []
    for what, m in ((f"walk {walk.speed:.4f}", walk), ("stand", stand)):
        times = glb.put(m.times[:, None], "SCALAR", limits=True)
        samplers = [{"input": times, "output": glb.put(m.hips, "VEC3")}]
        channels = [{"sampler": 0, "target": {"node": 0, "path": "translation"}}]
        for j in range(len(BONES)):
            samplers.append({"input": times, "output": glb.put(m.turns[:, j], "VEC4")})
            channels.append({"sampler": j + 1, "target": {"node": j, "path": "rotation"}})
        animations.append({"name": what, "samplers": samplers, "channels": channels})
    glb.save(os.path.join(out, name + ".glb"), {
        "scene": 0,
        "scenes": [{"nodes": [0, len(BONES)]}],
        "nodes": nodes,
        "meshes": [{"primitives": parts}],
        "skins": [skin],
        "materials": materials,
        "animations": animations,
    })
    print(f"{name}: {len(person.index) // 3} triangles, {walk.speed:.2f} m/s, {len(glb.bytes) >> 10} KB")


def main():
    source, out = sys.argv[1:3]
    os.makedirs(source, exist_ok=True)
    os.makedirs(out, exist_ok=True)
    with open(fetch("LICENSE.md", source)) as f, open(os.path.join(out, "LICENSE.md"), "w") as to:
        to.write(f.read())
    with open(os.path.join(out, "NOTICE.txt"), "w") as to:
        to.write(NOTICE)
    for name in sys.argv[3:] or PEOPLE:
        convert(name, source, out)


if __name__ == "__main__":
    main()
