/* QATSI | T3. Draw the original path coverage into a live RGB565 raster. */
typedef struct {uint16_t *pixels;uint32_t columns,stride,rows;} Panel;
enum{B,G,W,R,D,T,L,K,DEEP,MARK};
static Panel *panel;
static int widthPx,overlay,lift;
static const Sprite *sprite;
static int pos(int n){return (n*widthPx+160)/320;}
static void pixel(int x,int y,unsigned col,unsigned a){
 y-=lift;
 if((unsigned)x>=widthPx||(unsigned)y>=panel->columns)return;
 panel->pixels[(widthPx-1-x)*256+y]=palette[col+(bypass&&!overlay?10:0)][a];
}
/* Transposed columns run along contiguous RGB565 addresses. The glyph masks
   include their final filter. Zero coverage in a packed gap preserves the layer below. */
static void stamp(int id,int dx,int dy,int col){
 const Sprite *s=&sprite[id];
 const unsigned char *p=coverage+s->off;
 const uint16_t *ink=palette[col==K?20+!!(bypass&&!overlay):col+(bypass&&!overlay?10:0)];
 int ox=widthPx-1-s->x-dx,oy=s->y+dy-lift;
 while(p[2]){
  int x=ox-p[0],y=oy+p[1],n=p[2];p+=3;
  if((unsigned)x<widthPx&&y>=0&&y+n<=panel->columns){
   uint16_t *dst=panel->pixels+x*256+y;
   for(int i=0;i<n;i+=2){
    unsigned a=p[i>>1];
    if(a&15)dst[i]=ink[a&15];
    if(a>>4)dst[i+1]=ink[a>>4];
   }
  }
  p+=(n+1)>>1;
 }
}
static void spr(int id,int col){stamp(id,0,0,col);}
static void centre(int id,int x,int y,int col){
 const Sprite *s=&sprite[id];stamp(id,pos(x)-s->x-s->w/2,pos(y)-s->y-s->h/2,col);
}
static void box(int x,int y,int w,int h,int col){
 for(int i=pos(x);i<pos(x+w);i++)for(int j=pos(y);j<pos(y+h);j++)pixel(i,j,col,15);
}
static void dot(int x,int y,int col){int a=pos(x),b=pos(y);
 for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)if(i*i+j*j<=5)pixel(a+i,b+j,col,i*i+j*j>3?6:15);}
