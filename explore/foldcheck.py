# foldcheck.py — 端＋周期語の列（cyc_*.txt）のうち、列が中央をまたいで1本の周期語として折り返せるものを選ぶ。
# 列の数字を絶対位置 q で u[q mod L] と書けるなら、深さ j の下の数字は u[j]、上の数字は u[D−1−j]。
# 位相0で、ある c について TA[K+i] = TB[K + (c − i) mod L] がすべての i で成り立つかを調べる。
import sys, glob
for fn in sys.argv[1:]:
    f = open(fn); B, P, K, L, ov = f.readline().split(); K, L = int(K), int(L)
    s = f.readline().replace('/', ' ').replace('|', ' | ').split(); j = s.index('|')
    TA = [int(a) for a in s[:j]]; TB = [int(a) for a in s[j + 1:]]
    ok = [c for c in range(L) if all(TA[K + i] == TB[K + (c - i) % L] for i in range(L))]
    word = TB[K:K + L]
    print(f"{fn}: B={B} P={P} L={L} 折り返し可能な c = {ok}  列の語（下側）={word}")
