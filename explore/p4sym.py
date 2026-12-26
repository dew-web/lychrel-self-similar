#!/usr/bin/env python3
"""p4sym.py — p4back.py の逆向き計算を、基数 B を記号のまま行う（計算機援用の証明）。

B = M n + r（n は記号、十分大きい）と書き、値はすべて n の一次式 α n + β（α, β は整数）で持つ。
  - 大小比較は n が十分大きいときの符号で決め、その判断が正しくなる n の下限 n0 を記録する。
  - ÷2 で α が奇数（偶奇が n によって変わる）なら、類 (M, r) を (2M, r) と (2M, r+M) に分けてやり直す。
各類で、信号 sig の終端から逆向きの閉包を計算し、根が入るかを調べる。閉包が有限で根が入らなければ、
その類の B ≥ M n0 + r にはその信号の端文字列がない。それより小さい B は p4back.py で数値的に確かめる。

usage: python3 p4sym.py SIG MOD RESIDUES...   例: python3 p4sym.py 1100 4 0 1 2
"""
import sys


class Refine(Exception):
    pass


class Ctx:
    def __init__(self, M, r):
        self.M, self.r, self.n0 = M, r, 0

    def B(self): return (self.M, self.r)

    def ge0(self, v):                      # α n + β >= 0 for all large n ?
        a, b = v
        if a > 0:
            if b < 0: self.n0 = max(self.n0, -(b // a) if (-b) % a == 0 else -b // a + 1)
            return True
        if a < 0:
            if b >= 0: self.n0 = max(self.n0, b // (-a) + 1)
            return False
        return b >= 0

    def half(self, v):
        a, b = v
        if a % 2: raise Refine()
        if b % 2: return None
        return (a // 2, b // 2)


def add(*vs): return (sum(v[0] for v in vs), sum(v[1] for v in vs))
def mul(k, v): return (k * v[0], k * v[1])
def const(k): return (0, k)


def preds(C, X):
    Ccb, Cca, y1, y3 = C
    g = Cca; B = X.B(); out = []
    for bits in range(256):
        cb = [(bits >> t) & 1 for t in range(4)]
        ca = [(bits >> (4 + t)) & 1 for t in range(4)]
        s1 = add(y1, const(-g[1]), mul(ca[1], B))
        s3 = add(y3, const(-g[3]), mul(ca[3], B))
        h0 = X.half(add(s1, const(-g[0] - cb[0]), mul(ca[0] + Ccb[0], B)))
        h2 = X.half(add(s3, const(-g[2] - cb[2]), mul(ca[2] + Ccb[2], B)))
        if h0 is None or h2 is None: continue
        s0, s2 = h0, h2
        b1 = add(s0, const(cb[0]), mul(-Ccb[0], B)); a1 = add(s0, const(g[0]), mul(-ca[0], B))
        b2 = add(s1, const(cb[1]), mul(-Ccb[1], B)); a2 = add(s2, mul(-1, b2))
        a3 = add(s2, const(g[2]), mul(-ca[2], B)); b3 = add(s2, const(cb[2]), mul(-Ccb[2], B))
        b0 = add(s3, const(cb[3]), mul(-Ccb[3], B)); a0 = add(s0, mul(-1, b0))
        Bm1 = add(B, const(-1))
        ok = True
        for d in (a0, b0, a1, b1, a2, b2, a3, b3):
            if not X.ge0(d) or not X.ge0(add(Bm1, mul(-1, d))): ok = False; break
        if not ok: continue
        s = (s0, s1, s2, s3)
        for t in range(4):
            if Ccb[t] != (1 if X.ge0(add(s[t], const(cb[t]), mul(-1, B))) else 0): ok = False; break
            if ca[t] != (1 if X.ge0(add(s[t], const(g[t]), mul(-1, B))) else 0): ok = False; break
        if not ok: continue
        out.append((tuple(cb), tuple(ca), a2, a0))
    return out


def closure(sig, M, r, cap=200000):
    X = Ctx(M, r)
    c = [int(x) for x in sig]
    B = X.B(); Bm1 = add(B, const(-1))
    term = (tuple(c), tuple(1 - x for x in c), mul(c[1], Bm1), mul(c[3], Bm1))
    root = ((0, 0, 0, 0), (0, 1, 0, 1), const(1), const(1))
    seen = {term}; stack = [term]
    while stack:
        C = stack.pop()
        for P in preds(C, X):
            if P not in seen:
                seen.add(P); stack.append(P)
                if len(seen) > cap: return 'cap', len(seen), X.n0
    # 根と一致する可能性: pd の一次式が定数 1 に等しい状態（大きい n で）。α≠0 の一致点は n0 に含める
    hit = False
    for (cb, ca, p1, p3) in seen:
        if cb == root[0] and ca == root[1]:
            same = True
            for p in (p1, p3):
                if p == const(1): continue
                same = False
                a, b = p
                if a != 0: X.n0 = max(X.n0, abs(1 - b) // abs(a) + 1)   # 一致する n より大きく取る
            if same: hit = True
    return ('ROOT' if hit else 'no-root'), len(seen), X.n0


def run(sig, M0, residues, Mmax=1 << 12):
    todo = [(M0, r) for r in residues]; results = []
    while todo:
        M, r = todo.pop(0)
        try:
            res = closure(sig, M, r)
            results.append((M, r) + res)
        except Refine:
            if 2 * M > Mmax: results.append((M, r, 'too-deep', 0, 0)); continue
            todo += [(2 * M, r), (2 * M, r + M)]
    return results


if __name__ == "__main__":
    sig, M0 = sys.argv[1], int(sys.argv[2]); residues = [int(x) for x in sys.argv[3:]]
    worst = 0
    for (M, r, st, size, n0) in sorted(run(sig, M0, residues)):
        Bmin = M * n0 + r
        worst = max(worst, Bmin)
        print(f"B ≡ {r} (mod {M}): {st:8s} closure size {size:6d}  valid for B >= {Bmin}")
    print("largest threshold B:", worst)
