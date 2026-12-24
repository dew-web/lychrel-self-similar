/* p2kback.c — backward closure of the end automaton (type A, period P=2k, overflow (01)^k)
   from a chosen set of terminals; reports whether a successor of the root is reached
   (= an end string with such a signal exists).
   usage: p2kback k Bmin Bmax mode [v]
     mode: all | alt | nonalt | div (terminals whose signal satisfies the divisibility condition) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static int B, W, P, K2;
typedef struct { int cb, ca; int pd[8]; } St;   /* pd indexed by phase (odd phases used) */
static uint64_t key(const St *s){ uint64_t k=(uint64_t)s->cb<<P | (uint64_t)s->ca; for(int t=1;t<P;t+=2) k=k*(uint64_t)B+(uint64_t)s->pd[t]; return k; }
static int bit(int x,int t){return (x>>t)&1;}
/* ---- predecessor enumeration ---- */
static St *pout; static int pn, pcap;
static int S[17], g[16], ncb[16], cbv[16], cav[16];
static const St *tgt;
static void emit(void){
  St s; memset(&s,0,sizeof s);
  for(int t=0;t<P;t++){ s.cb|=cbv[t]<<t; s.ca|=cav[t]<<t; }
  for(int t=1;t<P;t+=2){ int nx=S[(t+1)%P]; int p=nx-(S[t]+cbv[t]-B*ncb[t]); if(p<0||p>B-1) return; s.pd[t]=p; }
  uint64_t k=key(&s); for(int i=0;i<pn;i++) if(key(&pout[i])==k) return;
  if(pn==pcap){pcap*=2; pout=realloc(pout,sizeof(St)*pcap);} pout[pn++]=s;
}
static void rec_odd_cb(int t){           /* choose cb at odd phases */
  if(t>=P){ emit(); return; }
  for(int c=0;c<2;c++){ if(((S[t]+c>=B)?1:0)!=ncb[t]) continue; cbv[t]=c; rec_odd_cb(t+2); }
}
static void rec_even(int t){             /* even phases: S_t from S_{t+1} */
  if(t>=P){ rec_odd_cb(1); return; }
  int nxt=S[t+1];
  for(int c=0;c<2;c++) for(int a=0;a<2;a++){
    int num=nxt-g[t]-c+B*(a+ncb[t]); if(num&1) continue; int s0=num/2;
    if(s0<0||s0>2*B-2) continue;
    if(((s0+g[t]>=B)?1:0)!=a || ((s0+c>=B)?1:0)!=ncb[t]) continue;
    S[t]=s0; cbv[t]=c; cav[t]=a; rec_even(t+2);
  }
}
static void rec_odd_ca(int t){           /* odd phases: S_t from npd and ca_t */
  if(t>=P){ rec_even(0); return; }
  for(int a=0;a<2;a++){ int s1=tgt->pd[t]-g[t]+B*a; if(s1<0||s1>2*B-2) continue; S[t]=s1; cav[t]=a; rec_odd_ca(t+2); }
}
static int preds(const St *t0){
  tgt=t0; pn=0;
  for(int t=0;t<P;t++){ g[t]=bit(t0->ca,t); ncb[t]=bit(t0->cb,t); }
  rec_odd_ca(1); return pn;
}
/* ---- root successors ---- */
static int rootsucc(St *out){
  int n=0;
  for(int s0=0;s0<=2*B-2;s0++) for(int gm=0;gm<(1<<P);gm++){
    int Sx=s0, ok=1; St s; memset(&s,0,sizeof s);
    for(int t=0;t<P&&ok;t++){ int gg=bit(gm,t), cat=t&1;
      if(((Sx+gg>=B)?1:0)!=cat){ok=0;break;}
      int nc=(Sx>=B)?1:0; int Bn=Sx-B*nc; int ya=Sx+gg-B*cat; int An;
      if(!(t&1)){ An=ya; if(ya<1){ok=0;break;} } else { An=1; s.pd[t]=ya; }
      s.cb|=nc<<t; Sx=An+Bn; }
    if(ok && Sx==s0){ s.ca=gm; uint64_t k=key(&s); int dup=0; for(int i=0;i<n;i++) if(key(&out[i])==k) dup=1; if(!dup) out[n++]=s; }
  }
  return n;
}
static long gcdl(long a,long b){ while(b){long t=a%b;a=b;b=t;} return a; }
int main(int argc,char**argv){
  K2=atoi(argv[1]); P=2*K2; int b0=atoi(argv[2]), b1=atoi(argv[3]); const char *mode=argv[4]; int verbose=argc>5;
  pcap=1024; pout=malloc(sizeof(St)*pcap);
  for(B=b0;B<=b1;B++){ W=B-1;
    long D=gcdl((1L<<P)-1, B-1);
    int cap=1<<12; St *q=malloc(sizeof(St)*cap); int *dep=malloc(sizeof(int)*cap); int qh=0,qt=0;
    int HS=1<<22; uint64_t *hk=malloc(sizeof(uint64_t)*HS); memset(hk,0xff,sizeof(uint64_t)*HS);
    int overflow=0;
    #define INS(sv,d) do{ uint64_t k_=key(&(sv)); uint64_t h_=(k_*0x9E3779B97F4A7C15ULL)>>42; \
      while(hk[h_]!=~0ULL && hk[h_]!=k_) h_=(h_+1)&(HS-1); \
      if(hk[h_]==~0ULL){ if(qt>HS/2){overflow=1;break;} hk[h_]=k_; if(qt==cap){cap*=2;q=realloc(q,sizeof(St)*cap);dep=realloc(dep,sizeof(int)*cap);} q[qt]=(sv); dep[qt]=(d); qt++; } }while(0)
    int alt1=0,alt2=0; for(int t=0;t<P;t++){ if(t&1) alt1|=1<<t; else alt2|=1<<t; }
    for(int c=0;c<(1<<P);c++){
      int isalt=(c==alt1||c==alt2);
      long Wv=0; for(int t=0;t<P;t++) Wv=Wv*2+bit(c,t); int pop=__builtin_popcount(c);
      int divok=(Wv%D==0)&&pop>=1&&pop<=P-1;
      int h1=1, h2=1; for(int t=0;t<P;t++){ int s2=bit(c,t)+bit(c,(t+1)%P); if((t&1) && s2!=1) h1=0; if(!(t&1) && s2!=1) h2=0; }
      int take= !strcmp(mode,"all") || (!strcmp(mode,"alt")&&isalt) || (!strcmp(mode,"nonalt")&&!isalt) || (!strcmp(mode,"div")&&divok)
             || (!strcmp(mode,"h1bad")&&!h1) || (!strcmp(mode,"h1good")&&h1&&!isalt) || (!strcmp(mode,"divh1")&&divok&&h1&&!isalt);
      if(!take) continue;
      St s; memset(&s,0,sizeof s); s.cb=c; s.ca=(~c)&((1<<P)-1); for(int t=1;t<P;t+=2) s.pd[t]=W*bit(c,t);
      INS(s,0);
    }
    while(qh<qt && !overflow){ St s=q[qh]; int d=dep[qh]; qh++; int n=preds(&s); for(int i=0;i<n;i++){ INS(pout[i],d+1); if(overflow) break; } }
    St rs[4096]; int nr=rootsucc(rs); int hit=0, maxd=0; int hitsig[64]; int nh=0;
    for(int i=0;i<qt;i++) if(dep[i]>maxd) maxd=dep[i];
    for(int j=0;j<nr;j++){ uint64_t k=key(&rs[j]); uint64_t h=(k*0x9E3779B97F4A7C15ULL)>>42;
      while(hk[h]!=~0ULL){ if(hk[h]==k){hit++;break;} h=(h+1)&(HS-1);} }
    printf("P=%d B=%d mod4=%d mod6=%d mode=%s |C|=%d%s maxdepth=%d rootsucc=%d hit=%d\n",P,B,B%4,B%6,mode,qt,overflow?"+(overflow)":"",maxd,nr,hit);
    if(verbose){ for(int i=0;i<qt;i++){ St s=q[i]; printf("  d=%d cb=",dep[i]); for(int t=0;t<P;t++) printf("%d",bit(s.cb,t)); printf(" ca="); for(int t=0;t<P;t++) printf("%d",bit(s.ca,t)); for(int t=1;t<P;t+=2) printf(" pd%d=%d",t,s.pd[t]); printf("\n"); } }
    free(q); free(dep); free(hk); (void)hitsig; (void)nh;
  }
  return 0;
}
