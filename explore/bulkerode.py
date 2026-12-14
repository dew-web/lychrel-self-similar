# bulkerode.py — 周期語の本体をもつ数を、端と中心を乱数にして長く回し、
# 本体（周期的な部分）の長さがどう変わるか、本体が回文を妨げ続けるかを測る。
# usage: python3 bulkerode.py B "u.." "v.." delta R steps seed
import sys, random
B = int(sys.argv[1]); u = [int(a) for a in sys.argv[2].split(',')]; v = [int(a) for a in sys.argv[3].split(',')]
delta, R, steps, seed = int(sys.argv[4]), int(sys.argv[5]), int(sys.argv[6]), int(sys.argv[7]); p = len(u)
random.seed(seed); E = 6; c = 7
while (2 * E + 2 * R + c) % p != delta: c += 1
D = 2 * E + 2 * R + c
a = [random.randrange(B) for _ in range(D)]
for i in range(E, E + R): a[i] = v[i % p]
for h in range(E + R + c, E + 2 * R + c): a[h] = u[h % p]
a[D - 1] = max(a[D - 1], 1)
lo_mid, hi_mid = E + R // 2, E + R + c + R // 2   # 列の真ん中（位置は動かない）
def stretch(a, m):    # 位置 m を含む、周期 p で周期的な区間の長さ
    l = m
    while l - 1 >= 0 and l - 1 + p < len(a) and a[l - 1] == a[l - 1 + p]: l -= 1
    r = m
    while r + 1 + p <= len(a) - 1 and a[r + 1] == a[r + 1 - p]: r += 1
    return l, r
blocked = 0; lastok = 0
for t in range(1, steps + 1):
    # 本体の列和（下側の真ん中の1周期）で、回文を妨げているか
    s = [a[i] + a[D - 1 - i] for i in range(lo_mid, lo_mid + p)]
    if any(x >= B for x in s) and not all(x in (0, B + 1) for x in s): blocked += 1
    r = a[::-1]; cc = 0
    for i in range(D):
        y = a[i] + r[i] + cc; a[i] = y % B; cc = int(y >= B)
    if cc: a.append(1); D += 1
    if a == a[::-1]: print(f"step {t}: 回文"); break
    if t % (steps // 10) == 0:
        l1, r1 = stretch(a, lo_mid); l2, r2 = stretch(a, hi_mid)
        print(f"step {t}: D={D} 下の本体 [{l1},{r1}] 長さ {r1-l1+1}  上の本体 [{l2},{r2}] 長さ {r2-l2+1}  本体が回文を妨げた割合 {blocked/t:.3f}")
