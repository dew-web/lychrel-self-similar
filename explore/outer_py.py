import sys
from collections import deque
def solve(B, OV):
    P=len(OV)
    root=(tuple(0 for _ in range(P)), tuple(OV), tuple(1 if OV[t] else 0 for t in range(P)))  # (cb,ca,pd)
    def is_term(st):
        cb,ca,pd=st
        for t in range(P):
            if ca[t]!=1-cb[t]: return False
            if OV[t] and pd[t]!=(B-1)*cb[t]: return False
        return True
    def succ(st, is_root):
        cb,ca,pd=st; out=set()
        for s0 in range(0,2*B-1):
            a0=min(s0,B-1); b0=s0-a0
            # dfs over phases, collecting (ncb,nca,npd); branch on c per phase
            stack=[(0,a0,b0,[0]*P,[0]*P,[0]*P)]
            while stack:
                t,a,b,ncb,nca,npd=stack.pop()
                if t==P:
                    if a+b==s0 and not(is_root and a==0):
                        out.add((tuple(ncb),tuple(nca),tuple(npd)))
                    continue
                if t>0 and is_root and a==0: continue
                s=a+b; v=s+cb[t]; cbn=1 if v>=B else 0; nb=v-(B if cbn else 0)
                for c in (0,1):
                    w=s+c; co=1 if w>=B else 0
                    if co!=ca[t]: continue
                    ya=w-(B if co else 0)
                    ncb2=ncb[:]; nca2=nca[:]; npd2=npd[:]
                    ncb2[t]=cbn; nca2[t]=c
                    if OV[t]: an=pd[t]; npd2[t]=ya
                    else: an=ya; npd2[t]=0
                    stack.append((t+1,an,nb,ncb2,nca2,npd2))
        return out
    # BFS
    seen={root:0}; edges=[]; q=deque([root]); terms=[]
    while q:
        st=q.popleft(); isr=(st==root)
        for ns in succ(st,isr):
            if ns not in seen:
                seen[ns]=len(seen); q.append(ns)
                if is_term(ns): terms.append(ns)
            edges.append((st,ns))
        if len(seen)>400000: return None,None,None,True
    return seen,edges,terms,False

for B in range(4,41):
    seen,edges,terms,cap=solve(B,[0,1,0,1])
    tag='CAP' if cap else ('TERM' if terms else 'none')
    print(f"B={B:2d} (mod6={B%6}) states={len(seen) if seen else '-':>7} terminals={len(terms) if terms is not None else '-'} -> {tag}")

def affine_invariants(states, B, p):
    # states: list of (cb,ca,pd) ; build vectors over GF(p): [cb0..3,ca0..3,pd0..3, 1]
    import itertools
    rows=[]
    for cb,ca,pd in states:
        v=list(cb)+list(ca)+[x%p for x in pd]+[1]
        rows.append([x%p for x in v])
    n=len(rows[0])
    # find null space of the matrix (relations w with sum w_i row_i =0 for all rows) over GF(p)
    # i.e., vectors w s.t. row·w=0 for all rows. Solve M w =0.
    M=[r[:] for r in rows]
    # Gaussian elimination to get row space; nullspace = orthogonal complement
    import copy
    A=[r[:] for r in M]
    rref=[]; pivots=[]
    rowsA=[r[:] for r in A]
    # reduce
    mat=[r[:] for r in rowsA]
    rank=0; piv_cols=[]
    r=0
    ncol=n
    mat=[row[:] for row in rowsA]
    def inv(a): 
        for x in range(1,p):
            if (a*x)%p==1: return x
        return None
    rr=0
    for c in range(ncol):
        prow=None
        for i in range(rr,len(mat)):
            if mat[i][c]%p!=0: prow=i;break
        if prow is None: continue
        mat[rr],mat[prow]=mat[prow],mat[rr]
        iv=inv(mat[rr][c])
        mat[rr]=[(x*iv)%p for x in mat[rr]]
        for i in range(len(mat)):
            if i!=rr and mat[i][c]%p!=0:
                f=mat[i][c]

# 使い方: python3 explore/outer_py.py        （周期4で基数4..40を判定し、mod6 の規則を示す）
# 端オートマトン（型A）を C 版 src/outauto3.c とは独立に Python で再実装したもの。新発見「B≡4 (mod6) の偶数基数には
# 交互パターンの Seal–Brown 端文字列が存在しない」の独立検証に使う。
if __name__ == "__main__":
    print("B  mod6  states  terminals  result   (overflow 0101)")
    for B in range(4, 41):
        seen, edges, terms, cap = solve(B, [0, 1, 0, 1])
        tag = 'CAP' if cap else ('TERM' if terms else 'none')
        print(f"{B:2d}   {B%6}   {len(seen) if seen else 0:6d}     {len(terms) if terms is not None else 0:3d}     {tag}")
