#!/usr/bin/env python3
"""p2ksym.py — 交互の桁あふれ (01)^k の逆向き閉包（p2kback.py）を、基数を記号のまま計算する。p4sym.py の一般化。

B = M n + r（n は記号）。値は n の一次式 α n + β。大小は n が十分大きいときの符号で決め、下限 n0 を記録する。
÷2 の偶奇が n によって変わるときは類を (2M, r), (2M, r+M) に分ける。
usage: python3 p2ksym.py k M r [r ...]   反転則を満たすすべての信号について、各類で閉包に根が入るかを調べる
"""
import sys, os, itertools
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from p4sym import Ctx, Refine, add, mul, const
from p2kback import flip_signals


def preds(C, X, P):
    Ccb, Cca, Cpd = C
    g = Cca; k = P // 2; B = X.B(); two_Bm2 = add(mul(2, B), const(-2)); Bm1 = add(B, const(-1))
    in_digit = lambda d: X.ge0(d) and X.ge0(add(Bm1, mul(-1, d)))
    in_sum = lambda s: X.ge0(s) and X.ge0(add(two_Bm2, mul(-1, s)))
    carry = lambda s, x: 1 if X.ge0(add(s, const(x), mul(-1, B))) else 0
    groups = []
    for j in range(k):
        te, to = 2 * j, 2 * j + 1
        opts = []
        for ca_o in (0, 1):
            so = add(Cpd[j], const(-g[to]), mul(ca_o, B))
            if not in_sum(so) or ca_o != carry(so, g[to]): continue
            for cb_o in (0, 1):
                if Ccb[to] != carry(so, cb_o): continue
                bnext = add(so, const(cb_o), mul(-Ccb[to], B))
                if not in_digit(bnext): continue
                for cb_e in (0, 1):
                    for ca_e in (0, 1):
                        h = X.half(add(so, const(-g[te] - cb_e), mul(ca_e + Ccb[te], B)))
                        if h is None: continue
                        se = h
                        if not in_sum(se): continue
                        if Ccb[te] != carry(se, cb_e) or ca_e != carry(se, g[te]): continue
                        a1 = add(se, const(g[te]), mul(-ca_e, B)); b1 = add(se, const(cb_e), mul(-Ccb[te], B))
                        if not (in_digit(a1) and in_digit(b1)): continue
                        opts.append((cb_e, ca_e, cb_o, ca_o, se, bnext))
        if not opts: return []
        groups.append(opts)
    out = []
    for combo in itertools.product(*groups):
        pds = []; ok = True
        for j in range(k):
            pd = add(combo[(j + 1) % k][4], mul(-1, combo[j][5]))
            if not in_digit(pd): ok = False; break
            pds.append(pd)
        if not ok: continue
        cb = [0] * P; ca = [0] * P
        for j in range(k):
            cb[2 * j], ca[2 * j], cb[2 * j + 1], ca[2 * j + 1] = combo[j][:4]
        out.append((tuple(cb), tuple(ca), tuple(pds)))
    return out


def closure(sig, P, M, r, cap=100000):
    X = Ctx(M, r)
    c = [int(x) for x in sig]
    Bm1 = add(X.B(), const(-1))
    term = (tuple(c), tuple(1 - x for x in c), tuple(mul(c[t], Bm1) for t in range(1, P, 2)))
    root_cb, root_ca = tuple([0] * P), tuple(t % 2 for t in range(P))
    seen = {term}; stack = [term]
    while stack:
        Cst = stack.pop()
        for Q in preds(Cst, X, P):
            if Q not in seen:
                seen.add(Q); stack.append(Q)
                if len(seen) > cap: return 'cap', len(seen), X.n0
    hit = False
    for (cb, ca, pds) in seen:
        if cb == root_cb and ca == root_ca:
            if all(p == const(1) for p in pds): hit = True
            for (a, b) in pds:
                if (a, b) != const(1) and a != 0: X.n0 = max(X.n0, abs(1 - b) // abs(a) + 1)
    return ('ROOT' if hit else 'no-root'), len(seen), X.n0


def run(k, M0, residues, Mmax=1 << 14):
    P = 2 * k; worst = 0; allok = True
    for sig in flip_signals(P):
        todo = [(M0, r) for r in residues]
        while todo:
            M, r = todo.pop(0)
            try:
                st, size, n0 = closure(sig, P, M, r)
            except Refine:
                if 2 * M > Mmax: print(f"sig={sig} B≡{r} (mod {M}): TOO DEEP", flush=True); allok = False; continue
                todo += [(2 * M, r), (2 * M, r + M)]; continue
            thr = M * n0 + r; worst = max(worst, thr)
            if st != 'no-root': allok = False
            print(f"sig={sig} B≡{r} (mod {M}): {st} size={size} valid for B>={thr}", flush=True)
    print(f"ALL no-root: {allok}; largest threshold B: {worst}")


if __name__ == "__main__":
    k, M0 = int(sys.argv[1]), int(sys.argv[2]); run(k, M0, [int(x) for x in sys.argv[3:]])
