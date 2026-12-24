/* p4back.c — backward closure of the period-4 (overflow 0101) end automaton from the
   non-alternating terminals, using an O(1) predecessor function; checks the root's successors.
   usage: p4back Bmin Bmax [step] [v]      (v: print the closure states with their depth) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int B, W;
static const int OV[4] = {0,1,0,1};
typedef struct { int cb, ca, p1, p3; } St;
static long key(St s){ return (((long)(s.cb*16+s.ca)*B+s.p1)*B+s.p3); }
static int npred(St t, St *out){
  int n=0; int g[4]; for(int u=0;u<4;u++) g[u]=(t.ca>>u)&1;
  int ncb[4]; for(int u=0;u<4;u++) ncb[u]=(t.cb>>u)&1;
  int npd[4]={0,t.p1,0,t.p3};
  for(int ca1=0;ca1<2;ca1++) for(int ca3=0;ca3<2;ca3++){
    int S[5]; S[1]=npd[1]-g[1]+B*ca1; S[3]=npd[3]-g[3]+B*ca3;
    if(S[1]<0||S[1]>2*B-2||S[3]<0||S[3]>2*B-2) continue;
    for(int cb0=0;cb0<2;cb0++) for(int ca0=0;ca0<2;ca0++){
      int num=S[1]-g[0]-cb0+B*(ca0+ncb[0]); if(num&1) continue; S[0]=num/2;
      if(S[0]<0||S[0]>2*B-2) continue;
      if(((S[0]+g[0]>=B)?1:0)!=ca0 || ((S[0]+cb0>=B)?1:0)!=ncb[0]) continue;
      for(int cb2=0;cb2<2;cb2++) for(int ca2=0;ca2<2;ca2++){
        int num2=S[3]-g[2]-cb2+B*(ca2+ncb[2]); if(num2&1) continue; S[2]=num2/2;
        if(S[2]<0||S[2]>2*B-2) continue;
        if(((S[2]+g[2]>=B)?1:0)!=ca2 || ((S[2]+cb2>=B)?1:0)!=ncb[2]) continue;
        S[4]=S[0];
        for(int cb1=0;cb1<2;cb1++) for(int cb3=0;cb3<2;cb3++){
          if(((S[1]+cb1>=B)?1:0)!=ncb[1] || ((S[3]+cb3>=B)?1:0)!=ncb[3]) continue;
          int p1=S[2]-(S[1]+cb1-B*ncb[1]); int p3=S[4]-(S[3]+cb3-B*ncb[3]);
          if(p1<0||p1>B-1||p3<0||p3>B-1) continue;
          St s={cb0|(cb1<<1)|(cb2<<2)|(cb3<<3), ca0|(ca1<<1)|(ca2<<2)|(ca3<<3), p1, p3};
          int dup=0; for(int i=0;i<n;i++) if(memcmp(&out[i],&s,sizeof s)==0){dup=1;break;}
          if(!dup) out[n++]=s;
        }
      }
    }
  }
  return n;
}
/* forward successors of the root (layer 0, leading-digit constraint) */
static int rootsucc(St *out){
  int n=0; int pd[4]={0,1,0,1}; int ca=10;
  for(int s0=0;s0<=2*B-2;s0++) for(int gm=0;gm<16;gm++){
    int S=s0, ok=1, ncb=0, npd[4]={0,0,0,0};
    for(int t=0;t<4&&ok;t++){ int gg=(gm>>t)&1, cat=(ca>>t)&1;
      if(((S+gg>=B)?1:0)!=cat){ok=0;break;}
      int nc=(S>=B)?1:0; int Bn=S-B*nc; int ya=S+gg-B*cat; int An;
      if(OV[t]==0){ An=ya; if(ya<1){ok=0;break;} } else { An=pd[t]; npd[t]=ya; }
      ncb|=nc<<t; S=An+Bn; }
    if(ok && S==s0){ St s={ncb,gm,npd[1],npd[3]}; int dup=0; for(int i=0;i<n;i++) if(memcmp(&out[i],&s,sizeof s)==0) dup=1; if(!dup) out[n++]=s; }
  }
  return n;
}
int main(int argc,char**argv){
  int b0=atoi(argv[1]), b1=atoi(argv[2]), step=argc>3?atoi(argv[3]):1, verbose=argc>4;
  for(B=b0;B<=b1;B+=step){ W=B-1;
    int cap=1<<16; St *q=malloc(sizeof(St)*cap); int *dep=malloc(sizeof(int)*cap); int qh=0,qt=0;
    /* hash set */
    int ovf=0; int HS=1<<22; long *hk=malloc(sizeof(long)*HS); memset(hk,-1,sizeof(long)*HS);
    #define INS(s,d) do{ long k_=key(s); unsigned long h_=(unsigned long)(k_*0x9E3779B97F4A7C15UL)>>44; \
      while(hk[h_]!=-1 && hk[h_]!=k_) h_=(h_+1)&(HS-1); \
      if(hk[h_]==-1){ if(qt>HS/2){ovf=1;break;} hk[h_]=k_; if(qt==cap){cap*=2;q=realloc(q,sizeof(St)*cap);dep=realloc(dep,sizeof(int)*cap);} q[qt]=s; dep[qt]=d; qt++; } }while(0)
    for(int c=0;c<16;c++){ if(c==5||c==10) continue; St s={c,(~c)&15, W*((c>>1)&1), W*((c>>3)&1)}; INS(s,0); }
    St buf[512];
    while(qh<qt && !ovf){ St s=q[qh]; int d=dep[qh]; qh++; int n=npred(s,buf); for(int i=0;i<n;i++){ INS(buf[i],d+1); if(ovf) break; } }
    St rs[256]; int nr=rootsucc(rs); int hit=0, maxd=0;
    for(int i=0;i<qt;i++) if(dep[i]>maxd) maxd=dep[i];
    for(int j=0;j<nr;j++){ long k=key(rs[j]); for(int i=0;i<qt;i++) if(key(q[i])==k) hit++; }
    printf("B=%d mod4=%d |Cbad|=%d%s maxdepth=%d rootsucc=%d rootsucc_in_Cbad=%d\n",B,B%4,qt,ovf?"(overflow)":"",maxd,nr,hit);
    if(verbose){
      for(int i=0;i<qt;i++){ St s=q[i]; printf("  d=%d cb=%d%d%d%d ca=%d%d%d%d pd1=%d pd3=%d\n",dep[i],s.cb&1,(s.cb>>1)&1,(s.cb>>2)&1,(s.cb>>3)&1,s.ca&1,(s.ca>>1)&1,(s.ca>>2)&1,(s.ca>>3)&1,s.p1,s.p3); }
      for(int j=0;j<nr;j++){ St s=rs[j]; printf("  root-succ cb=%d%d%d%d ca=%d%d%d%d pd1=%d pd3=%d\n",s.cb&1,(s.cb>>1)&1,(s.cb>>2)&1,(s.cb>>3)&1,s.ca&1,(s.ca>>1)&1,(s.ca>>2)&1,(s.ca>>3)&1,s.p1,s.p3); }
    }
    free(q); free(dep); free(hk);
  }
  return 0;
}
