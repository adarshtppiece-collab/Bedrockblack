import json,re,math
def seconds(t):
 h,m,s=t.split(':')
 return int(h)*3600+int(m)*60+float(s)
beats=[]
for id,start,end,anchor in re.findall(r'BEAT (\d+) \| (\S+) – (\S+)\nASR anchor: (.*)',open('brief.txt').read()):
 beats.append(dict(id=int(id),start=seconds(start),end=seconds(end),frame=math.ceil(seconds(start)*30-1e-7),anchor=anchor))
words=re.findall(r'\[(\S+) --> (\S+)\]',open('timestamps.txt').read())
assert len(beats)==106 and seconds(words[-1][1])==beats[-1]['end']==582.88
assert int(open('frames.txt').read())==math.ceil(seconds(words[-1][1])*30)
print(json.dumps(beats,indent=1))
