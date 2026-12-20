"""Render host events with a synthetic plucked string. 120 bpm, 96 PPQN."""
import subprocess,sys,math,array,wave
events=[tuple(map(int,row.split())) for row in subprocess.check_output([sys.argv[1],sys.argv[3] if len(sys.argv)>3 else 'cells'],text=True).splitlines()]
sr=32000
mix=[0.]*(sr*(21 if len(sys.argv)>3 else 25))
for i,(tick,n,v) in enumerate(events):
 start=round(sr*tick/192)
 stop=tick+24
 gate=(stop-tick)/192
 w=math.tau*440*2**((n-69)/12)/sr
 for j in range(int((gate+.35)*sr)):
  x=j*w;t=j/sr
  env=v/100*(1-math.exp(-t*900))*math.exp(-2.4*t-max(0,t-gate)*19)
  mix[start+j]+=env*(math.sin(x)+.42*math.sin(x*2.001)+math.exp(-t*8)*(.34*math.sin(x*3.003)+.23*math.sin(x*4.008)+.08*math.sin(x*7.013)))
gain=25000/max(map(abs,mix))
pcm=array.array('h')
for i,s in enumerate(mix):
 for delay in (985,1342):
  pcm.append(int(gain*(s+(.10*mix[i-delay] if i>=delay else 0))))
if sys.byteorder=='big':pcm.byteswap()
with wave.open(sys.argv[2],'wb') as f:
 f.setparams((2,2,sr,0,'NONE','NONE'));f.writeframes(pcm.tobytes())
