"""Original procedural ambience placeholders, not recordings.
Run as ordinary Python to produce PCM WAVs; no editor or third-party assets required.
"""
import math
import random
import struct
import wave
from pathlib import Path

RATE = 22050
SECONDS = 8
PROFILES = (
    ("Shiverwake", 0.70, 0.25, 0.18),
    ("Wolfsong", 0.20, 0.62, 0.08),
    ("Palehorn", 0.85, 0.12, 0.06),
    ("Gravewind", 0.40, 0.12, 0.42),
    ("Verdant", 0.12, 0.85, 0.06),
    ("Skyshard", 0.95, 0.35, 0.16),
    ("SunkenCrown", 0.55, 0.10, 0.24),
    ("Starveil", 0.16, 0.14, 0.50),
    ("Nightspire", 0.65, 0.12, 0.45),
)


def samples(index, rate=RATE, seconds=SECONDS):
    if not 0 <= index < len(PROFILES) or not 1000 <= rate <= 48000 or not 2 <= seconds <= 30:
        raise ValueError("Invalid audio profile")
    _, wind, water, tone = PROFILES[index]
    n = rate*seconds
    rng = random.Random(4600+index)
    noise = [rng.uniform(-1,1) for _ in range(n)]
    # Circular moving average means filtering also wraps at the loop boundary.
    radius = max(2,rate//250)
    total = sum(noise[j%n] for j in range(-radius,radius+1))
    for i in range(n):
        slow = total/(2*radius+1)
        total += noise[(i+radius+1)%n]-noise[(i-radius)%n]
        t = i/n
        gust = 0.65+0.35*math.sin(2*math.pi*(3*t+index/9))
        ripple = 0.7+0.3*math.sin(2*math.pi*13*t)
        harmonic = math.sin(2*math.pi*(seconds*55+index*16)*t)
        val = wind*gust*slow*1.4+water*ripple*noise[i]*0.15+tone*harmonic*0.035
        # Short raised-cosine edge taper guarantees a click-free join.
        fade = min(1.0,i/(rate*0.08),(n-1-i)/(rate*0.08))
        val *= 0.5-0.5*math.cos(math.pi*fade)
        yield round(max(-0.65,min(0.65,val))*32767)


def validate():
    for i in range(len(PROFILES)):
        data = list(samples(i,rate=2000,seconds=2))
        assert len(data)==4000 and data[0]==data[-1]==0
        assert max(abs(x) for x in data)<=21300 and any(data)
        assert data==list(samples(i,rate=2000,seconds=2))
    import tempfile
    with tempfile.TemporaryDirectory() as tmp:
        target=Path(tmp)
        existing=target/("A_Reference_"+PROFILES[-1][0]+".wav")
        existing.write_bytes(b"keep")
        try:
            run(target)
        except FileExistsError:
            pass
        else:
            raise AssertionError("Existing audio was not protected")
        assert list(target.iterdir())==[existing] and existing.read_bytes()==b"keep"
    for rate,seconds in ((999,2),(48001,2),(2000,31)):
        try:
            next(samples(0,rate,seconds))
        except ValueError:
            pass
        else:
            raise AssertionError("Invalid synthesis bounds accepted")
    return True


def run(directory):
    target=Path(directory)
    target.mkdir(parents=True,exist_ok=True)
    paths=[target/("A_Reference_"+name+".wav") for name,*_ in PROFILES]
    for path in paths:
        if path.exists():
            raise FileExistsError(str(path))
    created=[]
    try:
        for i,path in enumerate(paths):
            data=list(samples(i))
            # Exclusive creation prevents clobbering files after preflight.
            with path.open("xb") as raw:
                created.append(path)
                with wave.open(raw,"wb") as output:
                    output.setnchannels(1)
                    output.setsampwidth(2)
                    output.setframerate(RATE)
                    output.writeframes(struct.pack("<"+"h"*len(data),*data))
    except Exception:
        for path in reversed(created):
            path.unlink(missing_ok=True)
        raise
    return target


if __name__ == "__main__":
    import argparse
    parser=argparse.ArgumentParser()
    parser.add_argument("directory")
    args=parser.parse_args()
    run(args.directory)
