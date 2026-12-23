"""saltlight (tool): reads what a rigged figure and its movements need of a binary FBX file, and nothing else."""

import math
import struct
import zlib

import numpy as np

# FBX counts time in these, 46186158000 a second.
SECOND = 46186158000


class Node:
    def __init__(self, name, values, kids):
        self.name, self.values, self.kids = name, values, kids

    def get(self, name):
        return next((k for k in self.kids if k.name == name), None)


def parse(path):
    data = open(path, "rb").read()
    if data[:18] != b"Kaydara FBX Binary":
        raise ValueError(f"{path} is no binary FBX file")
    wide = struct.unpack_from("<I", data, 23)[0] >= 7500
    head, size = ("<QQQ", 24) if wide else ("<III", 12)
    plain = {"Y": "<h", "C": "<b", "I": "<i", "F": "<f", "D": "<d", "L": "<q"}
    lists = {"f": "<f4", "d": "<f8", "l": "<i8", "i": "<i4", "b": "<i1"}

    def value(at):
        kind = chr(data[at])
        at += 1
        if kind in plain:
            return struct.unpack_from(plain[kind], data, at)[0], at + struct.calcsize(plain[kind])
        if kind in "SR":
            n = struct.unpack_from("<I", data, at)[0]
            raw = data[at + 4 : at + 4 + n]
            return raw.decode("utf8", "replace") if kind == "S" else raw, at + 4 + n
        n, packed, length = struct.unpack_from("<III", data, at)
        raw = data[at + 12 : at + 12 + length]
        return np.frombuffer(zlib.decompress(raw) if packed else raw, lists[kind], n), at + 12 + length

    def node(at):
        end, count, _ = struct.unpack_from(head, data, at)
        length = data[at + size]
        name = data[at + size + 1 : at + size + 1 + length].decode()
        at += size + 1 + length
        if end == 0:
            return None, at
        values, kids = [], []
        for _ in range(count):
            v, at = value(at)
            values.append(v)
        while at < end:
            kid, at = node(at)
            if kid is None:
                break
            kids.append(kid)
        return Node(name, values, kids), end

    at, top = 27, []
    while at < len(data):
        n, at = node(at)
        if n is None:
            break
        top.append(n)
    return Node("", [], top)


def properties(node):
    found = node.get("Properties70")
    return {p.values[0]: p.values[4:] for p in found.kids} if found else {}


def turn(x, y, z):
    """Degrees round x, then y, then z, as a matrix."""
    (cx, cy, cz), (sx, sy, sz) = np.cos(np.radians([x, y, z])), np.sin(np.radians([x, y, z]))
    rx = np.array([[1, 0, 0], [0, cx, -sx], [0, sx, cx]])
    ry = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]])
    rz = np.array([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]])
    return rz @ ry @ rx


class Scene:
    """The file's models by name (without "Bip01 "), which hangs on which, and the curves that move them."""

    def __init__(self, path):
        top = parse(path)
        self.objects = top.get("Objects").kids
        self.by = {o.values[0]: o for o in self.objects}
        links = [c.values for c in top.get("Connections").kids]
        self.links = [c for c in links if c[0] == "OO"]
        self.models = {self.name(o): o for o in self.objects if o.name == "Model"}
        self.ids = {o.values[0]: n for n, o in self.models.items()}
        self.parent = {
            self.ids[c[1]]: self.ids[c[2]] for c in self.links if c[1] in self.ids and c[2] in self.ids
        }
        moved, self.curves = {}, {}
        for c in links:
            if c[0] == "OP" and c[2] in self.ids and self.kind(c[1]) == "AnimationCurveNode":
                moved[c[1]] = (self.ids[c[2]], c[3])
        for c in links:
            if c[0] == "OP" and c[2] in moved and self.kind(c[1]) == "AnimationCurve":
                o = self.by[c[1]]
                times = o.get("KeyTime").values[0] / SECOND
                self.curves[(*moved[c[2]], c[3])] = (times, o.get("KeyValueFloat").values[0])

    @staticmethod
    def name(o):
        return o.values[1].split("\0")[0].replace("Bip01 ", "")

    def kind(self, i):
        return self.by[i].name if i in self.by else ""

    def places(self, time=None):
        """Of every model, its turn and its place in the world: as it stands in the file, or at `time`."""
        got = {}

        def place(name):
            if name in got:
                return got[name]
            p = properties(self.models[name])
            local = {}
            for what in ("Lcl Translation", "Lcl Rotation"):
                v = [float(x) for x in p.get(what, [0, 0, 0])]
                for i, axis in enumerate("XYZ"):
                    curve = self.curves.get((name, what, "d|" + axis))
                    if curve is not None and time is not None:
                        keys = np.unwrap(curve[1], period=360) if what.endswith("Rotation") else curve[1]
                        v[i] = float(np.interp(time, curve[0], keys))
                local[what] = v
            r = turn(*local["Lcl Rotation"])
            if "PreRotation" in p:
                r = turn(*[float(x) for x in p["PreRotation"]]) @ r
            t = np.array(local["Lcl Translation"])
            if name in self.parent:
                above, at = place(self.parent[name])
                r, t = above @ r, at + above @ t
            got[name] = (r, t)
            return got[name]

        for name in self.models:
            place(name)
        return got


def quaternion(m):
    trace = np.trace(m)
    q = np.zeros(4)
    if trace > 0:
        s = math.sqrt(trace + 1) * 2
        q[:] = [(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, s / 4]
    else:
        i = int(np.argmax(np.diag(m)))
        j, k = (i + 1) % 3, (i + 2) % 3
        s = math.sqrt(1 + m[i, i] - m[j, j] - m[k, k]) * 2
        q[i], q[j] = s / 4, (m[j, i] + m[i, j]) / s
        q[k], q[3] = (m[k, i] + m[i, k]) / s, (m[k, j] - m[j, k]) / s
    return q / np.linalg.norm(q)


def matrix(q):
    x, y, z, w = q
    return np.array([
        [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
        [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)],
    ])
