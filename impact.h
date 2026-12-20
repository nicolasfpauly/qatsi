/* Sample KeyVel only on a physical attack. MIDI has no accelerometer strike.
   100 is QATSI's neutral dynamic, also used if KeyVel is disabled. */
static int readImpact(int key,int midi,int (*sense)(int,int)){
 if(midi||!sense)return 100;
 int v=sense(key,127);
 return v>=1&&v<=127?v:100;
}
