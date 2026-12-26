import json, re, pathlib, math

P = pathlib.Path
def sec(t):
    h, m, s = t.split(':')
    return int(h) * 3600 + int(m) * 60 + float(s)

words = [
    dict(start=sec(a), end=sec(b), word=w.strip())
    for a, b, w in re.findall(r'\[([\d:.]+) --> ([\d:.]+)\](.*)', P('timestamps.txt').read_text())
]
audio_end = words[-1]['end']
hold_sec = 2.500
total_sec = round(audio_end + hold_sec, 3)
total_frames = int(round(total_sec * 30))

# Key sequence timestamps from verified Whisper cues
cues = [
    0.000,   # 0: Opening orbit (2B km)
    7.280,   # 1: Looking at Titan from orbit
    26.160,  # 2: Now watch, we're dropping in
    28.400,  # 3: 6 km/s Huygens entry
    39.600,  # 4: 1,000 km plasma glow
    46.410,  # 5: Sunlight hits methane/nitrogen -> tholins
    56.560,  # 6: Track one hero tholin speck
    67.040,  # 7: 150 km parachutes open
    72.240,  # 8: Wind grabs us >400 km/h
    86.640,  # 9: Look at light changing (dim Sun)
    105.200, # 10: 60-80 km turbulent -> eerily quiet
    117.600, # 11: 30 km methane rain starts
    127.680, # 12: Earth 9 m/s comparison
    133.220, # 13: Titan 1.6 m/s slow-mo droplet
    159.530, # 14: Liquid methane hits lens
    167.140, # 15: Keep dropping 5km, 2km, 500m
    172.290, # 16: Haze clears, drainage channels
    181.930, # 17: Huygens touchdown 12:38 UTC
    189.760, # 18: Surface beside Huygens, 5-10cm ice pebbles
    206.160, # 19: Warmth evaporates methane puff
    218.410, # 20: 1.45 bar pressure, 1 m/s breeze
    233.170, # 21: 71 minutes -> Cassini dips below horizon
    247.190, # 22: Lift off floodplain, head north over dunes
    258.880, # 23: 2013 Cassini radar pass
    271.040, # 24: Drop down into Vid Flumina
    286.310, # 25: Fly inside narrow ice cliff canyon
    307.740, # 26: 50-story skyscraper x3 scale (170m -> 510m)
    326.500, # 27: Look down at mirror-like liquid methane floor
    346.700, # 28: Cliffs pull apart into jagged shoreline
    357.760, # 29: Open horizon of pitch-black Ligeia Mare
    366.000, # 30: Audio end -> 2.500s exact Part 2 boundary hold
    368.500, # 31: Final frame
]

P('timeline.json').write_text(json.dumps(words, indent=1))
P('frames.txt').write_text(str(total_frames))
P('clock.inc').write_text(
    f"const int TOTAL_FRAMES={total_frames};\n"
    f"const float TOTAL_SEC={total_sec:.3f}f;\n"
    f"const float AUDIO_END={audio_end:.3f}f;\n"
    "const double at[]={" + ",".join(f"{c:.3f}" for c in cues) + "};\n"
    f"const int NUM_BEATS={len(cues)-1};\n"
)
print(f"{len(words)} word/punctuation cues, {total_sec:.3f}s ({total_frames} frames @ 30fps)")