static void line(int x,int y,int u,int v,int col){
 x=pos(x);y=pos(y);u=pos(u);v=pos(v);
 int dx=u-x,dy=v-y,ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
 int n=ax>ay?ax:ay;if(!n){pixel(x,y,col,15);return;}
 int f=(ax>ay?y:x)*256,inc=(ax>ay?dy:dx)*256/n;
 for(int i=0;i<=n;i++,f+=inc){
  int a=ax>ay?x+(dx<0?-i:i):y+(dy<0?-i:i);
  int b=f>>8,t=(f&255)>>4;
  for(int k=-1;k<=2;k++){
   int d=k*16-t;if(d<0)d=-d;
   int alpha=d<6?15:21-d;
   if(alpha>0)pixel(ax>ay?a:b+k,ax>ay?b+k:a,col,alpha);
  }
 }
}
static void chordPanel(Chord *c){
 static const unsigned char letterMap[]={2,2,3,3,4,5,5,6,6,0,0,1};
 int k=pc(c->root),q=c->quality,e=c->extension,a=c->alteration;
 int b=listen==2&&!prog()?R:B,g=listen==2&&!prog()?R:G,w=listen==2&&!prog()?R:W;
 spr(ROOTA+letterMap[k],b);spr(SHARP,(k==1||k==3||k==6||k==8||k==10)?b:D);
 spr(ADD,e==6?w:D);spr(a==3?ALT:FLAT,a?R:D);spr(a>=2?FLAT9:FLAT5,a?R:D);
 spr(TWO,q==3?g:D);spr(FOUR,q==4?g:D);spr(ELEVEN,e==7?w:D);spr(THIRTEEN,e==8?w:D);
 spr(DIM,q==5?g:D);spr(SUS,q==3||q==4?g:D);spr(AUG,q==6?g:D);
 spr(e==1?SIX:q==2||!e?FIVE:LETTER_M,e==1||e==3||e==5?w:q==2?g:D);
 spr(SEVEN,e==2||e==3?w:D);spr(NINE,e>=4&&e<=6?w:D);
 spr(MAJ,q==0?g:D);spr(MIN,q==1?g:D);
 unsigned used=0;
 int lo=c->pitch[0],base=lo<53||c->pitch[c->count-1]>76?lo-pc(lo-53):53;
 for(int i=0;i<c->count;i++){
  int j=c->pitch[i]-base;while(j>23)j-=12;while(j<0)j+=12;
  if(used&(1u<<j))j+=j>=12?-12:12;
  used|=1u<<j;
 }
 for(int j=0;j<24;j++)spr(KEY0+j,!(used&(1u<<j))?D:pc(j+53)==k?B:W);
}
static void mainPanel(Chord *c){
 if(!more&&(stepMode||cfg.degree)){
  spr(TONIC0+cfg.tonic,B);
  if(stepMode){centre(PRESET0+preset,208,18,W);if(step>=9)centre(STEPDIGIT0+(step+1)/10,239,18,R);centre(STEPDIGIT0+(step+1)%10,246,18,R);}
  else{spr(SCALE0+cfg.scale,G);spr(QUAL0+colour,W);}
 }else{dot(158,18,more?B:T);spr(VOICING,more?W:L);spr(VOICE0+(leading&&!cfg.inv?6:cfg.inv),B);}
 for(int i=0;i<16;i++)spr(DIAL53+i,i==0?G:i==3||i==7||i==8||i==12?DEEP:MARK);
 static const int vx[]={179,176,184,192,189},vy[]={64,55,50,55,64};
 line(184,58,vx[cfg.bass],vy[cfg.bass],G);
 spr(ZERO,more?W:L);spr(PLUS4,more?W:L);if(cfg.bass)spr(BASS0+cfg.bass-1,G);
 if(more){spr(MORE0,!cfg.inv?L:T);spr(MORE1,leading?W:T);spr(leading?MORE2:MORE3,W);}
 else for(int i=0;i<3;i++){dot(216,42+15*i,i==rule?(cfg.degree?R:W):D);spr(RULE0+i,i==rule?W:T);}
 if((cfg.degree||stepMode)&&!more){
  int ix=letter(inputNow)+(c->quality==1||c->quality==5?7:0);
  spr(HINT0+stepMode,T);centre(ROM0+(stepMode?symbol():romans[ix]),286,64,W);
 }else{
  int col=listen?R:more?W:L;spr(EAR,col);spr(LISTEN0+(listen==2),col);
  if(listen==1)dot(299,71,R);
  else{line(299,66,299,75,R);line(295,71,299,75,R);line(303,71,299,75,R);}
 }
}
static void fader(int x,int pos,int max,int col){
 for(int i=0;i<=10;i++){int y=75-36*i/10,w=i%5?4:6;box(x-4-w,y,w,1,i%5?D:T);box(x+4,y,w,1,i%5?D:T);}
 box(x,39,1,36,D);int y=75-36*pos/max;box(x-6,y-2,12,5,col);
}
static void strumPanel(int voices){
 spr(SPEED0+speed,B);box(185,12,1,12,D);spr(RUNMODE0+cfg.hold,B);
 /* Keep six distinct marks even at the narrowest rate. */
 for(int i=0;i<6;i++){
  int x=189+(10+19*speed/11)*i/5;
  int inset=contour==1?i:0;
  box(x,12+inset,1,12-2*inset,speed?B:D);
 }
 fader(166,speed,11,B);fader(227,human,10,W);spr(HUMAN,W);
 int shape[MAX_HITS],n=pattern(direction,voices,shape,0);
 int w=n>10?1:n>8?2:n>5?3:4;
 int peak=1;for(int i=0;i<n;i++)if(shape[i]>peak)peak=shape[i];
 for(int i=0;i<n;i++){
  int x=n==1?196:182+29*i/(n-1);
  int y=voices>1?56-(17*shape[i]+peak/2)/peak:48;
  box(x,y,w,2,G);
 }
 spr(BARS0+contour,R);
 spr(DIR0+direction,G);spr(ENV0+contour,R);
 for(int i=0;i<3;i++)spr(PIP0+i,i==contour?R:D);
}
static void progPanel(void){
 const unsigned char *s=songs[preset];int n=s[1];
 for(int i=0;i<7;i++)box(155+15*i,29,11,1,i==s[0]?W:D);
 box(155,11,47,14,W);spr(more?PERIOD0+rate:FAMILY0+s[0],K);spr(PRESET0+preset,W);
 for(int i=0;i<4;i++){
  int x=155+i*25,j=(step/4)*4+i;
  if(j==step)box(x,35,24,29,W);
  else if(i&&j!=step+1)box(x-1,38,1,23,D);
  if(j<n)centre(ROM0+s[2+j],x+12,50,j==step?K:L);else box(x+9,50,6,1,D);
 }
 int gap=n<=9?10:85/(n-1);for(int i=0;i<n;i++)dot(204+(2*i-n+1)*gap/2,74,i==step?W:T);
 stamp(DIAL68,pos(102),-pos(5),T);
 static const int dx[]={-10,-14,-16,-16,-14,-10,-5,0,5,10,14,16,16,14,10},dy[]={12,8,3,-3,-8,-12,-15,-16,-15,-12,-8,-3,3,8,12};
 for(int i=0;i<15;i++)line(286+dx[i],53+dy[i],286+dx[i]*5/4,53+dy[i]*5/4,T);
 int ix=(preset*14+34)/68;line(286,53,286+dx[ix]*3/5,53+dy[ix]*3/5,W);
 /* Use the shared drawing origin, independent of the trimmed ink bounds. */
 int numberY=pos(74)-pos(10);
 stamp(DIGIT0+(preset+1)/10,pos(281)-pos(10),numberY,W);
 stamp(DIGIT0+(preset+1)%10,pos(290)-pos(10),numberY,W);
}
static int rightFocus(void){return page==2||more;}
static void paintScreen(int drum){
 lift=pos(5);
 sprite=atlas+(widthPx==320?0:widthPx==376?NS:NS*2);
 if(drum){spr(DRUMMSG,W);return;}
 
 Chord c;chord(&c,inputNow);
 for(int i=0;i<5;i++)spr(FRAME0+i,(rightFocus() ? i!=0 : i==0) ? L : D);
 chordPanel(&c);
 if(page==2){
  if(waiting)box(266,16,4,4,W);
  else if(playing){line(266,15,270,18,G);line(270,18,266,21,G);}
  else dot(268,18,L);
  spr(PROGMODE0+progMode,B);
 }else{dot(268,18,L);spr(MODE0+(stepMode?2:cfg.degree),R);}

 if(page==0)mainPanel(&c);else if(page==1)strumPanel(c.count);else progPanel();
 if(bypass){overlay=1;box(125,65,70,30,K);spr(OFFMSG,W);overlay=0;}
}
#ifndef OP1_HOST
static void display(void *s,void *r,int drum){
 panel=(Panel*)r;if(!panel||!panel->pixels||panel->stride!=512||panel->columns>256)return;
 widthPx=op1_panel_rows(r);
 if((widthPx!=320&&widthPx!=376&&widthPx!=400)||(unsigned)widthPx>panel->rows)return;
 more=(*(volatile uint8_t *)0x01DD7F78!=0);
 uint32_t h=12345;int state[]={drum,page,progMode,playing,waiting,rate,liveProg.bank,liveProg.slot,liveProg.tonic,keyNow,progTonic,more,stepMode,preset,step,rule,colour,leading,direction,speed,human,contour,listen,bypass,inputNow,cfg.tonic,cfg.quality,cfg.ext,cfg.alter,cfg.inv,cfg.bass,cfg.degree,cfg.scale,cfg.hold,nlearn};
 for(unsigned i=0;i<sizeof(state)/sizeof(int);i++)h=h*31u+state[i];
 for(int i=0;i<nlearn;i++)h=h*31u+learn[i];
 op1_screen_hash(s,h);
 if(op1_raster_live(r))paintScreen(drum);
}
#endif
