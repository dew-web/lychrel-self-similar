#!/usr/bin/env python3
"""p4sym_verify.py — 記号的な逆向き閉包（p4sym.py）を具体的な B に代入したものが、数値の逆向き閉包（p4back.py）と
状態の集合として完全に一致することを確かめる。
usage: python3 p4sym_verify.py SIG M r [r ...]      各類で、下限以上の B を数個とって比べる
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import p4sym, p4back


def sym_closure_set(sig, M, r):
    X = p4sym.Ctx(M, r)
    c = [int(x) for x in sig]
    B = X.B(); Bm1 = p4sym.add(B, p4sym.const(-1))
    term = (tuple(c), tuple(1 - x for x in c), p4sym.mul(c[1], Bm1), p4sym.mul(c[3], Bm1))
    seen = {term}; stack = [term]
    while stack:
        C = stack.pop()
        for P in p4sym.preds(C, X):
            if P not in seen: seen.add(P); stack.append(P)
    return seen, X.n0


def num_closure_set(sig, B):
    term = p4back.terminal(sig, B)
    seen = {term}; stack = [term]
    while stack:
        C = stack.pop()
        for P in p4back.preds(C, B):
            if P not in seen: seen.add(P); stack.append(P)
    return seen


def ev(v, n): return v[0] * n + v[1]


if __name__ == "__main__":
    sig, M = sys.argv[1], int(sys.argv[2])
    for r in map(int, sys.argv[3:]):
        S, n0 = sym_closure_set(sig, M, r)
        for n in range(max(n0, 1), max(n0, 1) + 4):
            B = M * n + r
            inst = {(cb, ca, ev(p1, n), ev(p3, n)) for (cb, ca, p1, p3) in S}
            num = num_closure_set(sig, B)
            print(f"B={B} (≡{r} mod {M}, n={n}): symbolic {len(inst)} states, numeric {len(num)} states, equal: {inst == num}")
