/* p4auto.c — end automaton (type A, period 4, overflow 0101) with forward and backward reachability.
   state = cb[4] ca[4] pd1 pd3   (pd0 = pd2 = 0)
   usage: p4auto B [dump]   */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int B, W, NS;
static const int OV[4] = {0,1,0,1};
static int enc(int cb, int ca, int p1, int p3){ return ((cb*16+ca)*B+p1)*B+p3; }
static void dec(int s, int *cb, int *ca, int *p1, int *p3){ *p3=s%B; s/=B; *p1=s%B; s/=B; *ca=s%16; *cb=s/16; }
/* successors of a state; root=1 adds the leading-digit constraint */
static int succ(int s, int root, int *out, int maxout){
  int cb,ca,p1,p3; dec(s,&cb,&ca,&p1,&p3);
  int pd[4]={0,p1,0,p3}, n=0;
  for(int s0=0;s0<=2*B-2;s0++){
    /* DFS over g choices */
    int stackS[5], g[4], ncb[4], npd[4];
    int t=0; int gi[4]={-1,-1,-1,-1}; stackS[0]=s0;
    while(t>=0){
      if(t==4){
        if(stackS[4]==s0){
          int c=0,a=0; for(int u=0;u<4;u++){ c|=ncb[u]<<u; a|=g[u]<<u; }
          int o=enc(c,a,npd[1],npd[3]);
          int dup=0; for(int i=0;i<n;i++) if(out[i]==o){dup=1;break;}
          if(!dup && n<maxout) out[n++]=o;
        }
        t--; continue;
      }
      gi[t]++;
      if(gi[t]>1){ gi[t]=-1; t--; continue; }
      int S=stackS[t], gg=gi[t];
      int cat=(ca>>t)&1, cbt=(cb>>t)&1;
      if(((S+gg>=B)?1:0)!=cat) continue;
      int nc=(S+cbt>=B)?1:0; int Bn=S+cbt-B*nc;
      int ya=S+gg-B*cat; int An;
      if(OV[t]==0){ An=ya; npd[t]=0; if(root && ya<1) continue; }
      else { An=pd[t]; npd[t]=ya; }
      g[t]=gg; ncb[t]=nc; stackS[t+1]=An+Bn; t++;
    }
  }
  return n;
}
static int is_term(int s){ int cb,ca,p1,p3; dec(s,&cb,&ca,&p1,&p3);
  if(ca != ((~cb)&15)) return 0;
  if(p1 != W*((cb>>1)&1) || p3 != W*((cb>>3)&1)) return 0;
  return 1; }
