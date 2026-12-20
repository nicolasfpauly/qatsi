/* Indices into ascending voiced pitches. One gesture per key. */
enum { P_UP, P_DOWN, P_RANDOM, P_BOUNCE, P_SKIP, P_IN, P_OUT, P_PICK, P_TRAVIS, P_GLASS, P_ADD, P_SUB, P_PHASE, P_OSTIN, P_MIRROR, P_COUNT };
enum { MAX_HITS=14 };
static int pattern(int mode,int n,int *out,int shuffle){
 int len=0;
 if(n<=1){out[0]=0;return 1;}
 switch(mode){
 case P_GLASS:{
  static const int cell[]={0,1,2,0,1,2,0,1};
  for(int i=0;i<8;i++)out[len++]=cell[i];
  break;}
 case P_ADD:case P_SUB:
  for(int i=0;i<4;i++)for(int j=0;j<(mode==P_ADD?2+i:5-i);j++)out[len++]=j;
  break;
 case P_PHASE:
  for(int i=0;i<n;i++)out[len++]=i;
  break;
 case P_OSTIN:
  for(int i=1;i<n;i++){out[len++]=0;out[len++]=i;}
  break;
 case P_MIRROR:
  for(int i=0;i<n;i++)out[len++]=i;
  for(int i=n-1;i>=0;i--)out[len++]=i;
  break;
 case P_BOUNCE:
  for(int i=0;i<n;i++)out[len++]=i;
  for(int i=n-2;i>=0;i--)out[len++]=i;
  break;
 case P_SKIP:
  for(int s=0;s<2;s++)for(int i=s;i<n;i+=2)out[len++]=i;
  break;
 case P_IN:case P_OUT:
  for(int i=0;i<n;i++)out[mode==P_IN?i:n-1-i]=i%2?n-1-i/2:i/2;
  len=n;break;
 case P_PICK:case P_TRAVIS:{
  static const int pick[]={0,2,1,3,1,2},travis[]={0,2,1,3,0,3,1,2};
  static const int trio[]={0,1,2,1,0,2},thumb[]={0,2,1,2,0,2,1,2};
  const int *seq=mode==P_PICK?(n==3?trio:pick):(n==3?thumb:travis);
  len=mode==P_PICK?6:8;
  int strings[]={0,1,n-2,n-1};
  for(int i=0;i<len;i++)out[i]=n==2?i%2:n==3?seq[i]:strings[seq[i]];
  break;}
 default:
  len=n;
  for(int i=0;i<n;i++)out[i]=mode==P_DOWN?n-1-i:i;
  if(mode==P_RANDOM){
   if(shuffle)for(int i=n-1;i>0;i--){int j=rnd()%(i+1),tmp=out[i];out[i]=out[j];out[j]=tmp;}
   else if(n>=3){out[1]=n-1;out[n-1]=1;}
  }
 }
 return len;
}
