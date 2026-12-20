/* QATSI · GPL-3.0-or-later with the OP-1 permission. */
#ifndef QATSI_ENGINE
#define QATSI_ENGINE
#include <stdint.h>
#include "art.h"
typedef struct {int tonic,quality,ext,alter,inv,bass,degree,scale,hold;} Config;
typedef struct {int pitch[6],count,root,quality,extension,alteration;} Chord;
static Config cfg={0,0,3,0,0,0,0,0,0};
static const int scales[4][7]={{0,2,4,5,7,9,11},{0,2,3,5,7,8,10},{0,2,3,5,7,9,10},{0,2,4,5,7,9,10}};
static int bound(int a,int hi){return a<0?0:a>hi?hi:a;}
static int pc(int n){return (n%12+12)%12;}
static int allowed(int q,int e,int a){
 if(!a)return 1;
 if(a==1)return q==0||q==1||q==3||q==4;
 return q!=2&&(e==2||e==3||e==4||e==5||e==7||e==8);
}
static int degreeNote(int i){return scales[cfg.scale][i%7]+12*(i/7);}
static void add(Chord *c,int n){
 if(c->count>=6)return;
 for(int k=0;k<c->count;k++)if(c->pitch[k]==n)return;
 int i=c->count++;
 while(i&&c->pitch[i-1]>n){c->pitch[i]=c->pitch[i-1];i--;}
 c->pitch[i]=n;
}
/* The physical keyboard starts on F. In DEG, seven white keys from C
   play the seven scale degrees. Black keys follow the white key below. */
static void build(Chord *c,int input,Config cfg){
 static const int thirds[]={4,3,0,2,5,3,4},fifths[]={7,7,7,7,7,6,8};
 static const int whiteIndex[]={0,0,1,1,2,3,3,4,4,5,5,6};
 int root=input+cfg.tonic,q=cfg.quality,e=cfg.ext,a=cfg.alter,maj7=0;
 c->count=0;
 if(cfg.degree){
  int i=whiteIndex[pc(input)];root=input-pc(input)+cfg.tonic+degreeNote(i);
  int third=degreeNote(i+2)-degreeNote(i),fifth=degreeNote(i+4)-degreeNote(i);
  q=fifth==6?5:third==3?1:0;
  maj7=degreeNote(i+6)-degreeNote(i)==11;
  if(e==2||e==3||e==4||e==5)e=(e>=4?4:2)+maj7;
 }
 if(q==2)e=0;
 if(!allowed(q,e,a))a=0;
 c->root=root;c->quality=q;c->extension=e;c->alteration=a;
 add(c,root);
 if(thirds[q])add(c,root+thirds[q]);
 /* Omit the fifth before a sixth voice would crowd out the bass. */
 if(!(cfg.bass&&a!=1&&e>=7))add(c,root+(a==1?6:fifths[q]));
 if(e==1)add(c,root+9);
 if(e>=2&&e!=6)add(c,root+((e==3||e==5||maj7)?11:10));
 if((e>=4||a>=2)&&!(cfg.bass&&a==1&&e>=7))add(c,root+(a==2?13:a==3?15:14));
 if(e==7||e==8)add(c,root+(e==7?17:21));
 int inv=bound(cfg.inv<=3?cfg.inv:0,c->count-1);
 for(int j=0;j<inv;j++){
  int n=c->pitch[0]+12;
  for(int k=1;k<c->count;k++)c->pitch[k-1]=c->pitch[k];
  c->count--;
  /* A raised third can land on an altered ninth. Keep distinct voices. */
  for(int k=0;k<c->count;k++)if(c->pitch[k]==n)n+=12;
  add(c,n);
 }
 if(cfg.inv==4&&c->count>2){
  int k=c->count-2,n=c->pitch[k]-12;
  int ok=1;for(int i=0;i<k;i++)if(n==c->pitch[i])ok=0;
  if(ok){c->pitch[k]=c->pitch[k+1];c->count--;add(c,n);}
 }
 if(cfg.inv==5&&c->count>2){int n=c->pitch[1]+12;int ok=1;for(int i=2;i<c->count;i++)if(c->pitch[i]==n)ok=0;
  if(ok){for(int i=1;i<c->count-1;i++)c->pitch[i]=c->pitch[i+1];c->count--;add(c,n);}}
 if(cfg.bass){int n=root-12;while(n>=c->pitch[0])n-=12;
  for(int j=0;j<cfg.bass;j++)add(c,n-12*(j/2)-(j%2?5:0));}
}

#include "pages.h"
#endif
