#!/usr/bin/env python3
"""p2kback.py — 交互の桁あふれ (01)^k（周期 P = 2k、奇数位相で桁あふれ）の型A端オートマトンを逆向きにたどる。
p4back.py の一般化。子の状態 C = (C_cb[P], C_ca[P], C_pd[奇数 t]) と親の carry ビット (cb_t, ca_t) から
  奇数 t: s_t = C_pd_t - g_t + B ca_t
  偶数 t: s_t = (s_{t+1} - g_t - cb_t + B(ca_t + C_cb_t)) / 2
  偶数 t: a_{t+1} = s_t + g_t - B ca_t,  b_{t+1} = s_t + cb_t - B C_cb_t
  奇数 t: b_{t+1} = s_t + cb_t - B C_cb_t, a_{t+1} = s_{t+1} - b_{t+1}（= 親の pd_t。添字は mod P）
が決まる（g = C_ca）。数字の範囲と carry の整合を満たすものが親。
usage: python3 p2kback.py k BMIN BMAX     各基数で、終端から逆向きの閉包に根が入る信号を出す（信号は反転則を満たすものだけ）
"""
import sys, itertools


def preds(C, B, P):
    """位相の対 (2j, 2j+1) ごとに候補を作り、隣の対とは親の pd（a_{2j+2} = s_{2j+2} - b_{2j+2}）の範囲で突き合わせる。"""
    Ccb, Cca, Cpd = C
    g = Cca; k = P // 2
    groups = []
    for j in range(k):
        te, to = 2 * j, 2 * j + 1
        opts = []
        for ca_o in (0, 1):
            so = Cpd[j] - g[to] + B * ca_o
            if so < 0 or so > 2 * B - 2 or ca_o != (1 if so + g[to] >= B else 0): continue
            for cb_o in (0, 1):
                if Ccb[to] != (1 if so + cb_o >= B else 0): continue
                bnext = so + cb_o - B * Ccb[to]                 # b_{2j+2}
                if bnext < 0 or bnext > B - 1: continue
                for cb_e in (0, 1):
                    for ca_e in (0, 1):
                        n = so - g[te] - cb_e + B * (ca_e + Ccb[te])
                        if n % 2: continue
                        se = n // 2
                        if se < 0 or se > 2 * B - 2: continue
                        if Ccb[te] != (1 if se + cb_e >= B else 0) or ca_e != (1 if se + g[te] >= B else 0): continue
                        a1 = se + g[te] - B * ca_e; b1 = se + cb_e - B * Ccb[te]   # a_{2j+1}, b_{2j+1}
                        if not (0 <= a1 <= B - 1 and 0 <= b1 <= B - 1): continue
                        opts.append((cb_e, ca_e, cb_o, ca_o, se, bnext))
        if not opts: return []
        groups.append(opts)
    out = []
    for combo in itertools.product(*groups):
        pds = []; ok = True
        for j in range(k):
            se_next = combo[(j + 1) % k][4]; bnext = combo[j][5]
            pd = se_next - bnext                                  # 親の pd_{2j+1} = a_{2j+2}
            if pd < 0 or pd > B - 1: ok = False; break
            pds.append(pd)
        if not ok: continue
        cb = [0] * P; ca = [0] * P
        for j in range(k):
            cb[2 * j], ca[2 * j], cb[2 * j + 1], ca[2 * j + 1] = combo[j][:4]
        out.append((tuple(cb), tuple(ca), tuple(pds)))
    return out


def reach(sig, B, P, cap=300000):
    c = [int(x) for x in sig]
    term = (tuple(c), tuple(1 - x for x in c), tuple((B - 1) * c[t] for t in range(1, P, 2)))
    root = (tuple([0] * P), tuple(t % 2 for t in range(P)), tuple([1] * (P // 2)))
    seen = {term}; stack = [term]
    while stack:
        C = stack.pop()
        if C == root: return True
        for Q in preds(C, B, P):
            if Q not in seen:
                seen.add(Q); stack.append(Q)
                if len(seen) > cap: return None
    return False


def flip_signals(P):
    for odd_bits in itertools.product((0, 1), repeat=P // 2):
        c = [0] * P
        for j, t in enumerate(range(1, P, 2)): c[t] = odd_bits[j]
        for t in range(1, P, 2): c[(t + 1) % P] = 1 - c[t]
        yield ''.join(map(str, c))


if __name__ == "__main__":
    k, lo, hi = map(int, sys.argv[1:4]); P = 2 * k
    for B in range(lo, hi + 1):
        found = [s for s in flip_signals(P) if reach(s, B, P)]
        if found: print(B, found, flush=True)
