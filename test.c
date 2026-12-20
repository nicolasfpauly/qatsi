#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#define OP1_HOST
#include "impact.h"
static int trace,when,lastVel[128],latest;
static int live[128],on,off;
static int cm_on(int n,int key,int vel){assert(vel>0&&vel<=127);assert(key>=0&&key<24);if(n<0||n>127)return -1;if(live[n]){fprintf(stderr,"duplicate pitch %d on call %d\n",n,on);abort();}if(trace)printf("%d %d %d\n",when,n,vel);latest=lastVel[n]=vel;live[n]=1;on++;return 256+n;}
static void cm_off(int id){assert(id>=256&&id<384&&live[id-256]);live[id-256]=0;off++;}
#include "engine.h"
#include "screen.h"
static int noteDown(int k,int pitch){return strikeKey(k,pitch,100);}
static int calls,fakeVel;
static int sensor(int k,int base){assert(k==7&&base==127);calls++;return fakeVel;}
static void dynamics(void){
 assert(readImpact(7,0,NULL)==100&&readImpact(7,1,sensor)==100&&!calls);
 assert(readImpact(7,0,sensor)==100);
 for(fakeVel=1;fakeVel<=127;fakeVel++){
  strikeKey(7,60,readImpact(7,0,sensor));
  assert(active==4&&lastVel[60]==fakeVel&&lastVel[64]==fakeVel&&lastVel[67]==fakeVel&&lastVel[71]==fakeVel);
  noteUp(7);
 }
 assert(calls==128);
 strikeKey(7,60,25);strikeKey(9,62,112);assert(latest==112);noteUp(9);assert(latest==25);panic();
 listen=1;strikeKey(7,60,21);strikeKey(11,64,80);assert(lastVel[60]==21&&lastVel[64]==80);panic();
 listen=nlearn=0;direction=P_GLASS;speed=5;
 strikeKey(7,60,50);assert(latest==54);
 for(int t=0;t<24;t++)advance();
 assert(latest==42);panic();
 cfg.hold=HOLD;strikeKey(7,60,50);noteUp(7);assert(latest==54);
 for(int t=0;t<24;t++)advance();
 assert(latest==42);strikeKey(9,62,100);
 for(int t=0;t<24;t++)advance();
 assert(latest==83);panic();
 direction=0;speed=0;cfg.hold=ONCE;progMode=HOLD;page=2;rate=0;
 strikeKey(7,60,23);noteUp(7);advance();strikeKey(9,62,104);noteUp(9);
 assert(waiting&&latest==23);
 for(int t=1;t<96;t++)advance();
 assert(latest==104&&!waiting&&playing);
 for(int t=0;t<96;t++)advance();
 assert(latest==104);panic();assert(on==off);
 puts("KeyVel: all 127 levels, key priority, Listen, Strum, HOLD and queued Prog passed");
}
int main(int argc,char **argv){
 if(argc>1&&!strcmp(argv[1],"impact")){dynamics();return 0;}
 if(argc>1&&!strcmp(argv[1],"music")){
  int keys[]={60,64,65,67,69,65,62,67,60};
  colour=3;cfg=(Config){.degree=1,.ext=3,.bass=1};
  for(int i=0;i<9;i++){
   Chord c;chord(&c,keys[i]);for(int j=0;j<c.count;j++)printf("%d ",c.pitch[j]);puts("");
  }
  return 0;
 }
 if(argc>1&&!strcmp(argv[1],"pluck")){
  speed=11;trace=1;
  for(direction=3;direction<P_GLASS;direction++){
   for(int j=0;j<2;j++){
    int start=(direction-3)*480+j*240;
    cfg.quality=j;cfg.ext=3-j;when=start;noteDown(j?4:0,j?57:53);
    for(int i=1;i<=216;i++){when=start+i;advance();}
    noteUp(j?4:0);
   }
  }
  return 0;
 }
 if(argc>1&&!strcmp(argv[1],"handoff")){
  trace=1;press(0,0,0);turn(0,1,P_GLASS*1024,1);press(0,0,1);press(0,0,1);
  noteDown(7,60);noteUp(7);
  for(when=1;when<3840;when++){
   if(when==300){press(0,0,0);turn(0,2,1024,0);turn(0,2,-1024,0);}
   if(when==512){press(0,0,1);press(0,0,1);}
   if(when==725){noteDown(7,60);noteUp(7);}
   if(when==850){press(0,0,0);press(0,0,0);}
   if(when==2304)turn(0,1,1024,1);
   advance();
   assert(playing==(when>=768));
  }
  press(0,3,1);assert(on==160&&on==off);return 0;
 }
 if(argc>1&&!strcmp(argv[1],"cells")){
  speed=5;trace=1;cfg.hold=LOOP;
  for(direction=P_GLASS;direction<P_COUNT;direction++){
   when=(direction-P_GLASS)*768;noteDown(0,53);
   for(int t=1;t<768;t++){when++;if(t==384){noteDown(5,58);noteUp(0);}advance();}
   noteUp(5);
  }
  return 0;
 }
 if(argc>1){
  if(!strncmp(argv[1],"cell",4)){
   page=1;more=1;direction=P_GLASS+argv[1][4]-48;speed=argv[1][6]?atoi(argv[1]+6):5;cfg.hold=argv[1][5]-48;assert(cfg.hold<=2&&speed<=11&&direction<P_COUNT);
   goto draw;
  }
  if(!strcmp(argv[1],"minor")){
   press(0,1,0);int ns[]={61,64,68,71,75};
   for(int i=0;i<5;i++)noteDown(ns[i]-53,ns[i]);
   for(int i=0;i<5;i++)noteUp(ns[i]-53);
   assert(listen==2&&nlearn==5);
  }
  if(!strcmp(argv[1],"degree")){press(0,3,0);turn(0,2,-3072,0);}
  noteDown(7,argc>1&&!strcmp(argv[1],"degree")?62:60);
  if(!strncmp(argv[1],"focus",5)){
   noteUp(7);press(0,2,0);
   if(argv[1][5]!='0'){press(0,0,0);turn(0,0,6144,1);turn(0,2,3072,1);}
   if(argv[1][5]=='2')more=1;
   if(argv[1][5]=='3')press(0,0,0);
  }
  if(!strncmp(argv[1],"motif",5)){
   noteUp(7);noteDown(0,53);
   press(0,0,0);turn(0,0,11264,1);turn(0,1,(argv[1][5]-48)*1024,1);more=1;
  }
  if(!strcmp(argv[1],"accel")){press(0,0,0);turn(0,0,6144,1);turn(0,2,3072,1);turn(0,3,2048,1);more=1;}
  if(!strcmp(argv[1],"strum")){press(0,0,0);turn(0,0,6144,1);turn(0,2,3072,1);more=1;}
  if(!strncmp(argv[1],"progmode",8)){
   page=2;progMode=argv[1][8]-48;
   if(progMode){noteDown(2,55);more=progMode==2;}
  }
  if(!strcmp(argv[1],"p69")){page=2;preset=68;}
  if(!strcmp(argv[1],"prog")){press(0,0,0);press(0,0,0);}
  if(!strcmp(argv[1],"voice"))more=1;
  if(!strcmp(argv[1],"listen")){cfg.quality=2;cfg.ext=0;cfg.tonic=4;press(0,1,0);}
  if(!strcmp(argv[1],"step")){press(0,3,0);press(0,3,0);}
  if(!strcmp(argv[1],"off"))press(0,3,1);
  draw:;static uint16_t fb[400*256];Panel ctx={fb,200,512,400};panel=&ctx;widthPx=400;
  if(argc>2)contour=atoi(argv[2]);paintScreen(0);
  printf("P6\n400 200\n255\n");
  for(int y=0;y<200;y++)for(int x=0;x<400;x++){unsigned c=fb[(399-x)*256+y];putchar((c>>11)*255/31);putchar(((c>>5)&63)*255/63);putchar((c&31)*255/31);}
  return 0;
 }
 static uint16_t mem[400*256];
 for(int w=320;w<=400;w+=w==320?56:24){
  Panel ctx={mem,w/2,512,w};widthPx=w;panel=&ctx;
  page=1;
  for(speed=0;speed<=11;speed++)for(contour=0;contour<3;contour++){
   memset(mem,0,sizeof mem);paintScreen(0);
   int bars=0,inside=0;
   for(int x=pos(188);x<pos(221);x++){
    int bright=mem[(w-1-x)*256+pos(18)-lift]==palette[speed?B:D][15];
    if(bright&&!inside)bars++;inside=bright;
   }
   assert(bars==6);
  }
  speed=0;
  for(contour=0;contour<3;contour++){
   memset(mem,0,sizeof mem);paintScreen(0);
   int n=0,prev=0,space=100,inside=0,first=-1,last=0;
   for(int x=pos(263);x<pos(308);x++){
    int lit=(mem[(w-1-x)*256+pos(52)-lift]>>11)>=6;
    if(lit)last=x;
    if(lit&&!inside){
     if(!n)first=x;
     else if(contour==2){assert(x-prev<space);space=x-prev;}
     prev=x;n++;
    }
    inside=lit;
   }
   assert(n==5&&abs(first+last+1-pos(261)-pos(310))<=2);
   int ids[]={BARS0+contour,ENV0+contour,PIP0+1};
   for(int i=0;i<3;i++){
    const Sprite *s=&sprite[ids[i]];
    assert(abs((2*s->x+s->w)*320-571*w)<=640);
   }
   assert(sprite[PIP0].y-sprite[ENV0+contour].y-sprite[ENV0+contour].h>=1);
  }
  contour=0;
  for(page=0;page<3;page++)for(preset=0;preset<69;preset++)for(step=0;step<songs[preset][1];step++){
   memset(mem,0,sizeof mem);paintScreen(0);
   for(int x=0;x<w;x++)assert(!mem[x*256+w/2]);
   if(page==2){
    int last[2]={0,0};
    for(int i=0;i<2;i++)for(int y=pos(71)-lift;y<pos(81)-lift;y++)
     for(int x=pos(277+i*9);x<pos(285+i*9);x++)
      if(mem[(w-1-x)*256+y]&0x7800)last[i]=y;
    assert(last[0]&&last[1]&&abs(last[0]-last[1])<=1);
    assert(last[0]<=pos(80)-lift&&last[1]<=pos(80)-lift);
   }
  }
 }
 page=step=0;preset=3;
 Chord first;assert(inputNow==53);chord(&first,inputNow);assert(first.root==53);
 for(int i=0;i<12;i++){chord(&first,inputNow);assert(first.root==53+i);turn(0,0,1024,0);}
 turn(0,0,-20000,0);assert(!cfg.tonic);
 noteDown(2,55);press(0,0,0);assert(!rightFocus()&&inputNow==55&&live[55]);
 turn(0,1,1024,0);assert(cfg.quality==1&&!speed);more=1;assert(rightFocus());
 turn(0,0,1024,1);assert(speed==1&&cfg.quality==1);more=0;noteUp(2);
 press(0,2,1);assert(inputNow==55&&!speed);press(0,0,0);assert(rightFocus());
 turn(0,0,1024,0);noteDown(7,60);noteUp(7);press(0,2,0);press(0,0,0);
 assert(!rightFocus()&&inputNow==55&&cfg.quality==1&&!cfg.tonic);press(0,2,0);
 
 press(0,1,0);noteDown(7,60);noteDown(7,60);assert(nlearn==1&&active==1);noteUp(7);press(0,1,0);
 turn(0,0,1024,0);turn(0,1,2048,1);assert(cfg.bass==2);
 press(0,2,1);assert(cfg.tonic==1&&!cfg.bass);
 press(0,0,0);turn(0,0,4096,1);turn(0,2,2048,1);press(0,2,1);assert(page==1&&!speed&&!human&&cfg.tonic==1);
 press(0,0,0);turn(0,2,4096,0);press(0,2,0);assert(page==2&&preset==3&&!step&&!progTonic&&cfg.tonic==1);
 press(0,0,0);assert(!page);turn(0,1,1024,0);press(0,2,0);assert(page==0&&!cfg.quality&&cfg.ext==3);
 assert(!noteDown(-1,52)&&!noteDown(24,77));
 noteDown(7,60);assert(active==4&&live[60]&&live[64]&&live[67]&&live[71]);
 noteDown(9,62);assert(keyNow==9&&!live[60]);noteUp(9);assert(keyNow==7&&live[60]);noteUp(7);assert(active==0);
 noteDown(7,60);noteDown(9,62);noteUp(7);assert(keyNow==9);noteUp(9);assert(!active);
 press(0,0,0);assert(page==1);press(0,1,0);assert(cfg.hold==ONCE);press(0,0,1);assert(page==1&&cfg.hold==LOOP&&speed==5);
 direction=P_GLASS;noteDown(7,60);assert(live[60]);for(int i=0;i<12;i++)advance();
 noteDown(9,62);assert(remaining==12&&idx==1);for(int i=0;i<12;i++)advance();assert(live[66]);
 page=0;turn(0,0,1024,1);assert(idx==2&&remaining==24);for(int i=0;i<24;i++)advance();assert(live[73]);turn(0,0,-1024,1);page=1;
 noteUp(7);noteUp(9);assert(!active&&!running);
 press(0,0,1);assert(page==1&&cfg.hold==HOLD);noteDown(7,60);noteUp(7);assert(active);
 for(int i=0;i<192;i++)advance();assert(live[60]);noteDown(7,60);assert(!active&&!running);
 press(0,0,1);assert(page==1&&cfg.hold==ONCE);press(0,2,1);panic();
 turn(0,0,6144,1);noteDown(7,60);assert(active==1);for(int t=0;t<40;t++)advance();assert(active==4);noteUp(7);assert(!active);
 turn(0,0,-6144,1);press(0,0,0);assert(page==2);for(int p=0;p<69;p++){preset=p;step=0;started=0;for(int j=0;j<songs[p][1];j++){noteDown(7,60);assert(step==j);noteUp(7);}}
 press(0,0,0);assert(!page);
 for(int click=1;click<=6;click++){press(0,0,0);assert(page==click%3);}
 press(0,1,0);noteDown(7,60);noteDown(11,64);noteDown(14,67);noteUp(11);noteUp(7);noteUp(14);assert(listen==2&&nlearn==3);noteDown(9,62);assert(live[62]&&live[66]&&live[69]);noteUp(9);press(0,1,0);
 
 turn(0,0,1024,0);turn(0,1,1024,0);turn(0,2,1024,0);
 noteDown(7,60);assert(active==5&&live[61]&&live[64]&&live[68]&&live[71]&&live[75]);
 turn(0,0,-1024,0);assert(live[60]&&!live[61]);panic();
 cfg=(Config){.degree=1};noteDown(9,62);assert(active==3&&live[62]&&live[65]&&live[69]);panic();
 int count=0;
 for(int q=0;q<7;q++)for(int e=0;e<9;e++)for(int a=0;a<4;a++)
 for(int i=0;i<6;i++)for(int b=0;b<5;b++)for(int d=0;d<5;d++)for(int k=0;k<24;k++){
  cfg=(Config){.quality=q,.ext=e,.alter=a,.inv=i,.bass=b,.scale=d?d-1:0,.degree=d!=0};
  Chord c;chord(&c,k+53);assert(c.count>=2&&c.count<=6);
  for(int j=1;j<c.count;j++)if(c.pitch[j]<=c.pitch[j-1]){fprintf(stderr,"fail %d %d %d %d %d %d %d\n",q,e,a,i,b,d,k);return 1;}
  noteDown(k,k+53);noteUp(k);assert(active==0&&depth==0&&on==off);count++;
 }
 panic();cfg=(Config){.ext=3};page=1;
 int total=0;
 for(int knob=0;knob<4;knob++){
  turn(0,knob,1024,1);
  assert(speed==(knob==0)&&direction==(knob==1)&&human==(knob==2)&&contour==(knob==3));
  turn(0,knob,-1024,1);
 }
 for(int m=0;m<P_COUNT;m++){
  turn(0,1,1024,1);assert(direction==(m+1<P_COUNT?m+1:P_COUNT-1));
 }
 for(int n=1;n<=6;n++)for(direction=0;direction<P_COUNT;direction++){
  int ix[MAX_HITS],len=pattern(direction,n,ix,1);
  assert(len>0&&len<=MAX_HITS);
  for(int i=0;i<len;i++)assert(ix[i]>=0&&ix[i]<((direction>=P_GLASS&&direction<=P_SUB&&n<5)?5:n));
  if(n==4&&direction>=3){
   const char *seq[]={"0123210","0213","0312","2130","021312","02130312","01201201","01012012301234","01234012301201","0123","010203","01233210"};
   assert(strlen(seq[direction-3])==len);
   for(int i=0;i<len;i++)assert(ix[i]==seq[direction-3][i]-48);
  }
  for(speed=0;speed<=11;speed++)for(contour=0;contour<3;contour++)for(human=0;human<=10;human+=10){
   listen=2;nlearn=n;for(int i=0;i<n;i++)learn[i]=60+i*3;
   int before=on;noteDown(7,60);
   for(int t=0;t<240;t++)advance();
   assert(!queued&&on-before==(speed?len:n));noteUp(7);
   assert(!active&&on==off);total++;
   noteDown(7,60);advance();noteUp(7);before=on;
   for(int t=0;t<240;t++)advance();
   assert(!queued&&on==before&&off==on);
  }
 }
 printf("%d strum tests passed\n",total);
 listen=nlearn=human=speed=direction=contour=page=0;
 for(direction=0;direction<P_COUNT;direction++)for(int run=1;run<=2;run++)for(contour=0;contour<3;contour++){
  cfg=(Config){.ext=3,.hold=run};speed=5;human=10;
  noteDown(7,60);int cycle=length*24;
  for(int i=1;i<=cycle*3;i++){
   if(i==7){turn(0,0,1024,1);assert(remaining>0);}
   advance();assert(active==1);
   if(i%cycle==0)assert(idx==1);
  }
  noteUp(7);assert(running==(run==HOLD));panic();assert(!active&&on==off);
 }
 cfg=(Config){.ext=3};direction=contour=speed=human=0;
 /* Audition and clock ownership. */
 page=1;press(0,0,1);press(0,0,1);direction=P_GLASS;
 noteDown(0,53);noteUp(0);for(int t=0;t<37;t++)advance();
 int index=idx,clock=remaining,countOn=on,countOff=off;
 press(0,0,0);assert(page==2&&running);
 turn(0,2,1024,0);turn(0,0,1024,0);press(0,0,1);press(0,0,1);
 assert(remaining==clock&&idx==index&&on==countOn&&off==countOff);
 int bank=preset;noteDown(0,53);noteUp(0);assert(waiting&&running);
 turn(0,2,1024,0);
 for(int t=0;t<58;t++)advance();
 assert(waiting&&!playing);advance();assert(!waiting&&playing&&liveProg.bank==bank&&idx==5);
 press(0,0,0);press(0,0,0);assert(page==1&&playing&&running);
 turn(0,1,1024,1);assert(playing&&running);
 for(int t=0;t<767;t++)advance();assert(liveProg.slot==0);
 advance();assert(liveProg.slot==1);
 press(0,3,1);assert(!active&&!waiting&&!playing&&!running&&!bypass&&cfg.hold==HOLD);
 for(int pg=0;pg<3;pg++){
  page=pg;noteDown(2,55);press(0,3,1);noteUp(2);
  int heldOn=on;for(int t=0;t<900;t++)advance();
  assert(on==heldOn&&on==off&&!waiting&&!playing&&keyNow==-1);
 }
 page=2;rate=0;step=0;progMode=LOOP;noteDown(1,54);
 for(int t=0;t<96;t++)advance();assert(liveProg.slot==1);
 noteUp(1);assert(!running&&!playing&&!active);
 for(int m=0;m<3;m++)for(int sm=0;sm<3;sm++)for(int p=0;p<69;p++){
  stopAll();page=2;rate=0;cfg.hold=sm;progMode=m;preset=p;step=0;
  noteDown(0,53);assert(playing);if(m==HOLD)noteUp(0);
  for(int t=1;t<=96*songs[p][1];t++){
   advance();assert(liveProg.slot==(m==ONCE?0:t/96%songs[p][1]));
  }
  if(m!=HOLD)noteUp(0);
  if(m==LOOP)assert(!active&&!playing);
  press(0,3,1);assert(!running&&!active&&!waiting&&!playing&&on==off);
 }
 page=1;cfg.hold=HOLD;speed=5;noteDown(0,53);noteUp(0);advance();
 press(0,0,0);progMode=HOLD;noteDown(8,61);noteUp(8);assert(waiting);
 press(0,3,1);int offCount=on;for(int t=0;t<1600;t++)advance();
 assert(!waiting&&!playing&&!running&&on==offCount&&off==on);
 for(rate=0;rate<5;rate++){
  preset=3;step=0;progMode=HOLD;noteDown(0,53);noteUp(0);
  for(int t=1;t<periods[rate];t++)advance();
  assert(liveProg.slot==0);advance();assert(liveProg.slot==1);press(0,3,1);
 }
 rate=3;
 printf("621 phrase and strum combinations passed\n");
 srand(14);for(int i=0;i<25000;i++){int k=rand()%24;switch(rand()%7){
  case 0:case 1:noteDown(k,k+53);advance();break;case 2:noteUp(k);break;
  case 3:press(0,k%4,rand()%2);break;case 4:if(rand()%10==0)panic();else for(int t=0;t<100;t++)advance();break;default:turn(0,k%4,(rand()%9-4)*512,rand()%2);
 }assert(active<=6&&depth<=24&&active==on-off);}
 panic();assert(on==off);printf("%d chord cases, 25000 events, %d paired notes\n",count,on);
}
