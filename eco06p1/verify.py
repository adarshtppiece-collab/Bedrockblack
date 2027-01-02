import json,subprocess,sys
file,w,f=sys.argv[1:];w=int(w);f=int(f)
v,a=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams','-of','json',file]))['streams']
assert (v['width'],v['height'],v['pix_fmt'],v['codec_name'],int(v['nb_read_frames']),v['r_frame_rate'])==(w,w*9//16,'yuv420p','h264',450*f,str(f)+'/1')
assert a['codec_name']=='aac' and a['channels']==2 and a['sample_rate']=='48000'
for s in [v,a]:assert abs(float(s['duration'])-450)<.01
assert int(a['bit_rate'])>=192000
pts=subprocess.check_output(['ffprobe','-v','error','-select_streams','v','-show_entries','packet=pts_time','-of','csv=p=0',file],text=True).splitlines()
assert all(abs(float(p)-i/f)<.001 for i,p in enumerate(sorted(pts,key=float)))
print(file,v['nb_read_frames'],v['duration'],a['bit_rate'])
