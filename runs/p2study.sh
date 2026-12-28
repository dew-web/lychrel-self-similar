# 周期2（桁あふれ 01）の研究: 基数2〜600の走査と、記号的な閉包
gcc -O2 -o bin/outauto3 src/outauto3.c || exit 1
mkdir -p work/p2study
( for B in $(seq 2 600); do bin/outauto3 -cap 22 A $B 01 2>/dev/null | grep -oE "terminal cin=[01]+|INCONCLUSIVE|CAPACITY" | sed "s/^/$B /"; done > work/p2study/p2_600.txt ) &
cd explore
python3 p2ksym.py 1 2 1 > ../work/p2study/sym_odd.txt 2>&1 &
python3 -c "
import p2ksym
from p4sym import Refine
for sig,M,r in [('10',12,2),('01',12,6)]:
    todo=[(M,r)]
    while todo:
        M2,r2=todo.pop(0)
        try: st,size,n0=p2ksym.closure(sig,2,M2,r2); print(sig,f'B≡{r2} (mod {M2})',st,size,'B>=',M2*n0+r2,flush=True)
        except Refine:
            if 2*M2>12*1024: print(sig,f'B≡{r2} (mod {M2}) TOO DEEP',flush=True); continue
            todo+=[(2*M2,r2),(2*M2,r2+M2)]
" > ../work/p2study/sym_conjE.txt 2>&1 &
wait
