#!/usr/bin/env python3
"""中央に一様な数字の列が1本ある族（ダイヤル数型）N(m) = TOP d^m BOT を、すべての m について記号計算で証明する。
symbolic_proof.py の F（列の長さを m の1次式のまま逆順加算する厳密な計算）をそのまま使う。
usage: symbolic_proof_c.py B P x0          x0 は上位から、数字を "." 区切り"""
import sys, importlib.util, functools
spec = importlib.util.spec_from_file_location("sp", __file__.replace("symbolic_proof_c.py", "symbolic_proof.py"))
src = open(spec.origin).read().replace("\nmain()", "\n")          # main を呼ばずに関数だけ読む
sp = {}; exec(compile(src, spec.origin, "exec"), sp)
F, step_num, rle, add = sp["F"], sp["step_num"], sp["rle"], sp["add"]

def templ1(x):                            # x は最上位から。最も長い列1本で3つに分ける
    r = rle(x); a = max(range(len(r)), key=lambda i: r[i][1])
    flat = lambda rr: [v for v, l in rr for _ in range(l)]
    return flat(r[:a]), tuple(r[a]), flat(r[a + 1:])
def segs1(A, d, off, E, shift=0):         # 最下位からのラン列
    return sp["normalize"]([(v, (0, 1)) for v in reversed(E)] + [(d, (1, off + shift))] + [(v, (0, 1)) for v in reversed(A)])

def prove(B, P, x0):
    top, (d0, l0), bot = templ1(x0)
    N = lambda m: top + [d0] * m + bot
    M1 = 80; d = N(M1)[::-1]; T = []
    for t in range(P):
        A, (dd, l), E = templ1(d[::-1]); T.append((A, dd, l - M1, E)); d = step_num(d, B)
    A, (dd, l), E = templ1(d[::-1]); delta = l - M1
    if (A, dd, E) != (top, d0, bot) or delta <= 0: print("does not return to its form"); return False
    M0 = None
    for cand in range(1, 300):
        try:
            if all(F(segs1(*T[t]), cand, B) == (segs1(*T[t + 1]) if t < P - 1 else segs1(*T[0], shift=delta)) for t in range(P)): M0 = cand
            break
        except ValueError:
            continue
    if M0 is None: print("symbolic check FAILED"); return False
    nonpal = all([s[0] for s in segs1(*T[t])] != [s[0] for s in segs1(*T[t])][::-1] for t in range(P))
    def direct(m):
        d = N(m)[::-1]
        for t in range(P):
            if d == d[::-1]: return False
            d = step_num(d, B)
        return d == N(m + delta)[::-1]
    good = [direct(m) for m in range(M0)]
    mmin = next((m for m in range(M0 + 1) if all(good[m:])), M0)
    print(f"base {B}: N(m) = TOP[{len(top)}] {d0}^m BOT[{len(bot)}], 中央の数字の位相ごとの値 {[T[t][1] for t in range(P)]}")
    print(f"  F^{P}(N(m)) = N(m+{delta}); 記号計算で m >= {M0} すべて OK; 途中の形はどれも対称でない: {nonpal}; "
          f"直接計算で {mmin} <= m < {M0} OK  ==> m >= {mmin} のすべてで証明（最小の数 {len(N(mmin))} 桁）")
    return nonpal

B, P = int(sys.argv[1]), int(sys.argv[2]); x0 = [int(a) for a in sys.argv[3].strip('.').split('.')]
prove(B, P, x0)
