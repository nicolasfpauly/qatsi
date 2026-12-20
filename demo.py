"""Render the engine's Degree notes using a simple electric piano, not OP-1 audio."""
import math,subprocess,sys,wave,array
notes=[list(map(int,row.split())) for row in subprocess.check_output([sys.argv[1],'music'],text=True).splitlines()]
rate=44100
beat=60/102
buf=[0.] * int((20*beat+1.5)*rate)
for i,ch in enumerate(notes):
 start=int((i*2*beat+.1)*rate)
 gate=beat*(3.6 if i==8 else 1.7)
 for m in ch:
  omega=math.tau*440*2**((m-69)/12)/rate
  for j in range(int(rate*(gate+1.1))):
   t=j/rate
   env=(1-math.exp(-t*190))*math.exp(-t*1.6-max(0,t-gate)*7)
   phase=omega*j
   buf[start+j]+=env*(math.sin(phase+.9*math.exp(-t*7)*math.sin(phase*2.005))+.26*math.sin(phase*1.003)+.1*math.sin(phase*3.001))
with wave.open(sys.argv[2],'wb') as f:
 f.setparams((2,2,rate,0,'NONE','NONE'))
 v=23000/max(map(abs,buf))
 pcm=array.array('h')
 for j,y in enumerate(buf):
  pcm.extend([round(v*(y+(.14*buf[j-10430] if j>=10430 else 0))),round(v*(y+(.16*buf[j-14500] if j>=14500 else 0)))])
 if sys.byteorder=='big':pcm.byteswap()
 f.writeframes(pcm.tobytes())
