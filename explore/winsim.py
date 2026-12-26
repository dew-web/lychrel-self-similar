# 端の窓を自分で1周期シミュレーションする（outauto3 の検査とは独立）。
import sys
L=open(sys.argv[1]).read().split('\n'); B,P,K,ov,cin=L[0].split(); B,P,K=int(B),int(P),int(K)
W=[]
for t in range(P):
    top,bot=L[1+t].split('|'); W.append((list(map(int,top.split())),list(map(int,bot.split()))))
top,bot=W[0]; ok=top[0]!=0
for t in range(P):
    ok &= (top,bot)==W[t]
    c=0; nb=[]
    for i in range(K):                      # 下端: 層 i の列和 top[i]+bot[i]、外から内へ
        v=top[i]+bot[i]+c; c=v//B; nb.append(v%B)
    ok &= (c==int(cin[t]))
    h=1-c; nt=[0]*K
    for i in range(K-1,-1,-1):               # 上端: 内から外へ、ランから 1-c が入る
        v=top[i]+bot[i]+h; h=v//B; nt[i]=v%B
    ok &= (h==int(ov[t]))
    if h:
        ok &= (nt[K-1]==(B-1)*c)             # 押し込む数字 = ω c
        nt=[1]+nt[:-1]
    top,bot=nt,nb
ok &= (top,bot)==W[0]
print(f"B={B} P={P} ov={ov} cin={cin} K={K}: independent window simulation {'OK' if ok else 'FAILED'}")
