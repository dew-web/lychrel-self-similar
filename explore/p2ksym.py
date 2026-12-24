#!/usr/bin/env python3
"""p2ksym.py — symbolic backward closure of the end automaton (type A, period P=2k, overflow (01)^k).
Values are a*B + b with Fractions; B runs over a residue class r mod M and is large; every comparison
is resolved for large B and the largest B where a comparison could flip is recorded (threshold).
usage: p2ksym.py k mode [-v] [r ...]     mode: nonalt | h1bad | all   (-v: print the closure states)
Reports, per residue class: closure size, max depth, threshold, and whether a root successor
(computed symbolically by the same rules) can coincide with a closure state."""
import sys, itertools
from fractions import Fraction as F
M = 64
class Ctx:
    def __init__(s, r): s.r = r; s.thr = F(0); s.flag = None
    def even(s, v):
        a, b = v; am = a * M
        if am.denominator != 1 or am.numerator % 2: s.flag = "M too small"; return False
        x = a * s.r + b
        return x.denominator == 1 and x.numerator % 2 == 0
    def ge(s, v, w):
        da, db = v[0] - w[0], v[1] - w[1]
        if da == 0: return db >= 0
        t = abs(db / da)
        if t > s.thr: s.thr = t
        return da > 0
def add(*vs): return (sum(v[0] for v in vs), sum(v[1] for v in vs))
def sc(k, v): return (k * v[0], k * v[1])
def C(x): return (F(0), F(x))
Bv = (F(1), F(0)); ZERO = C(0)
def bit(x, t): return (x >> t) & 1
def preds(ctx, st, P):
    ncbw, ncaw, npd = st                       # npd: tuple over odd phases
    g = [bit(ncaw, t) for t in range(P)]; ncb = [bit(ncbw, t) for t in range(P)]
    TOP = add(sc(2, Bv), C(-2)); WM = add(Bv, C(-1))
    def inr(v): return ctx.ge(v, ZERO) and ctx.ge(TOP, v)
    def ind(v): return 1 if ctx.ge(v, Bv) else 0
    odd = list(range(1, P, 2)); even = list(range(0, P, 2))
    out = set()
    for cas in itertools.product((0, 1), repeat=len(odd)):
        S = [None] * P; ca = [0] * P; cb = [0] * P; ok = True
        for i, t in enumerate(odd):
            S[t] = add(npd[i], C(-g[t]), sc(cas[i], Bv)); ca[t] = cas[i]
            if not inr(S[t]): ok = False; break
        if not ok: continue
        # even phases: choices (cb, ca) each, independent given S[t+1]
        opts = []
        for t in even:
            o = []
            for c in (0, 1):
                for a in (0, 1):
                    num = add(S[t + 1], C(-g[t] - c), sc(a + ncb[t], Bv))
                    if not ctx.even(num): continue
                    s0 = (num[0] / 2, num[1] / 2)
                    if not inr(s0): continue
                    if ind(add(s0, C(g[t]))) != a or ind(add(s0, C(c))) != ncb[t]: continue
                    o.append((c, a, s0))
            opts.append(o)
        for choice in itertools.product(*opts):
            for i, t in enumerate(even): cb[t], ca[t], S[t] = choice[i]
            # odd phases: cb choice and pd
            oopts = []
            for t in odd:
                o = []
                for c in (0, 1):
                    if ind(add(S[t], C(c))) != ncb[t]: continue
                    p = add(S[(t + 1) % P], sc(-1, add(S[t], C(c), sc(-ncb[t], Bv))))
                    if not (ctx.ge(p, ZERO) and ctx.ge(WM, p)): continue
                    o.append((c, p))
                oopts.append(o)
            for oc in itertools.product(*oopts):
                cbw = 0; caw = 0; pds = []
                for i, t in enumerate(odd): cb[t] = oc[i][0]; pds.append(oc[i][1])
                for t in range(P): cbw |= cb[t] << t; caw |= ca[t] << t
                out.add((cbw, caw, tuple(pds)))
    return out
def terminals(P, mode):
    W = add(Bv, C(-1)); alt1 = sum(1 << t for t in range(1, P, 2)); alt2 = sum(1 << t for t in range(0, P, 2))
    out = []
    for c in range(1 << P):
        isalt = c in (alt1, alt2)
        h1 = all(bit(c, t) + bit(c, (t + 1) % P) == 1 for t in range(1, P, 2))
        take = (mode == "all") or (mode == "nonalt" and not isalt) or (mode == "h1bad" and not h1)
        if take: out.append((c, (~c) & ((1 << P) - 1), tuple(sc(bit(c, t), W) for t in range(1, P, 2))))
    return out
