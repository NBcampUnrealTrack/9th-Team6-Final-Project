"""Synthesize and import short one-shot finisher accents for the skill montages."""

import array
import math
import random
import wave

import unreal as u


# Duration, tonal voices, sweep, low-end weight, noise weight and brightness.
PROFILES = {
    "aura": (.52, (164.81, 329.63, 493.88), .10, .18, .11, .72),
    "nature": (.47, (392, 587.33, 783.99), -.14, .06, .20, .99),
    "buffs": (.62, (220, 329.63, 440), .01, .19, .13, .59),
    "blessing": (.76, (261.63, 392, 523.25, 659.25), .00, .04, .03, .71),
    "melee": (.44, (142, 287, 691), -.32, .53, .37, .80),
    "laser": (.48, (286, 572, 1144), -.38, .24, .24, 1.0),
    "clone": (.55, (247, 364.6, 494, 823), -.16, .17, .28, .72),
    "boss": (.86, (98, 146.83, 392), -.34, .65, .39, .66),
    "swirl": (.61, (349.23, 523.25, 698.46), .16, .24, .31, .88),
    "combo": (.51, (122, 217, 438), -.27, .43, .40, 1.0),
}


def make_wave(path, name, variation=""):
    duration, tones, sweep, low, noise, brightness = PROFILES[name]
    rng = random.Random(name + variation)
    if variation:
        duration *= rng.uniform(.92, 1.10)
        ratio = rng.choice((.84, .9439, 1.0, 1.1225, 1.1892))
        tones = tuple(hz * ratio for hz in tones)
        sweep *= rng.uniform(.84, 1.17)
        low *= rng.uniform(.82, 1.22)
        noise *= rng.uniform(.85, 1.13)
    rate = 48000
    fade_in = .005
    response = .022 if name in ("combo", "clone", "swirl") else .043
    samples, previous_noise, smooth_noise = [], 0., 0.
    for frame in range(round(duration * rate)):
        t = frame / rate
        gain = min(1., t / fade_in) * min(1., (duration - t) / .09)
        white = rng.uniform(-1, 1)
        smooth_noise = smooth_noise * .84 + white * .16
        grains = (white - previous_noise) * brightness * .38 + smooth_noise * .8
        previous_noise = white
        grit = grains * noise * (math.exp(-t * 18) + .20 * math.exp(-max(0., t - response) * 30))
        weight = low * math.sin(math.tau * (75 * t - 21 * t * t)) * math.exp(-t * 8)
        tone = 0.
        for index, hz in enumerate(tones):
            time = max(0., t - index * response)
            if time == 0.:
                continue
            envelope = min(1., time / .022) * math.exp(-time * (6 + index * 1.6))
            phase = math.tau * hz * (time + sweep * time * time)
            tone += ((math.sin(phase) + .17 * brightness * math.sin(phase * 2.01)) * envelope) * .32 / (1 + index * .64)
        samples.append(math.tanh((weight + grit + tone) * 1.28) * gain)
    peak = max(abs(sample) for sample in samples)
    ceiling = .66 if name in ("blessing", "buffs", "nature") else .82
    pcm = array.array("h", (round(sample * ceiling * 32767 / peak) for sample in samples))
    with wave.open(str(path), "wb") as stream:
        stream.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        stream.writeframes(pcm.tobytes())


def build_sounds(root, destination):
    entries = [(f"S_NewSkill_{profile}", profile, "") for profile in PROFILES]
    import_accents(root, destination, entries)


def import_accents(root, destination, entries):
    output = root / "Saved/NewSkillSFX"
    output.mkdir(parents=True, exist_ok=True)
    tasks = []
    for name, profile, variation in entries:
        existing = f"{destination}/{name}"
        if u.EditorAssetLibrary.does_asset_exist(existing):
            continue
        wav = output / f"{name}.wav"
        make_wave(wav, profile, variation)
        task = u.AssetImportTask()
        task.filename = str(wav)
        task.destination_path = destination
        task.destination_name = name
        task.automated = True
        task.save = True
        tasks.append(task)
    if tasks:
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for name, _, _ in entries:
        sound = u.load_asset(f"{destination}/{name}")
        if not isinstance(sound, u.SoundWave):
            raise RuntimeError(f"Finisher SFX was not imported: {name}")
