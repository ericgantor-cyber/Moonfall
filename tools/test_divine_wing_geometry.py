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




class DivineAssetPreflightTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = PATH.with_name("setup_divine_preview_assets.py")
        spec = importlib.util.spec_from_file_location("divine_preflight", path)
        cls.preflight = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(cls.preflight)

    def test_catalog_matches_generators_and_native_paths(self):
        p = self.preflight
        p.validate_catalog(wing, p.load_generator("create_divine_aura_previews"),
                           p.load_generator("create_divine_flame_previews"))
        entries = p.catalog()
        self.assertEqual(len(entries), 64)
        self.assertEqual(len(set(path for path, kind in entries)), 64)
        self.assertEqual(sum(kind == "wing" for _, kind in entries), 28)
        self.assertEqual(sum(kind == "material" for _, kind in entries), 32)
        self.assertEqual(sum(kind == "crown" for _, kind in entries), 4)
        enemy = (PATH.parents[1] / "Source/MoonfallUnreal/MoonfallEnemy.cpp").read_text()
        for name in p.WINGS + p.CROWNS + p.FORMS + p.SUFFIXES[1:]:
            self.assertIn(name, enemy)

    def test_asset_readiness_classifies_missing_and_wrong_types(self):
        class Mesh:
            def __init__(self, slots=1):
                self.slots = slots
            def get_editor_property(self, name):
                self.assert_property(name)
                return [None] * self.slots
            def assert_property(self, name):
                if name != "static_materials":
                    raise AssertionError(name)
        class Material:
            pass
        p = self.preflight
        assets = {path: Material() if kind == "material" else Mesh() for path, kind in p.catalog()}
        report = p.inspect_assets(assets.get, Mesh, Material)
        self.assertEqual(len(report["ready"]), 64)
        paths = list(assets)
        del assets[paths[0]]
        assets[paths[1]] = Mesh(2)
        assets[paths[28]] = Mesh()
        report = p.inspect_assets(assets.get, Mesh, Material)
        self.assertEqual(report["missing"], [paths[0]])
        self.assertEqual(report["invalid"], [paths[1], paths[28]])
        self.assertEqual(len(report["ready"]), 61)


    def test_per_god_report_preserves_safe_wing_fallback_and_phase_dependencies(self):
        p = self.preflight
        all_paths = [path for path, _ in p.catalog()]
        report = {"ready": all_paths.copy(), "missing": [], "invalid": []}
        gods = p.summarize_gods(report)
        self.assertEqual(set(gods), {"Z", "Nyra", "Morvella", "Dom"})
        for detail in gods.values():
            self.assertEqual(detail["ready_count"], 16)
            self.assertEqual(detail["wing_mode"], "split")
            self.assertTrue(detail["feather_prerequisites"])
            self.assertTrue(detail["crown_asset_ready"])
            self.assertEqual(list(detail["forms"]), [1, 2, 3, 4])
        missing = [p.ORNAMENTS + "/" + p.WINGS[0] + "_R",
                   p.ORNAMENTS + "/" + p.CROWNS[1],
                   p.AURA + "/M_MF_AuraPreview_" + p.FORMS[8]]
        invalid = [p.ORNAMENTS + "/" + p.WINGS[3],
                   p.ORNAMENTS + "/" + p.WINGS[3] + "_L"]
        report = {"ready": [x for x in all_paths if x not in missing + invalid],
                  "missing": missing, "invalid": invalid}
        gods = p.summarize_gods(report)
        self.assertEqual(gods["Z"]["wing_mode"], "bilateral")
        self.assertFalse(gods["Z"]["feather_prerequisites"])
        self.assertTrue(gods["Z"]["forms"][1]["wing_glow_prerequisites"])
        self.assertFalse(gods["Nyra"]["forms"][1]["crown_aura_prerequisites"])
        self.assertTrue(gods["Nyra"]["forms"][1]["aura_asset_ready"])
        self.assertFalse(gods["Morvella"]["forms"][1]["wing_glow_prerequisites"])
        self.assertTrue(gods["Morvella"]["forms"][2]["wing_glow_prerequisites"])
        self.assertTrue(gods["Morvella"]["forms"][1]["crown_flame_prerequisites"])
        self.assertEqual(gods["Dom"]["wing_mode"], "unavailable")
        self.assertFalse(gods["Dom"]["forms"][4]["wing_glow_prerequisites"])
        self.assertEqual(sum(x["ready_count"] for x in gods.values()), 59)

    def test_material_catalog_order_does_not_change_native_phases(self):
        p = self.preflight
        aura = p.load_generator("create_divine_aura_previews")
        flame = p.load_generator("create_divine_flame_previews")
        aura.PROFILES = tuple(reversed(aura.PROFILES))
        p.validate_catalog(wing, aura, flame)
        paths = [path for path, _ in p.catalog()]
        nyra = p.summarize_gods({"ready": paths, "missing": [], "invalid": []})["Nyra"]
        self.assertEqual(nyra["forms"][3]["name"], "NyraEclipse")
        self.assertEqual(nyra["forms"][4]["name"], "NyraEternal")
        aura.PROFILES = aura.PROFILES[:-1] + aura.PROFILES[:1]
        with self.assertRaises(RuntimeError):
            p.validate_catalog(wing, aura, flame)

    def test_per_god_report_rejects_duplicate_or_unknown_status(self):
        p = self.preflight
        paths = [path for path, _ in p.catalog()]
        with self.assertRaises(ValueError):
            p.summarize_gods({"ready": paths, "missing": paths[:1], "invalid": []})
        with self.assertRaises(ValueError):
            p.summarize_gods({"ready": paths[:-1], "missing": ["unknown"], "invalid": []})


    def test_material_controls_are_checked_by_name_and_type(self):
        p = self.preflight
        aura = p.AURA + "/M_MF_AuraPreview_ZVoid"
        flame = p.AURA + "/M_MF_FlamePreview_ZVoid"
        common = ["aurastrength", "SignatureActive", "TransitionActive", "Roughness"]
        self.assertEqual(p.material_contract(aura, common, ["AuraTint"]), [])
        self.assertEqual(p.material_contract(flame, common, ["AuraTint"]), ["Missing scalar: FlameMotion"])
        self.assertEqual(p.material_contract(flame, common + ["FlameMotion"], ["AuraTint"]), [])
        self.assertEqual(p.material_contract(aura, common + ["AuraTint"], []), ["Missing vector: AuraTint"])
        self.assertIn("Missing scalar: SignatureActive",
                      p.material_contract(aura, common[:1] + common[2:], ["AuraTint", "SignatureActive"]))

    def test_material_contract_failures_and_unreadable_existing_assets(self):
        class Mesh:
            def get_editor_property(self, name):
                return [None]
        class Material:
            pass
        p = self.preflight
        paths = [path for path, _ in p.catalog()]
        assets = {path: Material() if kind == "material" else Mesh() for path, kind in p.catalog()}
        bad_material = assets[paths[28]]
        broken_material = assets[paths[29]]
        del assets[paths[0]]
        del assets[paths[1]]
        def parameters(asset):
            if asset is broken_material:
                raise RuntimeError("unreadable parameters")
            return (["AuraStrength", "TransitionActive", "Roughness", "FlameMotion"]
                    + ([] if asset is bad_material else ["SignatureActive"]), ["AuraTint"])
        report = p.inspect_assets(assets.get, Mesh, Material, parameters,
                                  lambda path: path in assets or path == paths[0])
        self.assertTrue(report["material_parameters_checked"])
        self.assertEqual(report["missing"], [paths[1]])
        self.assertEqual(report["invalid"], [paths[0], paths[28], paths[29]])
        self.assertEqual(report["issues"][paths[0]], ["Existing asset could not be loaded"])
        self.assertEqual(report["issues"][paths[28]], ["Missing scalar: SignatureActive"])
        self.assertIn("unreadable parameters", report["issues"][paths[29]][0])
        self.assertEqual(len(report["ready"]), 60)
        self.assertFalse(p.summarize_gods(report)["Z"]["forms"][1]["wing_glow_prerequisites"])


if __name__ == "__main__":
    unittest.main()