def rootsucc(ctx, P):
    """symbolic successors of the root layer (cb=0, ca_t=t&1, pd=1 at odd t, leading digit>=1 at even t)."""
    res = set(); odd = list(range(1, P, 2))
    for gm in range(1 << P):
        g = [bit(gm, t) for t in range(P)]
        for br in itertools.product((0, 1), repeat=len(odd)):
            al = F(1); be = ZERO; coef = []
            for t in range(P):
                coef.append((al, be))
                if t % 2 == 0: al, be = 2 * al, add(sc(2, be), C(g[t]))
                else: al, be = al, add(be, C(1), sc(-br[odd.index(t)], Bv))
            S0 = (be[0] / (1 - al), be[1] / (1 - al))
            a, b = S0
            if (a * M).denominator != 1 or (a * ctx.r + b).denominator != 1: continue
            S = [add(sc(c[0], S0), c[1]) for c in coef]
            ok = True; pds = []; cbw = 0
            for t in range(P):
                St = S[t]
                if not (ctx.ge(St, ZERO) and ctx.ge(add(sc(2, Bv), C(-2)), St)): ok = False; break
                if t % 2 == 0:
                    if ctx.ge(add(St, C(g[t])), Bv): ok = False; break      # need S+g < B
                    if not ctx.ge(add(St, C(g[t])), C(1)): ok = False; break  # leading digit >= 1
                else:
                    if not ctx.ge(add(St, C(g[t])), Bv): ok = False; break  # need S+g >= B
                    n = 1 if ctx.ge(St, Bv) else 0
                    if n != br[odd.index(t)]: ok = False; break
                    cbw |= n << t; pds.append(add(St, C(g[t]), sc(-1, Bv)))
            if ok: res.add((cbw, gm, tuple(pds)))
    return res
def fmt(v):
    a, b = v; s = "" if a == 0 else ("B" if a == 1 else f"{a}B")
    if b != 0 or not s: s += (("+" if b > 0 and s else "") + str(b))
    return s
if __name__ == "__main__":
    k = int(sys.argv[1]); mode = sys.argv[2]; P = 2 * k
    rest = sys.argv[3:]; verbose = "-v" in rest; rest = [x for x in rest if x != "-v"]
    classes = [int(x) for x in rest] or list(range(M))
    for r in classes:
        ctx = Ctx(r)
        seen = {}; q = []
        for s in terminals(P, mode): seen[s] = 0; q.append(s)
        i = 0; cap = 20000; done = True   # cap: give up (done=False) if the closure grows beyond this
        while i < len(q):
            s = q[i]; i += 1
            for p in preds(ctx, s, P):
                if p not in seen:
                    seen[p] = seen[s] + 1; q.append(p)
            if len(seen) > cap: done = False; break
        RS = rootsucc(ctx, P); coll = []
        for s in RS:
            for t in seen:
                if s[0] != t[0] or s[1] != t[1]: continue
                same = True; Bs = set()
                for u, v in zip(s[2], t[2]):
                    da, db = u[0] - v[0], u[1] - v[1]
                    if da == 0:
                        if db != 0: same = False
                    else: Bs.add(-db / da)
                if not same: continue
                if not Bs: coll.append("IDENTICAL"); continue
                if len(Bs) == 1:
                    b0 = Bs.pop()
                    if b0.denominator == 1 and b0 > 0 and b0 % M == r: coll.append(int(b0))
        maxd = max(seen.values()) if seen else 0
        print(f"P={P} mode={mode} r={r:2d}: done={done} |C|={len(seen)} maxdepth={maxd} threshold={float(ctx.thr):.1f} flag={ctx.flag} rootsucc={len(RS)} collisions={coll}")
        if verbose:
            for s_, d in sorted(seen.items(), key=lambda x: (x[1], x[0][0], x[0][1])):
                print(f"   d={d} cb={''.join(str(bit(s_[0], t)) for t in range(P))} ca={''.join(str(bit(s_[1], t)) for t in range(P))} "
                      + " ".join(f"pd{t}={fmt(v)}" for t, v in zip(range(1, P, 2), s_[2])))
        sys.stdout.flush()
