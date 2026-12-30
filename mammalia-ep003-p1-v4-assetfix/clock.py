import json, re, math, pathlib

def seconds(t):
    h, m, s = t.split(':')
    return int(h) * 3600 + int(m) * 60 + float(s)

md_text = pathlib.Path('master_direction.txt').read_text()
ts_text = pathlib.Path('timestamps.txt').read_text()
words = re.findall(r'\[([\d:.]+) --> ([\d:.]+)\](.*)', ts_text)
end_sec = seconds(words[-1][1])
p1_frames = math.ceil(end_sec * 30 - 1e-7)

beats = []
for bid, a, b, anc in re.findall(r'^(\d{2}) \| (\S+) --> (\S+)\nAnchor: (.*)', md_text, re.M):
    sa, sb = seconds(a), seconds(b)
    beats.append(dict(
        id=int(bid),
        start=sa,
        end=sb,
        local_frame=math.ceil(sa * 30 - 1e-7),
        anchor=anc.strip()
    ))

assert len(beats) == 40, f"Expected 40 beats, got {len(beats)}"
assert abs(end_sec - 330.320) < 1e-4, f"Unexpected end_sec: {end_sec}"
assert p1_frames == 9910, f"Unexpected p1_frames: {p1_frames}"
assert abs(beats[-1]['end'] - end_sec) < 1e-4
print(json.dumps(beats, indent=1))
