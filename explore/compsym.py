#!/usr/bin/env python3
"""compsym.py — 補数の対称性（定理5）を数値で確かめる。(01)^k の逆向き閉包について
  closure(c の反転) = { (1-cb, 1-ca, B-1-pd) : (cb, ca, pd) ∈ closure(c) }
を、周期 P と基数の範囲で調べる。
usage: python3 compsym.py BMAX_P2_P4 BMAX_P6
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import p2kback as p


def clos(sig, B, P, cap=20000):
    c = [int(x) for x in sig]
    term = (tuple(c), tuple(1 - x for x in c), tuple((B - 1) * c[t] for t in range(1, P, 2)))
    seen = {term}; st = [term]
    while st:
        C = st.pop()
        for Q in p.preds(C, B, P):
            if Q not in seen:
                seen.add(Q); st.append(Q)
                if len(seen) > cap: return None
    return seen


def comp(S, B):
    return {(tuple(1 - x for x in cb), tuple(1 - x for x in ca), tuple(B - 1 - d for d in pd)) for cb, ca, pd in S}


if __name__ == "__main__":
    m24, m6 = int(sys.argv[1]), int(sys.argv[2]); n = bad = 0
    for P, bmax in ((2, m24), (4, m24), (6, m6)):
        for B in range(3, bmax + 1):
            for s in p.flip_signals(P):
                sb = ''.join('1' if x == '0' else '0' for x in s)
                A, C = clos(s, B, P), clos(sb, B, P)
                if A is None or C is None: continue
                n += 1
                if comp(A, B) != C: bad += 1; print('FAIL', P, B, s)
    print('checked', n, 'fail', bad)