int main(int argc,char**argv){
  B=atoi(argv[1]); W=B-1; NS=256*B*B; int dump=argc>2;
  int *off=malloc(sizeof(int)*(NS+2)); int cap=NS*4, ne=0; int *to=malloc(sizeof(int)*cap);
  int buf[4096];
  for(int s=0;s<NS;s++){ off[s]=ne; int n=succ(s,0,buf,4096);
    if(ne+n>cap){cap=cap*2+n; to=realloc(to,sizeof(int)*cap);} memcpy(to+ne,buf,sizeof(int)*n); ne+=n; }
  off[NS]=ne;

  { int *ind=calloc(NS,sizeof(int)); int od[8]={0}, idg[8]={0};
    for(int s=0;s<NS;s++){ int d=off[s+1]-off[s]; od[d<7?d:7]++; for(int e=off[s];e<off[s+1];e++) ind[to[e]]++; }
    for(int s=0;s<NS;s++){ int d=ind[s]; idg[d<7?d:7]++; }
    printf("B=%d outdeg:",B); for(int d=0;d<8;d++) printf(" %d:%d",d,od[d]);
    printf("  indeg:"); for(int d=0;d<8;d++) printf(" %d:%d",d,idg[d]); printf("\n"); free(ind); }
  int root=enc(0,10,1,1);  /* ca = 0101 -> bits t=1,3 set = 0b1010 = 10 */
  int nr=succ(root,1,buf,4096); int rootsucc[4096]; memcpy(rootsucc,buf,sizeof(int)*nr);
  /* forward */
  char *R=calloc(NS,1); int *q=malloc(sizeof(int)*NS), qh=0, qt=0;
  for(int i=0;i<nr;i++) if(!R[rootsucc[i]]){R[rootsucc[i]]=1;q[qt++]=rootsucc[i];}
  while(qh<qt){int s=q[qh++]; for(int e=off[s];e<off[s+1];e++){int u=to[e]; if(!R[u]){R[u]=1;q[qt++]=u;}}}
  int nR=qt;
  /* reverse graph */
  int *roff=calloc(NS+2,sizeof(int)); for(int e=0;e<ne;e++) roff[to[e]+1]++;
  for(int s=0;s<NS;s++) roff[s+1]+=roff[s];
  int *rfrom=malloc(sizeof(int)*(ne+1)); int *fill=calloc(NS+1,sizeof(int));
  for(int s=0;s<NS;s++) for(int e=off[s];e<off[s+1];e++){int u=to[e]; rfrom[roff[u]+fill[u]++]=s;}
  /* backward from terminals, by signal class: Cgood (signal 0101/1010), Cbad (other) */
  char *Cg=calloc(NS,1), *Cb=calloc(NS,1);
  for(int pass=0;pass<2;pass++){
    char *C = pass==0?Cg:Cb; qh=qt=0;
    for(int s=0;s<NS;s++) if(is_term(s)){ int cb=s/(16*B*B)/1; int c; int ca; int p1,p3; dec(s,&c,&ca,&p1,&p3);
      int good=(c==5||c==10); if((pass==0)==good){C[s]=1;q[qt++]=s;} }
    while(qh<qt){int s=q[qh++]; for(int e=roff[s];e<roff[s+1];e++){int u=rfrom[e]; if(!C[u]){C[u]=1;q[qt++]=u;}}}
  }
  int nCg=0,nCb=0,nRCg=0,nRCb=0, rootCb=0, rootCg=0;
  for(int s=0;s<NS;s++){ nCg+=Cg[s]; nCb+=Cb[s]; if(R[s]){nRCg+=Cg[s]; nRCb+=Cb[s];} }
  for(int i=0;i<nr;i++){ if(Cb[rootsucc[i]]) rootCb=1; if(Cg[rootsucc[i]]) rootCg=1; }
  /* reachable terminal signals */
  int sig[16]={0}; for(int s=0;s<NS;s++) if(R[s]&&is_term(s)){int c,ca,p1,p3; dec(s,&c,&ca,&p1,&p3); sig[c]++;}
  printf("B=%d states=%d edges=%d R=%d Cgood=%d Cbad=%d R&Cgood=%d R&Cbad=%d rootsucc=%d  term-signals:",B,NS,ne,nR,nCg,nCb,nRCg,nRCb,nr);
  for(int c=0;c<16;c++) if(sig[c]) printf(" %d%d%d%d:%d",c&1,(c>>1)&1,(c>>2)&1,(c>>3)&1,sig[c]);
  printf("\n");
  if(dump){
    char fn[64]; sprintf(fn,"p4dump_B%d.txt",B); FILE *f=fopen(fn,"w");
    for(int s=0;s<NS;s++){ if(!(R[s]||Cb[s]||Cg[s])) continue; int c,ca,p1,p3; dec(s,&c,&ca,&p1,&p3);
      fprintf(f,"%d%d%d%d %d%d%d%d %d %d R%d G%d X%d\n",c&1,(c>>1)&1,(c>>2)&1,(c>>3)&1,ca&1,(ca>>1)&1,(ca>>2)&1,(ca>>3)&1,p1,p3,R[s],Cg[s],Cb[s]); }
    fclose(f);
  }
  return 0;
}
