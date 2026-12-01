#!/usr/bin/env python3
"""縮約モデル（reduced.c）の桁の増え方を、2対の窓（モンテカルロ）・8〜12対の窓・1対の窓の式と比べる。
usage: reduced_compare.py  （リポジトリの直下で実行）"""
import re, math

def v2(n):
    c = 0
    while n > 0 and n % 2 == 0: n //= 2; c += 1
    return c

red = {}
for line in open('results/2026-11/reduced/reduced_B3-256.txt'):
    m = re.match(r'B=(\d+) reduced=([0-9.]+)', line)
    if m: red[int(m.group(1))] = float(m.group(2))
k2 = {}
for B in range(3, 257):
    t = open(f'results/2026-11/window/small/small_B{B}.txt').read()
    k2[B] = float(re.search(r'k=\s*2\s+overflow rate[^=]*= ([0-9.]+)', t).group(1))
big = {}
for line in open('results/2026-11/window/scan_B3-256.txt'):
    m = re.match(r'B=(\d+) k=\s*(\d+)\s+overflow rate[^=]*= ([0-9.]+)', line)
    if m: big.setdefault(int(m.group(1)), []).append(float(m.group(3)))
big = {B: sum(v) / len(v) for B, v in big.items()}
k1 = {B: (B + 1) / (3 * B - 2) for B in red}

Bs = [B for B in sorted(red) if B >= 9]
def corr(x, y):
    mx, my = sum(x) / len(x), sum(y) / len(y)
    sxy = sum((a - mx) * (b - my) for a, b in zip(x, y)); sx = sum((a - mx) ** 2 for a in x); sy = sum((b - my) ** 2 for b in y)
    return sxy / math.sqrt(sx * sy)
dev = lambda d: [d[B] - k1[B] for B in Bs]          # 1対の窓の式からのずれ
print(f"bases {Bs[0]}..{Bs[-1]} ({len(Bs)} bases): correlation of the deviation from (B+1)/(3B-2)")
print(f"  reduced model vs 2-pair window : {corr(dev(red), dev(k2)):.3f}")
print(f"  reduced model vs 8-12 pair window: {corr(dev(red), dev(big)):.3f}")
print(f"  2-pair window vs 8-12 pair window: {corr(dev(k2), dev(big)):.3f}")
mae = lambda a, b: sum(abs(a[B] - b[B]) for B in Bs) / len(Bs)
print(f"mean |difference|: reduced vs 2-pair {mae(red, k2):.4f}, reduced vs 8-12 pair {mae(red, big):.4f}, k1 formula vs 8-12 pair {mae(k1, big):.4f}")
print()
print("class means (B = 2^a q, q odd, j = v2(q-1)):  k1 formula | reduced | 2 pairs | 8-12 pairs")
for a in (0, 1, 2):
    for j in range(1, 8):
        S = [B for B in Bs if v2(B) == a and (B >> a) > 1 and v2((B >> a) - 1) == j]
        if not S: continue
        f = lambda d: sum(d[B] for B in S) / len(S)
        print(f"  a={a} j={j} (n={len(S):3d}): {f(k1):.4f} | {f(red):.4f} | {f(k2):.4f} | {f(big):.4f}")
print()
print("examples B: k1 | reduced | 2 pairs | 8-12 pairs")
for B in (9, 10, 16, 17, 18, 33, 34, 50, 64, 65, 66, 100, 129, 130, 256):
    print(f"  {B:3d}: {k1[B]:.4f} | {red[B]:.4f} | {k2[B]:.4f} | {big[B]:.4f}")
