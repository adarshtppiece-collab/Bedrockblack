import json,re,pathlib,math
P=pathlib.Path
def sec(t):
 h,m,s=t.split(':');return int(h)*3600+int(m)*60+float(s)
rows=[dict(start=sec(a),end=sec(b),word=w) for a,b,w in re.findall(r'\[([\d:.]+) --> ([\d:.]+)\](.*)',P('timestamps.txt').read_text())]
assert rows and all(x['start']<=x['end'] for x in rows)
end=rows[-1]['end']; frames=math.ceil(end*30)
P('frames.txt').write_text(str(frames))
P('clock.inc').write_text(f"const int TOTAL_FRAMES={frames};\nconst float TOTAL_SEC={frames/30:.6f}f;\nconst float AUDIO_END={end:.3f}f;\n")
# preserve Whisper token spacing, including split subwords, for audit; original file unchanged
P('script.txt').write_text(''.join(x['word'][2:] for x in rows).strip()+'\n')
beats=[(0,'Sun and Saturn'),(5.85,'Reveal river and ice landscape'),(16.4,'Return to atmosphere and orbit'),(39.12,'Cassini and attached Huygens'),(44.29,'Huygens separates'),(49.4,'Independent atmospheric entry'),(62.07,'Bow shock'),(77.91,'Pilot chute'),(82.2,'Main chute'),(85.83,'Heat shield drops'),(89.2,'Organic chemistry and haze'),(125.34,'Return to main chute'),(130.18,'Main chute release'),(131.5,'Stabilizer deployment'),(138.8,'Wind drift'),(154.48,'Dim daylight'),(171.78,'Methane weather'),(192.84,'Methane precipitation'),(213.76,'Runoff and erosion'),(229.88,'Adiri channels'),(260.61,'Approach landing site'),(270.75,'Touchdown'),(276.45,'Pebbles and surface'),(306.29,'Soft ground and methane'),(334.58,'Pressure'),(341.38,'Transmission to Cassini'),(356.53,'Orbital remote sensing'),(368.98,'Longitudinal dunes'),(398.79,'Northern seas'),(416.69,'2013 radar pass'),(428.96,'Vid Flumina radar'),(451.13,'Canyon descent'),(468.88,'Skyscraper comparison'),(487.2,'Liquid floor evidence'),(503.87,'Formation hypotheses'),(534.64,'Outlet to sea'),(end,'Part 2 boundary')]
P('timeline.json').write_text(json.dumps(dict(duration=end,frames=frames,words=rows,beats=[dict(start=a,end=b,visual=n) for (a,n),(b,_) in zip(beats,beats[1:])]),indent=1))
print(f'{len(rows)} timestamp tokens; {end:.3f}s; {frames} frames @30fps')
