#!/usr/bin/env python3
"""signal_laws.py — 型A（ラン2本）の端文字列の「信号」についての2つの定理を確かめる。
docs/NOTES-2026-12-26-signal.md の定理1・2。

  定理1（2進の割り切れ）: 周期 P の端文字列の信号 c_0..c_{P-1} を2進数 W = Σ c_t 2^{P-1-t} と読むと、
         W ≡ 0 (mod gcd(2^P − 1, B − 1))。
  定理2（反転則）: 桁あふれのあるステップの直後、信号は反転する（c_{t+1} = 1 − c_t）。
         1ステップの算術だけで成り立つ（周期性は使わない）。

使い方:
  python3 signal_laws.py local              定理2を、ランダムな列和で直接確かめる（1ステップの計算）
  python3 signal_laws.py files outer_*.txt  端の窓のファイル（outauto3 -w の出力）で定理1・2と、
                                            窓の合同式（mod B−1, mod B+1）を確かめる
"""
import sys, random
from math import gcd


def one_step_overflow(s, B):
    """列和 s_0..s_{K-1}（下端の向き）で1ステップ計算する。返り値: (c, v, 押し込む数字, 次の信号 c')。
    c' は桁あふれで上端が1層ずれたときの次の位相の信号。"""
    K = len(s); lam = [0] * (K + 1)
    for i in range(K): lam[i + 1] = 1 if s[i] + lam[i] >= B else 0
    c = lam[K]
    kap = [0] * K; kap[K - 1] = 1 - c                # 上側の carry（列 i に入る）。ランから 1−c が入る
    for i in range(K - 1, 0, -1): kap[i - 1] = 1 if s[i] + kap[i] >= B else 0
    v = 1 if s[0] + kap[0] >= B else 0               # 桁あふれ
    push = (s[K - 1] + kap[K - 1]) % B               # 押し込む数字
    e = [(s[i] + lam[i]) % B for i in range(K)]      # 新しい下端の数字
    r = [(s[i] + kap[i]) % B for i in range(K)]      # 新しい上端の数字（下端の向きで並べたもの）
    sp = [e[0] + 1] + [e[i] + r[i - 1] for i in range(1, K)]   # 桁あふれ後の次の列和（上端が1層内側へずれる）
    c2 = 0
    for i in range(K): c2 = 1 if sp[i] + c2 >= B else 0
    return c, v, push, c2


def check_local(trials=20000):
    for B in (4, 5, 6, 8, 9, 10, 13, 14, 16):
        n = bad = 0
        for K in range(1, 8):
            for _ in range(trials):
                s = [random.randint(0, 2 * B - 2) for _ in range(K)]
                c, v, push, c2 = one_step_overflow(s, B)
                if v != 1 or push != (B - 1) * c: continue   # 桁あふれ + 受理（押し込む数字 = ω·c）
                n += 1; bad += (c2 != 1 - c)
        print(f"B={B}: 条件を満たす {n} 例, 反転しない {bad}")


def check_files(files):
    nbad = 0
    for fn in files:
        L = open(fn).read().split('\n')
        B, P, K, ov, cin = L[0].split(); B, P, K = int(B), int(P), int(K)
        c = [int(x) for x in cin]
        W = int(cin, 2); g = gcd(2 ** P - 1, B - 1)
        t1 = W % g == 0
        t2 = all(c[(t + 1) % P] == 1 - c[t] for t in range(P) if ov[t] == '1')
        eps = (-1) ** (K - 1); wa = True
        for t in range(P):
            top, bot = L[1 + t].split('|')
            top = list(map(int, top.split())); bot = list(map(int, bot.split()))
            if (sum(bot) - sum(top) + 1) % (B - 1): wa = False     # ds(下端) − ds(上端) ≡ −1 (mod B−1)
        ok = t1 and t2 and wa; nbad += not ok
        print(f"B={B} P={P} ov={ov} cin={cin} K={K}: 定理1 {t1}  定理2 {t2}  窓の合同式 {wa}")
    print("違反:", nbad)


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "files": check_files(sys.argv[2:])
    else: check_local()
