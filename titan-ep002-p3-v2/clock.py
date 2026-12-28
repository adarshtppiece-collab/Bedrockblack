import re, json,hashlib,math
from pathlib import Path
p=Path('timestamps.txt')
def seconds(m,sec):return round(int(m)*60+float(sec),3)
rows=[(seconds(a,b),seconds(c,d),w) for a,b,c,d,w in re.findall(r'^\[00:(\d+):([\d.]+) --> 00:(\d+):([\d.]+)\](.*)$',p.read_text(),re.M)]
assert rows[-1][1]==527.46 and all(a<=b for a,b,w in rows)
beats=[
(0,"Seabed continuation"),(6.74,"Water-ice"),(22.24,"Inside Titan"),(29.69,"Earlier ocean model"),(39.98,"Orbital tides"),(45.9,"Orbital motion"),(58.05,"Tidal deformation"),(63.38,"Cassini radio tracking"),(83.45,"Earlier ocean explanation"),(101.54,"Tidal lag"),(120.42,"2025 reanalysis"),(135.49,"Tidal dissipation"),(166.37,"Proposed slush interior"),(175.46,"Molecular packing"),(183.14,"Pressure"),(201.85,"Ice V and VI"),(204.02,"Ice flow"),(217.14,"Interstitial liquid"),(232.18,"Convection"),(257.86,"Surface organics"),(269.06,"Water pockets"),(289.62,"Temperature"),(309,"Uncertainty"),(331.06,"Shangri-La dunes"),(340.82,"Future arrival"),(349.46,"Dragonfly"),(351.41,"Eight rotors"),(371.22,"Power"),(380.69,"Sampling"),(386.9,"Selk"),(390.26,"Impact melt"),(408.13,"Crater field science"),(418.58,"Seismology"),(436.53,"P waves"),(440.34,"S waves"),(445.06,"Compare models"),(454,"Station observations"),(470.26,"Huygens"),(477.86,"Cassini"),(487.33,"Canyons"),(497.06,"Seas"),(505.78,"Unresolved interior"),(517.14,"Huygens"),(519.62,"Cassini"),(522.34,"Dragonfly"),(527.46,"end")]
Path('timeline.json').write_text(json.dumps([dict(start=t,end=e,action=name,whisper=''.join(w[2:] for a,_,w in rows if t<=a<e)) for (t,name),(e,_) in zip(beats,beats[1:])],indent=2))
Path('frames.txt').write_text(str(math.ceil(rows[-1][1]*30))+'\n')
Path('clock.inc').write_text('const float AUDIO_END=527.46f;\n')
