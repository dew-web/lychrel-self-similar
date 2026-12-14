# bulkcheck.py — bulkmap.c の「本体の写像」を、実際の数の逆順加算で確かめる。
# 長い u-列・v-列をもつ数を作り、列の真ん中の数字が予言した語どおりに動くかを数ステップ追う。
# usage: python3 bulkcheck.py B "u0,u1,u2" "v0,v1,v2" delta steps
import sys, random
B = int(sys.argv[1]); u = [int(a) for a in sys.argv[2].split(',')]; v = [int(a) for a in sys.argv[3].split(',')]
delta = int(sys.argv[4]); steps = int(sys.argv[5]); p = len(u)
random.seed(1)
E, R = 6, 600                         # 端の長さ、列の長さ
c = 7
while (2 * E + 2 * R + c) % p != delta: c += 1
D = 2 * E + 2 * R + c
a = [random.randrange(B) for _ in range(D)]          # a[0] が一の位
for i in range(E, E + R): a[i] = v[i % p]
for h in range(E + R + c, E + 2 * R + c): a[h] = u[h % p]
a[D - 1] = max(a[D - 1], 1)
def md(x): return x % p
def chain(w, cin):
    f = []
    for c0 in (0, 1):
        cc = c0
        for k in range(p): cc = int(w[k] + cc >= B)
        f.append(cc)
    cc = f[0] if f[0] == f[1] else cin
    out = []
    for k in range(p):
        x = w[k] + cc; out.append(x % B); cc = int(x >= B)
    return out, f[0] != f[1]
def succ(u, v, d):
    s = [v[k] + u[md(d - 1 - k)] for k in range(p)]; t = [u[k] + v[md(d - 1 - k)] for k in range(p)]
    res = set()
    for cl in (0, 1):
        for ch in (0, 1):
            nv, trl = chain(s, cl); nu, trh = chain(t, ch)
            if (cl and not trl) or (ch and not trh): continue
            for o in (0, 1): res.add((tuple(nu), tuple(nv), (d + o) % p))
    return res
def words(a, D):
    lo0, hi0 = E + 1 * R // 2, E + R + c + R // 2          # 列の真ん中あたりの位置
    nv = [a[lo0 + ((k - lo0) % p)] for k in range(p)]
    nu = [a[hi0 + ((k - hi0) % p)] for k in range(p)]
    # 真ん中の 3 周期ぶんが周期的か
    okv = all(a[lo0 + j] == a[lo0 + j + p] for j in range(-3 * p, 3 * p))
    oku = all(a[hi0 + j] == a[hi0 + j + p] for j in range(-3 * p, 3 * p))
    return tuple(nu), tuple(nv), okv and oku
state = (tuple(u), tuple(v), delta)
for t in range(steps):
    pred = succ(list(state[0]), list(state[1]), state[2])
    r = [a[D - 1 - i] for i in range(D)]
    x = [a[i] + r[i] for i in range(D)]; cc = 0
    for i in range(D):
        y = x[i] + cc; a[i] = y % B; cc = int(y >= B)
    if cc: a.append(1); D += 1
    nu, nv, per = words(a, D)
    new = (nu, nv, D % p)
    print(f"step {t+1}: o={cc} u={list(nu)} v={list(nv)} δ={D % p} 周期的={per} 予言どおり={new in pred}")
    state = new
