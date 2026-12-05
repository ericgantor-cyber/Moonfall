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
    "MusicAshen": (16, 48, 72, 0, 0),
    "MusicForest": (16, 55, 66, 0, 0),
    "MusicHollow": (16, 45, 58, 0, 0),
    "MusicFoundry": (16, 43, 76, 0, 0),
    "MusicFrost": (16, 50, 62, 0, 0),
    "MusicEclipse": (16, 40, 52, 0, 0),
    "MusicSanctuary": (16, 60, 60, 0, 0),
    "MusicCombat": (16, 45, 96, 0, 0),
    "MusicBoss": (16, 38, 120, 0, 0),
    "AmbDungeon": (4.5, 65, 40, 0.52, 0.5),
    "MusicDungeon": (16, 43, 64, 0, 0),
    "AquaticBite": (0.32, 190, 55, 0.8, 5),
    "AquaticRam": (0.4, 90, 35, 0.55, 5),
    "AquaticShock": (0.42, 1200, 200, 0.65, 4),
    "AquaticLunge": (0.37, 240, 70, 0.9, 3),
    "AquaticRazor": (0.3, 1050, 250, 0.7, 5),
    "AquaticCrush": (0.75, 85, 28, 0.65, 3),
    "RangedTell": (0.24, 650, 300, 0.6, 4),
    "CasterTell": (0.5, 520, 900, 0.18, 3),
    "WardTell": (0.6, 440, 660, 0.12, 2),
    "HealTell": (0.65, 330, 660, 0.08, 2),
    "DragonRoar": (1.7, 120, 42, 0.45, 1.7),
    "DragonBreath": (1.5, 280, 60, 0.88, 2),
    "DragonWingbeat": (0.55, 100, 40, 0.9, 2.8),
    "DragonTakeoff": (0.9, 150, 55, 0.8, 2),
    "DragonLand": (0.65, 70, 25, 0.7, 4),
    "DragonBite": (0.42, 210, 50, 0.74, 5),
    "DragonFeed": (0.65, 90, 65, 0.7, 2),
    "DragonDefeat": (2.2, 130, 30, 0.5, 2),
    "DragonRoarFire": (1.55, 115, 42, 0.63, 1.8),
    "DragonBreathFire": (1.65, 420, 100, 0.95, 1.3),
    "DragonRoarFrost": (1.65, 210, 65, 0.36, 1.7),
    "DragonBreathFrost": (1.55, 1400, 340, 0.76, 2),
    "DragonRoarStorm": (1.35, 160, 42, 0.78, 1.9),
    "DragonBreathStorm": (1.25, 2200, 90, 0.8, 2.4),
    "DragonRoarVoid": (2, 65, 24, 0.33, 1.2),
    "DragonBreathVoid": (1.7, 110, 35, 0.62, 1.2),
    "DragonRoarCelestial": (1.8, 360, 180, 0.12, 1.5),
    "DragonBreathCelestial": (1.65, 890, 460, 0.25, 1.4),
    "DragonRoarNature": (1.55, 140, 55, 0.64, 1.8),
    "DragonBreathNature": (1.5, 650, 150, 0.96, 1.8),
    "DragonRoarStone": (1.8, 80, 30, 0.61, 1.9),
    "DragonBreathStone": (1.45, 210, 40, 0.92, 2.5),
    "DragonRoarWater": (1.6, 150, 48, 0.53, 1.6),
    "DragonBreathWater": (1.6, 340, 85, 0.9, 1.5),
    "NpcPrepare": (0.33, 390, 170, 0.8, 4),
    "NpcLinen": (0.25, 220, 90, 0.92, 3),
    "NpcWelcome": (0.38, 480, 660, 0.12, 3),
    "NpcRead": (0.22, 520, 200, 0.9, 4),
    "NpcHandcraft": (0.33, 780, 180, 0.65, 5),
    "NpcGarden": (0.3, 420, 110, 0.86, 3),
    "NpcMusic": (0.85, 330, 495, 0.05, 2),
    "NpcTrade": (0.35, 1250, 510, 0.35, 5),
    "NpcSocial": (0.3, 300, 220, 0.5, 4),
    "PlayerMeal": (0.4, 180, 90, 0.65, 3),
    "PlayerDrink": (0.4, 320, 120, 0.85, 3),
    "PlayerRest": (0.8, 330, 440, 0.08, 2),
    "CraftSuccess": (0.65, 720, 1080, 0.18, 2),
    "LevelUp": (1.4, 440, 880, 0.05, 1.6),
    "QuestComplete": (1.1, 520, 780, 0.06, 1.8),
    "EquipSuccess": (0.33, 640, 240, 0.45, 4),
}

def render_music(profile):
    """Original four-bar synth sketch: bass, triads, arpeggios and pulse."""
    duration, root, tempo, _, _ = profile
    count = int(RATE * duration)
    samples = bytearray()
    beat_seconds = 60 / tempo
    progression = (0, -2, -4, -5)
    for i in range(count):
        t = i / RATE
        beat = t / beat_seconds
        chord = root + progression[int(beat / 4) % 4]
        minor = 3 if tempo != 60 else 4
        def hz(note):
            return 440 * 2 ** ((note - 69) / 12)
        # Bar and note envelopes prevent discontinuities at chord changes.
        bar_phase = (beat % 4) / 4
        pad_env = min(1, bar_phase * 12, (1 - bar_phase) * 12)
        pad = sum(math.sin(math.tau * hz(chord + n) * t) for n in (0, minor, 7)) / 3
        step = int(beat * 2)
        note = chord + (12, 19, 12 + minor, 24)[step % 4]
        local = (beat * 2) % 1
        arp = math.sin(math.tau * hz(note) * t) * min(1, local * 20) * (1 - local) ** 2
        bass = math.sin(math.tau * hz(chord - 12) * t) * pad_env
        pulse = math.sin(math.tau * 55 * t) * math.exp(-12 * (beat % 1))
        edge = min(1, t / .35, (duration - t) / .35)
        value = edge * (.23 * pad * pad_env + .12 * bass + .13 * arp + (.1 if tempo >= 90 else .025) * pulse)
        samples.extend(struct.pack("<h", round(max(-1, min(1, value)) * 32767)))
    return samples

def render(name, profile):
    if name.startswith("Music"):
        return render_music(profile)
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
