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
    def test_all_twenty_variants(self):
        for name, span, rise, sweep, count in wing.PROFILES:
            for sides, feather in (((-1, 1), False), ((-1,), False),
                                   ((1,), False), ((-1,), True), ((1,), True)):
                with self.subTest(god=name, sides=sides, feather=feather):
                    vertices, faces = wing.geometry(span, rise, sweep, count, sides, feather)
                    wing.validate(vertices, faces)
                    vanes = len(sides) * (1 if feather else count)
                    self.assertEqual(len(vertices), vanes * 8)
                    self.assertEqual(len(faces), vanes * 12)
                    with tempfile.TemporaryDirectory() as directory:
                        path = Path(directory) / "wing.obj"
                        wing.write_obj(path, vertices, faces)
                        self.assertEqual(sum(x.startswith("f ") for x in path.read_text().splitlines()), len(faces))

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
