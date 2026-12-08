"""Engine-independent regression checks for generated divine wing previews."""
import importlib.util
import math
from pathlib import Path
import tempfile
import unittest

PATH = Path(__file__).resolve().parents[1] / "MoonfallUnreal/Tools/create_divine_wing_previews.py"
spec = importlib.util.spec_from_file_location("divine_wings", PATH)
wing = importlib.util.module_from_spec(spec)
spec.loader.exec_module(wing)


class WingGeometryTests(unittest.TestCase):
    def test_all_twenty_eight_variants(self):
        for name, span, rise, sweep, count in wing.PROFILES:
            for sides, feather, core in (((-1, 1), False, False), ((-1,), False, False),
                                         ((1,), False, False), ((-1,), True, False),
                                         ((1,), True, False), ((-1,), False, True),
                                         ((1,), False, True)):
                with self.subTest(god=name, sides=sides, feather=feather, core=core):
                    vertices, faces = wing.geometry(span, rise, sweep, count, sides, feather, core)
                    wing.validate(vertices, faces)
                    vanes = len(sides) * (1 if feather else count-1 if core else count)
                    self.assertEqual(len(vertices), vanes * 8)
                    self.assertEqual(len(faces), vanes * 12)
                    with tempfile.TemporaryDirectory() as directory:
                        path = Path(directory) / "wing.obj"
                        wing.write_obj(path, vertices, faces)
                        self.assertEqual(sum(x.startswith("f ") for x in path.read_text().splitlines()), len(faces))

    def test_split_reconstructs_full_wing_at_rest(self):
        for name, span, rise, sweep, count in wing.PROFILES:
            for side in (-1, 1):
                with self.subTest(god=name, side=side):
                    full, full_faces = wing.geometry(span, rise, sweep, count, (side,))
                    core, core_faces = wing.geometry(span, rise, sweep, count, (side,), core_only=True)
                    feather, feather_faces = wing.geometry(span, rise, sweep, count, (side,), outer_only=True)
                    restored = [(x, y+side*8, z+28) for x,y,z in feather]
                    for actual, expected in zip(restored+core, full):
                        for a,b in zip(actual, expected):
                            self.assertAlmostEqual(a,b,places=9)
                    self.assertEqual(len(restored)+len(core), len(full))
                    self.assertEqual(feather_faces + [tuple(i+8 for i in f) for f in core_faces], full_faces)
        with self.assertRaises(ValueError):
            wing.geometry(100,100,50,6,outer_only=True,core_only=True)

    def test_bad_dimensions(self):
        for span, count, sides in ((math.nan, 6, (1,)), (100, 1, (1,)), (100, 6, (1,1)), (100, 6, (0,))):
            with self.assertRaises(ValueError):
                wing.geometry(span, 100, 50, count, sides)

    def test_nonfinite_vertex_and_open_geometry(self):
        vertices, faces = wing.geometry(100, 100, 50, 6)
        with self.assertRaises(ValueError):
            wing.validate([(math.inf, 0, 0)] + vertices[1:], faces)
        with self.assertRaises(ValueError):
            wing.validate(vertices, faces[:-1])
        with self.assertRaises(ValueError):
            wing.validate(vertices, [faces[0][::-1]] + faces[1:])


if __name__ == "__main__":
    unittest.main()
