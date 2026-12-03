"""Solo-world regression: the retired follower layer must never spawn or move a follower."""
from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / "godot-v38/scripts/native_v38_4.gd"


class SoloFollowerRemovalTests(unittest.TestCase):
    def test_no_follower_spawn(self):
        source = SOURCE.read_text(encoding="utf-8")
        self.assertNotIn("realm_follower = Node3D.new()", source)
        self.assertIn("func _create_realm_follower()->void:\n pass", source)

    def test_world_process_still_runs_without_follower(self):
        source = SOURCE.read_text(encoding="utf-8")
        self.assertIn("func _process(delta:float)->void:\n super._process(delta)", source)
        self.assertNotIn("realm_follower.global_position", source)


if __name__ == "__main__":
    unittest.main()
