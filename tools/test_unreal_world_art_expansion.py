"""Validate the isolated world art pack, without requiring Unreal."""
import json
import math
from pathlib import Path
import unittest
import xml.etree.ElementTree as ET

ART = Path(__file__).resolve().parents[1] / "MoonfallUnreal/Art/Production"
PACK = ART / "WorldArtExpansion"

class WorldArtExpansion(unittest.TestCase):
    def test_pack(self):
        entries = json.loads((PACK / "manifest.json").read_text())["assets"]
        self.assertEqual(len(entries), 24)
        names = {a["file"] for a in entries}
        self.assertEqual(len(names), len(entries))
        self.assertEqual(names, {p.relative_to(PACK).as_posix() for p in PACK.rglob("*")
                                if p.suffix in (".obj", ".gltf", ".svg")})
        material_names = {line.split()[1] for line in (PACK / "Meshes/world_expansion.mtl").read_text().splitlines()
                          if line.startswith("newmtl ")}
        for asset in entries:
            path = PACK / asset["file"]
            self.assertTrue(path.resolve().is_relative_to(PACK.resolve()))
            with self.subTest(file=asset["file"]):
                if path.suffix == ".obj":
                    verts, uvs, faces = [], [], []
                    active = None
                    for line in path.read_text().splitlines():
                        parts = line.split()
                        if not parts:
                            continue
                        if parts[0] == "v":
                            v = tuple(map(float, parts[1:]))
                            self.assertEqual(len(v), 3)
                            self.assertTrue(all(math.isfinite(x) for x in v))
                            verts.append(v)
                        elif parts[0] == "vt":
                            uv = tuple(map(float, parts[1:]))
                            self.assertEqual(len(uv), 2)
                            self.assertTrue(all(0 <= x <= 1 for x in uv))
                            uvs.append(uv)
                        elif parts[0] == "mtllib":
                            self.assertEqual(parts[1:], ["world_expansion.mtl"])
                        elif parts[0] == "usemtl":
                            active = parts[1]
                            self.assertIn(active, material_names)
                        elif parts[0] == "f":
                            self.assertIn(active, material_names)
                            self.assertEqual(len(parts), 4)
                            face = []
                            for token in parts[1:]:
                                v, t = map(int, token.split("/"))
                                self.assertTrue(1 <= v <= len(verts))
                                self.assertTrue(1 <= t <= len(uvs))
                                face.append(verts[v - 1])
                            a, b, c = face
                            u, v = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
                            cross = [u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]]
                            self.assertGreater(math.hypot(*cross), 1e-8)
                            faces.append(face)
                    self.assertEqual(len(faces), asset["triangles"])
                elif path.suffix == ".svg":
                    svg = ET.parse(path).getroot()
                    ns = "{http://www.w3.org/2000/svg}"
                    self.assertEqual(svg.tag, ns + "svg")
                    self.assertEqual(svg.get("viewBox"), "0 0 128 128")
                    for node in svg.iter():
                        self.assertIn(node.tag, {ns + s for s in ("svg", "circle", "path")})
                        for key, value in node.attrib.items():
                            self.assertFalse(key.lower().startswith("on"))
                            self.assertNotIn("href", key.lower())
                            self.assertNotIn("url(", value.lower())
                elif path.suffix == ".gltf":
                    source = json.loads((ART / "Rigs" / asset["source"]).read_text())
                    variant = json.loads(path.read_text())
                    for key in ("buffers", "accessors", "bufferViews", "nodes", "skins", "animations", "meshes"):
                        self.assertEqual(source.get(key), variant.get(key))
                    self.assertEqual(len(source["materials"]), len(variant["materials"]))
                    self.assertNotEqual(source["materials"], variant["materials"])
                    for material in variant["materials"]:
                        color = material["pbrMetallicRoughness"]["baseColorFactor"]
                        self.assertEqual(len(color), 4)
                        self.assertTrue(all(0 <= c <= 1 for c in color))

if __name__ == "__main__":
    unittest.main()
