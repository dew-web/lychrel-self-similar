import sys, time
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import p4sym
sig=sys.argv[1]; residues=[int(x) for x in sys.argv[3:]]; M0=int(sys.argv[2]); Mmax=int(1<<14)
todo=[(M0,r) for r in residues]; worst=0; t0=time.time()
while todo:
    M,r=todo.pop(0)
    try:
        st,size,n0=p4sym.closure(sig,M,r,cap=20000)
        print(f"B≡{r} (mod {M}): {st} size={size} valid for B>={M*n0+r}",flush=True); worst=max(worst,M*n0+r)
    except p4sym.Refine:
        if 2*M>Mmax: print(f"B≡{r} (mod {M}): TOO DEEP",flush=True); continue
        todo+=[(2*M,r),(2*M,r+M)]
print("largest threshold:",worst,f"time {time.time()-t0:.1f}s")
