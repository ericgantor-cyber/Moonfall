"""Generate and validate the complete prototype bank inside Unreal Editor Python.
Only missing assets are imported; authored replacements are preserved.
"""
import json
import os
from pathlib import Path
import runpy
import sys
import tempfile
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
generator = root.parent / "tools" / "generate_moonfall_sfx.py"
importer = root / "Content" / "Python" / "import_moonfall_sfx.py"
receipt = Path(os.environ["MOONFALL_AUDIO_RECEIPT"])
with tempfile.TemporaryDirectory(prefix="moonfall-audio-") as temp:
    old_args = sys.argv[:]
    old_source = os.environ.get("MOONFALL_SFX_SOURCE")
    try:
        sys.argv = [str(generator), temp]
        runpy.run_path(str(generator), run_name="__main__")
        os.environ["MOONFALL_SFX_SOURCE"] = temp
        imported = runpy.run_path(str(importer))
        expected = tuple(imported["names"])
        generated = {p.stem for p in Path(temp).glob("*.wav")}
        if len(expected) != len(set(expected)) or set(expected) != generated:
            raise RuntimeError("Generated/imported audio bank mismatch")
        for name in expected:
            if not isinstance(unreal.EditorAssetLibrary.load_asset(
                "/Game/MoonfallAudio/SFX/" + name), unreal.SoundBase):
                raise RuntimeError("Missing or invalid imported audio: " + name)
        receipt.write_text(json.dumps({"count": len(expected), "names": sorted(expected)}),
                           encoding="utf-8")
        unreal.log("Verified Moonfall audio bank: %d sound assets" % len(expected))
    finally:
        sys.argv = old_args
        if old_source is None:
            os.environ.pop("MOONFALL_SFX_SOURCE", None)
        else:
            os.environ["MOONFALL_SFX_SOURCE"] = old_source
