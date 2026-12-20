/* Main, Voicing, Strum, Prog and the Listen overlay. */
static int page,more,stepMode,preset=3,step,started,rule,colour,leading;
static int progTonic;
static int direction,speed,human,contour,listen,bypass,learn[6],nlearn;
static int keyNow=-1,inputNow=53,ids[6],sounding[6],active,held[24],order[24],depth;
static int impact=100,heldImpact[24];
static int queued,age,prior=-1;
static unsigned rng=17;
static unsigned rnd(void){rng=rng*1664525u+1013904223u;return rng>>16;}
#include "patterns.h"
static int pending[MAX_HITS],delay[MAX_HITS],velocity[MAX_HITS];
enum {ONCE,LOOP,HOLD};
typedef struct {int bank,tonic,slot,key,mode,attack;} Phrase;
static Phrase liveProg,armed;
static int playing,waiting,progMode,rate=3,beatTick,elapsed,browsing;
static const int periods[]={96,192,384,768,1536};
static int prog(void){return page==2||playing||stepMode;}
static int symbol(void){return songs[preset][2+step];}
static int letter(int input){static const int degree[]={0,0,1,1,2,3,3,4,4,5,5,6};return degree[pc(input)];}
static void phraseChord(Chord *c,int bank,int slot,int tonic){
 Config z=cfg;
 const signed char *p=progression[songs[bank][2+slot]];
 int root=pc(tonic+p[0]);root+=root>6?48:60;
 z.degree=0;z.tonic=0;z.quality=p[1];z.ext=p[2];z.alter=p[3];
 if(p[4]>=0)z.bass=0;
 build(c,root,z);
 if(p[4]>=0){int base=pc(tonic+p[4])+48;while(base>=c->pitch[0])base-=12;add(c,base);}
}
static void chord(Chord *c,int input){
 Config z=cfg;
 if(playing){
  phraseChord(c,liveProg.bank,liveProg.slot,liveProg.tonic);
 }else if(page==2 && keyNow<0){
  phraseChord(c,preset,step,progTonic);
 }else if(stepMode){
  phraseChord(c,preset,step,cfg.tonic);
 }else if(z.degree){
  z.ext=colour==3?2:colour==4?6:0;z.alter=0;
  int k=pc(input),black=k==1||k==3||k==6||k==8||k==10;
  if(black&&rule){z.degree=0;z.quality=rule==1?0:1;z.ext=0;}
  build(c,input,z);
  if(black&&rule==1){c->count=1;c->pitch[0]=c->root;}
  else if(colour==1||colour==2){z.degree=0;z.tonic=0;z.quality=colour==1?4:3;build(c,c->root,z);}
 }else build(c,input,z);
 if(!playing&&!stepMode&&listen==2&&nlearn){
  int shift=input-60;c->count=0;c->root=learn[0]+shift;
  for(int i=0;i<nlearn;i++)add(c,learn[i]+shift);
  c->quality=2;c->extension=0;c->alteration=0;
  for(int q=0;q<7;q++)for(int e=0;e<9;e++){
   Chord test;Config t={.quality=q,.ext=e};build(&test,c->root,t);
   if(test.count!=c->count)continue;
   int i=0;while(i<c->count&&test.pitch[i]==c->pitch[i])i++;
   if(i==c->count){c->quality=q;c->extension=e;return;}
  }
 }
}
static const int ticks[]={0,4,8,12,16,24,32,48,64,96,128,192};
static int running,idx,remaining,phase,seq[MAX_HITS],length,jitter;
static Chord repeating;
static void releaseVoices(void){while(active)cm_off(ids[--active]);}
static void silence(void){running=queued=0;releaseVoices();keyNow=-1;}
static void stopAll(void){waiting=playing=beatTick=elapsed=0;silence();depth=started=0;prior=-1;if(listen==1)listen=0;}
static void panic(void){stopAll();inputNow=cfg.degree||listen==2?60:53;}
static void emit(int note,int vel){
 if(active>=6||(unsigned)note>127)return;
 for(int i=0;i<active;i++)if(sounding[i]==note)return;
 sounding[active]=note;
 int scaled=(vel*impact+50)/100;
 int id=cm_on(note,keyNow,scaled<1?1:scaled>127?127:scaled);
 if(id>=0)ids[active++]=id;
}
static void pluck(int note,int vel){
 for(int i=0;i<active;i++)if(sounding[i]==note){
  cm_off(ids[i]);--active;ids[i]=ids[active];sounding[i]=sounding[active];break;
 }
 emit(note,vel);
}
/* Extend short voicings upward in octaves for the additive cells. */
static int pitchAt(const Chord *c,int i){
 int n=c->count,p=c->pitch[i%n];
 if(i>=n){
  int oct=1+(c->pitch[n-1]-c->pitch[0])/12;
  p+=12*oct*(i/n);while(p>127)p-=12;
 }
 return p;
}
static int accent(int i){
 if(direction==P_GLASS)return (i==0||i==3||i==6)?108:83;
 if(direction==P_TRAVIS)return i%2?80:98;
 if(direction==P_PICK)return i==3?94:86;
 return 100;
}
static void nextHit(void){
 if(!idx)length=pattern(direction,repeating.count,seq,1);
 int rank=seq[idx];
 if(direction==P_PHASE)rank=(rank+phase)%repeating.count;
 releaseVoices();
 int vel=accent(idx);
 if(contour==1&&length>1)vel-=40*idx/(length-1);
 emit(pitchAt(&repeating,rank),vel);
 int period=ticks[speed],span=period;
 if(contour==2&&length>1){
  int a=idx*(length-idx),b=(idx+1)*(length-idx-1);
  span+=period*b/(2*length)-period*a/(2*length);
 }
 int next=human&&idx+1<length?(int)(rnd()%(1+period*human/100)):0;
 remaining=span+next-jitter;if(remaining<1)remaining=1;jitter=next;
 if(++idx==length){idx=0;if(direction==P_PHASE)phase=(phase+1)%repeating.count;}
}
static void advanceNotes(void){
 if(running){if(--remaining<=0)nextHit();return;}
 if(!queued||keyNow<0)return;
 ++age;
 while(queued&&age>=delay[queued-1]){--queued;pluck(pending[queued],velocity[queued]);}
}
static void play(int key,int note){
 Chord c;chord(&c,note);
 int repeat=cfg.hold!=ONCE&&speed&&c.count;
 if(!repeat||!running)silence();
 keyNow=key;inputNow=note;
 if(leading&&prior>=0&&cfg.inv==0&&c.count>1){
  int best=0,d=200;
  for(int i=0;i<c.count;i++){int v=c.pitch[i]-prior;if(v<0)v=-v;if(v<d){d=v;best=i;}}
  for(int i=0;i<best;i++){int p=c.pitch[0]+12;
   for(int j=1;j<c.count;j++){c.pitch[j-1]=c.pitch[j];if(p==c.pitch[j])p+=12;}
   c.count--;add(&c,p);}
 }
 if(!c.count){silence();return;}
 prior=c.pitch[0];
 if(repeat){
  int changed=repeating.count!=c.count;
  repeating=c;
  if(!running){idx=phase=jitter=0;running=1;nextHit();}
  else if(changed){length=pattern(direction,c.count,seq,1);idx%=length;phase%=c.count;}
  return;
 }
 age=0;
 if(!speed||c.count<2){for(int i=0;i<c.count;i++)emit(c.pitch[i],100);return;}
 int orderNotes[MAX_HITS],hits=pattern(direction,c.count,orderNotes,1);
 int n=hits-1,span=ticks[speed],last=0;
 emit(pitchAt(&c,orderNotes[0]),accent(0));
 for(int i=1;i<hits;i++){
  int t=contour==2?span*i*(2*n-i)/(n*n):span*i/n;
  if(human)t+=rnd()%(1+span*human/100);
  if(direction>=P_BOUNCE&&t<=last)t=last+1;
  last=t;
  int j=n-i;pending[j]=pitchAt(&c,orderNotes[i]);delay[j]=t;
  int v=accent(i);
  velocity[j]=v-(contour==1?(direction<P_BOUNCE?8*((t/(speed+1))%6):40*i/n):0);
 }
 queued=n;
}
static void removeKey(int k){
 for(int i=0;i<depth;i++)if(order[i]==k){
  --depth;for(;i<depth;i++)order[i]=order[i+1];break;
 }
}
/* A queued selection owns its snapshot. Browsing cannot rewrite the next beat. */
static void playPhrase(void){
 if(!waiting&&!browsing&&preset==liveProg.bank&&progTonic==liveProg.tonic)step=liveProg.slot;
 impact=liveProg.attack;
 play(liveProg.key,inputNow);
}
static void launch(void){
 liveProg=armed;waiting=0;playing=1;depth=0;elapsed=0;started=1;
 playPhrase();
}
static void advance(void){
 int changed=0,wasRunning=running;
 if(++beatTick==96)beatTick=0;
 if(waiting&&!beatTick){launch();changed=1;}
 else if(playing&&liveProg.mode!=ONCE&&++elapsed>=periods[rate]){
  elapsed=0;liveProg.slot=(liveProg.slot+1)%songs[liveProg.bank][1];playPhrase();changed=1;
 }
 if(!changed||wasRunning)advanceNotes();
}
static int requestPhrase(int k,int attack){
 if(playing&&liveProg.mode==HOLD&&liveProg.key==k&&!waiting&&!browsing){stopAll();return 1;}
 if(progMode==ONCE&&started&&!browsing)step=(step+1)%songs[preset][1];
 armed=(Phrase){preset,progTonic,step,k,progMode,attack};browsing=0;
 if(keyNow>=0&&beatTick){waiting=1;}
 else{beatTick=0;launch();}
 return 1;
}
static int strikeKey(int k,int pitch,int attack){
 if((unsigned)k>=24||bypass)return 0;
 removeKey(k);
 if(page==2)return requestPhrase(k,attack);
 impact=heldImpact[k]=attack;
 if(playing||waiting){playing=waiting=started=0;depth=0;keyNow=-1;}
 if(keyNow<0&&!running)beatTick=0;
 if(listen==1){
  held[k]=pitch;
  for(int i=0;i<nlearn;i++)if(learn[i]==pitch){order[depth++]=k;return 1;}
  if(nlearn<6){
   int j=nlearn++;while(j>0&&learn[j-1]>pitch){learn[j]=learn[j-1];j--;}learn[j]=pitch;
   keyNow=k;emit(pitch,100);
  }
  order[depth++]=k;return 1;
 }
 if(cfg.hold==HOLD&&keyNow==k){silence();depth=0;return 1;}
 if(stepMode){if(started)step=(step+1)%songs[preset][1];started=1;}

 held[k]=pitch;order[depth++]=k;play(k,pitch);return 1;
}
static void noteUp(int k){
 if((unsigned)k>=24)return;
 removeKey(k);
 if(waiting&&k==armed.key&&(armed.mode==LOOP||(armed.mode==ONCE&&cfg.hold!=HOLD)))waiting=0;
 if(playing){
  if(k==liveProg.key&&liveProg.mode!=HOLD&&(liveProg.mode==LOOP||cfg.hold!=HOLD)){
   playing=0;silence();
  }
  return;
 }
 if(listen==1){if(!depth){silence();listen=nlearn?2:0;inputNow=60;}return;}
 if(k!=keyNow||cfg.hold==HOLD)return;
 if(!depth||stepMode)silence();else{int prev=order[depth-1];impact=heldImpact[prev];play(prev,held[prev]);}
}
static int residual[2][4];
static void turn(int mode,int knob,int delta,int shift){
 if(mode||(unsigned)knob>=4)return;
 int *sum=&residual[!!shift][knob];*sum+=delta;int d=*sum/1024;*sum-=d*1024;if(!d)return;
 if(page==1&&shift){
  if(knob==1){
   direction=bound(direction+d,P_COUNT-1);
   if(running){phase=0;length=pattern(direction,repeating.count,seq,1);idx%=length;}
  }
  if(!knob)speed=bound(speed+d,11);
  if(cfg.hold&&!speed)speed=1;
  if(knob==2)human=bound(human+d,10);
  if(knob==3)contour=bound(contour+d,2);
 }else if(page==2){
  if(shift&&knob==3){rate=bound(rate+d,4);return;}
  browsing=1;
  if(!knob)progTonic=bound(progTonic+d,11);
  if(knob==1){int family=bound(songs[preset][0]+d,6);preset=0;while(preset<68&&songs[preset][0]!=family)preset++;}
  if(knob==2)preset=bound(preset+d,68);
  step=knob==3?bound(step+d,songs[preset][1]-1):0;started=0;return;
 }else if(shift){
  if(!knob)cfg.inv=bound(cfg.inv+d,5);
  if(knob==1)cfg.bass=bound(cfg.bass+d,4);
  if(knob==2)leading=d>0;
  if(knob==3){if(listen==1)panic();int m=bound((stepMode?2:cfg.degree)+d,2);stepMode=m==2;cfg.degree=m==1;listen=0;}
 }else if(stepMode){
  if(!knob)cfg.tonic=bound(cfg.tonic+d,11);
  if(knob==1)cfg.inv=bound(cfg.inv+d,5);
  if(knob==2)cfg.bass=bound(cfg.bass+d,4);
  if(knob==3){step=bound(step+d,songs[preset][1]-1);started=0;}
 }else if(cfg.degree){
  if(!knob)cfg.tonic=bound(cfg.tonic+d,11);
  if(knob==1)cfg.scale=bound(cfg.scale+d,3);
  if(knob==2)colour=bound(colour+d,4);
  if(knob==3)rule=bound(rule+d,2);
 }else{
  if(!knob){if(keyNow<0&&!listen)inputNow=53;cfg.tonic=bound(cfg.tonic+d,11);}
  if(knob==1)cfg.quality=bound(cfg.quality+d,6);
  if(knob==2)cfg.ext=bound(cfg.ext+d,8);
  if(knob==3){
   int path[4],n=0,at=0;
   for(int i=0;i<4;i++)if(allowed(cfg.quality,cfg.ext,i)){if(i==cfg.alter)at=n;path[n++]=i;}
   cfg.alter=path[bound(at+d,n-1)];
  }
  if(cfg.quality==2)cfg.ext=0;
  if(!allowed(cfg.quality,cfg.ext,cfg.alter))cfg.alter=0;
 }
 if(keyNow>=0&&listen!=1&&(!playing||shift))play(keyNow,inputNow);
}
static void pageReset(int shift){
 int keepHold=cfg.hold,keepInput=inputNow;
 panic();
 for(int i=0;i<4;i++)residual[0][i]=residual[1][i]=0;
 if(page==1&&shift){cfg.hold=direction=speed=human=contour=0;inputNow=keepInput;return;}
 cfg.hold=keepHold;
 if(page==2){preset=3;step=progTonic=progMode=browsing=0;rate=3;inputNow=keepInput;return;}
 if(shift){cfg.inv=cfg.bass=leading=stepMode=cfg.degree=0;inputNow=keepInput;return;}
 listen=nlearn=0;
 if(stepMode){step=cfg.tonic=cfg.inv=cfg.bass=0;}
 else if(cfg.degree){cfg.tonic=cfg.scale=colour=rule=0;}
 else{inputNow=53;cfg.tonic=cfg.quality=cfg.alter=0;cfg.ext=3;}
}
static void press(int mode,int knob,int shift){
 if(shift&&knob==3){stopAll();bypass=0;return;}
 if(mode)return;
 if(knob==2){pageReset(shift);return;}
 if(page==2&&shift&&knob==0){
  progMode=(progMode+1)%3;
  if(waiting)armed.mode=progMode;
  else if(playing&&!browsing){
   liveProg.mode=progMode;elapsed=0;
   if(progMode==ONCE&&cfg.hold!=HOLD)stopAll();
  }
  return;
 }
  if(page==1&&shift&&knob==0){
   cfg.hold=(cfg.hold+1)%3;
   if(cfg.hold&&!speed)speed=5;
   if(listen!=1&&keyNow>=0){
    if(!playing&&!depth&&cfg.hold!=HOLD)silence();else play(keyNow,inputNow);
   }
   return;
  }
 if(shift)return;
 if(knob==0){
  if(listen==1)panic();
  page=(page+1)%3;return;
 }
 if(knob==3){panic();listen=0;int m=((stepMode?2:cfg.degree)+1)%3;stepMode=m==2;cfg.degree=m==1;inputNow=cfg.degree?60:53;return;}
 if(knob==1){
  if(page==1)return;
  if(page==2){step=started=0;browsing=1;}
  else if(prog()){panic();step=0;}
  else if(!cfg.degree){int was=listen;panic();listen=was?0:1;nlearn=0;}
 }
}
