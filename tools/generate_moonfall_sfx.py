"""Generate original deterministic placeholder SFX (mono, 16-bit, 44.1 kHz).
Usage: python tools/generate_moonfall_sfx.py OUTPUT_DIRECTORY
No third-party audio, packages, or network access required.
"""
import argparse
import math
import random
import struct
import wave
from pathlib import Path

RATE = 44100
# duration, starting pitch, ending pitch, noise mix, decay
PROFILES = {
    "SwordSwing": (.23, 240, 85, .87, 2.5),
    "MeleeHit": (.19, 140, 45, .65, 6),
    "SpellHit": (.35, 720, 90, .42, 5),
    "EnemyDefeat": (.65, 170, 45, .28, 4),
    "Dodge": (.22, 180, 70, .72, 3),
    "HeroHurt": (.25, 105, 50, .4, 5),
    "Guard": (.24, 920, 420, .3, 5),
    "Parry": (.43, 1650, 980, .18, 4),
    "Cast0": (.45, 210, 550, .62, 3),
    "Cast1": (.42, 1150, 680, .14, 2),
    "Cast2": (.42, 310, 950, .22, 2),
    "Cast3": (.65, 440, 660, .05, 2),
    "Cast4": (.32, 1500, 220, .58, 5),
    "Cast5": (.5, 165, 420, .43, 3),
    "FishCast": (.3, 220, 90, .75, 3),
    "FishBite": (.16, 750, 180, .4, 5),
    "FishReel": (.34, 340, 240, .53, 2),
    "FishCatch": (.38, 420, 760, .28, 3),
    "InnDrinkSpill": (.37, 750, 130, .78, 4),
    "InnFoodSpill": (.19, 100, 45, .65, 5),
    "InnClean": (.25, 220, 110, .78, 2),
    "EnemyTell": (0.25, 160, 75, 0.6, 3),
    "BossTell": (0.55, 110, 55, 0.28, 2),
    "BossPhase": (0.9, 90, 420, 0.45, 2),
    "DivineRelease": (0.62, 900, 110, 0.65, 3),
    "AquaticTell": (0.45, 200, 75, 0.7, 2),
    "AquaticAttack": (0.38, 100, 45, 0.85, 4),
    "WaterEnter": (0.4, 500, 95, 0.86, 3),
    "WaterExit": (0.3, 250, 70, 0.8, 4),
    "WaterDive": (0.5, 140, 50, 0.62, 2),
    "WaterSurface": (0.3, 430, 120, 0.78, 3),
    "ShrineActivate": (0.95, 440, 880, 0.08, 1.8),
    "ForgeWork": (0.22, 1250, 310, 0.45, 6),
    "KitchenWork": (0.55, 380, 170, 0.85, 2),
    "TavernServe": (0.25, 950, 620, 0.25, 5),
    "TavernEat": (0.24, 180, 110, 0.7, 3),
    "TavernDrink": (0.28, 310, 150, 0.65, 3),
    "StepGeneric": (0.13, 135, 55, 0.8, 5),
    "StepStone": (0.16, 410, 100, 0.66, 5),
    "StepWood": (0.17, 290, 95, 0.58, 4),
    "StepGrass": (0.18, 560, 160, 0.9, 4),
    "StepSand": (0.2, 330, 80, 0.95, 3),
    "StepSnow": (0.22, 780, 170, 0.86, 3),
    "StepMetal": (0.16, 950, 270, 0.45, 6),
    "AmbAshen": (4.5, 90, 60, 0.8, 0.6),
    "AmbForest": (4.5, 850, 600, 0.85, 0.7),
    "AmbHollow": (4.5, 110, 80, 0.7, 0.6),
    "AmbFoundry": (4.5, 160, 145, 0.65, 0.7),
    "AmbFrost": (4.5, 310, 180, 0.9, 0.7),
    "AmbEclipse": (4.5, 70, 48, 0.55, 0.5),
    "AmbRain": (4.5, 850, 620, 0.98, 0.4),
    "AmbStorm": (4.5, 80, 35, 0.86, 0.8),
    "AmbSnow": (4.5, 260, 180, 0.95, 0.6),
    "AmbAsh": (4.5, 130, 95, 0.86, 0.6),
    "AmbUnderwater": (4.5, 95, 62, 0.55, 0.5),
    "DungeonEntry": (1.3, 250, 80, 0.4, 2),
    "DungeonChamber": (1.1, 440, 150, 0.4, 2),
}

def render(name, profile):
    duration, start, end, noise_mix, decay = profile
    count = int(RATE * duration)
    rng = random.Random(name)
    phase = filtered = 0.0
    samples = bytearray()
    for i in range(count):
        t = i / max(1, count - 1)
        phase += math.tau * (start + (end - start) * t) / RATE
        filtered = .7 * filtered + .3 * rng.uniform(-1, 1)
        tone = .7 * math.sin(phase) + .2 * math.sin(phase * 2.01)
        envelope = min(1, t * 45, (1 - t) * 25) * math.exp(-decay * t)
        value = .65 * envelope * ((1 - noise_mix) * tone + noise_mix * filtered)
        samples.extend(struct.pack("<h", round(max(-1, min(1, value)) * 32767)))
    return samples

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    for name, profile in PROFILES.items():
        with wave.open(str(args.output / (name + ".wav")), "wb") as out:
            out.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
            out.writeframes(render(name, profile))
    print(f"Generated {len(PROFILES)} original prototype SFX in {args.output}")

if __name__ == "__main__":
    main()
