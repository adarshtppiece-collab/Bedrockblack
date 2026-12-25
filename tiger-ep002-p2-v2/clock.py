import json,re,pathlib
P=pathlib.Path
def sec(t):
 h,m,s=t.split(':');return int(h)*3600+int(m)*60+float(s)
words=[dict(start=sec(a),end=sec(b),word=w.strip()) for a,b,w in re.findall(r'\[([\d:.]+) --> ([\d:.]+)\](.*)',P('timestamps.txt').read_text())]
assert words[-1]['end']==493
P('timeline.json').write_text(json.dumps(words,indent=1))
P('frames.txt').write_text('14790')
print(len(words),'word and punctuation cues, 14790 frames')
