#!/usr/bin/env python3
"""p4back.py — 周期4・桁あふれ 0101 の型A端オートマトンを、内側（ラン）から外へ逆向きにたどる。

前向きの1層の遷移（src/outauto3.c の dfs と同じ）:
  位相 t の層の数字 (a_t, b_t)、s_t = a_t + b_t。親（外側）の状態 (cb, ca, pd)、推測 g_t。
    n_cb_t = [s_t + cb_t >= B],  b_{t+1} = s_t + cb_t - B n_cb_t
    [s_t + g_t >= B] = ca_t,      y_t = s_t + g_t - B ca_t,  n_ca_t = g_t
    t = 0,2（桁あふれなし）: a_{t+1} = y_t        t = 1,3（桁あふれ）: a_{t+1} = pd_t, n_pd_t = y_t
    閉じる条件: a_4 + b_4 = s_0（位相0の数字は (a_4, b_4)）
逆向き: 子（内側）の状態 C = (C_cb, C_ca, C_pd1, C_pd3) が与えられたとき、g = C_ca、n_cb = C_cb、y_1 = C_pd1、
  y_3 = C_pd3 は既知。親の carry ビット (cb_t, ca_t)（256 通り）を決めると、
    s_1 = y_1 - g_1 + B ca_1,  s_3 = y_3 - g_3 + B ca_3,
    s_0 = (s_1 - g_0 - cb_0 + B(ca_0 + C_cb_0)) / 2,  s_2 = (s_3 - g_2 - cb_2 + B(ca_2 + C_cb_2)) / 2,
  から層の数字と親の pd_1 = a_2、pd_3 = a_0 が一意に決まる。数字の範囲と carry の整合を確かめて親とする。

根: cb = 0000, ca = 0101, pd_1 = pd_3 = 1。終端（信号 c）: cb = c, ca = 1 - c, pd_1 = (B-1)c_1, pd_3 = (B-1)c_3。
usage: python3 p4back.py BMIN BMAX    逆向きの閉包に根が入るかを、信号 1100 / 0011 / 0101 / 1010 ごとに調べる
"""
import sys


def preds(C, B):
    Ccb, Cca, y1, y3 = C
    g = Cca
    out = []
    for bits in range(256):
        cb = [(bits >> t) & 1 for t in range(4)]
        ca = [(bits >> (4 + t)) & 1 for t in range(4)]
        s1 = y1 - g[1] + B * ca[1]
        s3 = y3 - g[3] + B * ca[3]
        n0 = s1 - g[0] - cb[0] + B * (ca[0] + Ccb[0])
        n2 = s3 - g[2] - cb[2] + B * (ca[2] + Ccb[2])
        if n0 % 2 or n2 % 2: continue
        s0, s2 = n0 // 2, n2 // 2
        b1 = s0 + cb[0] - B * Ccb[0]; a1 = s0 + g[0] - B * ca[0]
        b2 = s1 + cb[1] - B * Ccb[1]; a2 = s2 - b2
        a3 = s2 + g[2] - B * ca[2]; b3 = s2 + cb[2] - B * Ccb[2]
        b0 = s3 + cb[3] - B * Ccb[3]; a0 = s0 - b0
        digs = (a0, b0, a1, b1, a2, b2, a3, b3)
        if any(d < 0 or d > B - 1 for d in digs): continue
        s = (s0, s1, s2, s3)
        if any(Ccb[t] != (1 if s[t] + cb[t] >= B else 0) for t in range(4)): continue
        if any(ca[t] != (1 if s[t] + g[t] >= B else 0) for t in range(4)): continue
        out.append((tuple(cb), tuple(ca), a2, a0))
    return out


def root_in_closure(term, B, cap=2_000_000):
    seen = {term}; stack = [term]
    root = ((0, 0, 0, 0), (0, 1, 0, 1), 1, 1)
    while stack:
        C = stack.pop()
        if C == root: return True
        for P in preds(C, B):
            if P not in seen:
                seen.add(P); stack.append(P)
                if len(seen) > cap: return None
    return root in seen


def terminal(sig, B):
    c = [int(x) for x in sig]
    return (tuple(c), tuple(1 - x for x in c), (B - 1) * c[1], (B - 1) * c[3])


if __name__ == "__main__":
    lo, hi = int(sys.argv[1]), int(sys.argv[2])
    for B in range(lo, hi + 1):
        res = {sig: root_in_closure(terminal(sig, B), B) for sig in ("1100", "0011", "0101", "1010")}
        found = [s for s, v in res.items() if v]
        if found or any(v is None for v in res.values()):
            print(B, "reachable:", found, "" if all(v is not None for v in res.values()) else "CAP")
