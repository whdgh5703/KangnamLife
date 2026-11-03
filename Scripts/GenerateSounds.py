# -*- coding: utf-8 -*-
"""
Makes the placeholder sounds (UI click, checklist chime, step complete, clear fanfare, footsteps)
as WAV files in SourceAssets/Audio, then imports them to /Game/KangnamLife/Audio when run inside Unreal.
Replace the assets with real sounds later; keep the asset names and the game picks them up.

Plain Python works too (only writes the WAVs):  python Scripts/GenerateSounds.py
"""

import math
import os
import random
import struct
import wave

RATE = 44100
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(ROOT, "SourceAssets", "Audio")
ASSET_DIR = "/Game/KangnamLife/Audio"


def tone(freq, length, volume=0.5, decay=8.0, harmonics=((1, 1.0), (2, 0.25), (3, 0.1))):
    """A plucked bell-like note: a few sine harmonics with an exponential fade."""
    count = int(RATE * length)
    attack = int(RATE * 0.004)
    samples = []
    for i in range(count):
        t = i / RATE
        env = math.exp(-decay * t) * min(1.0, i / max(attack, 1))
        value = sum(weight * math.sin(2 * math.pi * freq * mult * t) for mult, weight in harmonics)
        samples.append(volume * env * value)
    return samples


def mix(*parts):
    """Adds sample lists together; each part is (start_seconds, samples)."""
    length = max(int(start * RATE) + len(s) for start, s in parts)
    out = [0.0] * length
    for start, s in parts:
        offset = int(start * RATE)
        for i, value in enumerate(s):
            out[offset + i] += value
    return out


def footstep(seed):
    """A soft thud: low sine plus filtered noise, both fading fast."""
    rng = random.Random(seed)
    count = int(RATE * 0.12)
    cutoff = rng.uniform(0.08, 0.16)
    thump = rng.uniform(70.0, 110.0)
    low = 0.0
    samples = []
    for i in range(count):
        t = i / RATE
        low += cutoff * (rng.uniform(-1.0, 1.0) - low)
        env = math.exp(-38.0 * t) * min(1.0, i / (RATE * 0.002))
        samples.append(env * (0.9 * low + 0.45 * math.sin(2 * math.pi * thump * t)))
    return samples


def write(name, samples):
    peak = max(1e-6, max(abs(s) for s in samples))
    gain = min(1.0, 0.89 / peak)
    path = os.path.join(OUT_DIR, name + ".wav")
    with wave.open(path, "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes(b"".join(struct.pack("<h", int(s * gain * 32767)) for s in samples))
    return path


def generate():
    os.makedirs(OUT_DIR, exist_ok=True)
    c5, e5, g5, c6 = 523.25, 659.25, 783.99, 1046.5
    sounds = {
        "S_UI_Click": tone(1400, 0.06, 0.4, 60.0, ((1, 1.0), (2, 0.2))),
        "S_Progress": mix((0.0, tone(880, 0.25, 0.4, 14.0)), (0.09, tone(1318.5, 0.4, 0.4, 9.0))),
        "S_StepComplete": mix((0.0, tone(c5, 0.3, 0.35, 10.0)), (0.1, tone(e5, 0.3, 0.35, 10.0)),
                              (0.2, tone(g5, 0.6, 0.35, 5.0)), (0.2, tone(c6, 0.6, 0.2, 5.0))),
        "S_Clear": mix((0.0, tone(c5, 0.4, 0.3, 6.0)), (0.15, tone(e5, 0.4, 0.3, 6.0)),
                       (0.3, tone(g5, 0.4, 0.3, 6.0)), (0.45, tone(c6, 1.6, 0.3, 2.0)),
                       (0.45, tone(g5, 1.6, 0.2, 2.0)), (0.45, tone(e5, 1.6, 0.2, 2.0))),
    }
    for i in range(4):
        sounds["S_Footstep_%02d" % (i + 1)] = footstep(i + 7)
    return [write(name, samples) for name, samples in sounds.items()]


def import_to_unreal(paths):
    import unreal

    tasks = []
    for path in paths:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", path)
        task.set_editor_property("destination_path", ASSET_DIR)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    unreal.log("Imported %d sounds to %s" % (len(tasks), ASSET_DIR))


if __name__ == "__main__":
    written = generate()
    print("Wrote %d sounds to %s" % (len(written), OUT_DIR))
    try:
        import unreal  # noqa: F401
    except ImportError:
        pass
    else:
        import_to_unreal(written)
