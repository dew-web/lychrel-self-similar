# cyccheck.py — cyc_*.txt の端＋周期語の列が、実際の逆順加算で予言どおりに動くか確かめる。
# 列を長く（r 周期）とり、中心は乱数。各位相で、外側から何対が予言と一致するかを出す。
import sys, random
f = open(sys.argv[1]); B, P, K, L, ov = f.readline().split(); B, P, K, L = int(B), int(P), int(K), int(L)
WA, WB = [], []
for t in range(P):
    s = f.readline().replace('/', ' ').replace('|', ' | ').split()
    j = s.index('|'); WA.append([int(a) for a in s[:j]]); WB.append([int(a) for a in s[j + 1:]])
r = int(sys.argv[2]); random.seed(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
n = K + L * r
def pair(W, t, i): return W[t][i] if i < K else W[t][K + (i - K) % L]
x = [pair(WB, 0, i) for i in range(n)] + [random.randrange(B) for _ in range(9)] + [pair(WA, 0, i) for i in reversed(range(n))]
for step in range(1, 4 * P + 1):
    D = len(x); s = [x[i] + x[D - 1 - i] for i in range(D)]; c = 0; y = []
    for v in s: v += c; y.append(v % B); c = int(v >= B)
    if c: y.append(1)
    x = y; t = step % P; D = len(x)
    ok = 0
    while ok < n and x[ok] == pair(WB, t, ok) and x[D - 1 - ok] == pair(WA, t, ok): ok += 1
    print(f"step {step} (phase {t}): overflow={c}  外側から一致した対 {ok} / {n}")
