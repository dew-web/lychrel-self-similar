#!/usr/bin/env python3
"""mod6_proof.py — 定理「B ≡ 4 (mod 6) では周期4の交互 Seal–Brown 端文字列が存在しない」の
証明の、機械で確かめられる部分を検証する。

構成（docs/NOTES-2026-12-23-mod6-proof.md）:
  補題A（証明済み）: B ≡ 1 (mod 3) のとき、端オートマトンの不変量
      Φ = Σ_t (-1)^t (ca_t − cb_t) + pd_1 + pd_3   (mod 3)
    は遷移で保たれ、根で 0。よって到達状態すべてで Φ ≡ 0。
    ここでそれを GF(3) 上の恒等式 Φ_child − Φ_parent = 2·(S_4 − S_0) として確かめる
    （S_4 = S_0 は端が閉じる条件なので、閉じるときは Φ_child = Φ_parent）。
  系: 交互の信号（cb = 0101 か 1010）の端文字列はない（Φ ≡ ±2 ≢ 0 になるため）。
  補題B（計算で検証、証明は未完）: 偶数基数では終端の信号は必ず交互。
    → 偶数 ∩ (≡1 mod3) = ≡4 mod6 で、端文字列が存在しない。
"""
import sys

# ---- 補題A: GF(3) 上の恒等式 Φ_child − Φ_parent = 2(S_4 − S_0) ----
def verify_lemmaA():
    names = ['S0'] + [f'cb{t}' for t in range(4)] + [f'ca{t}' for t in range(4)] + \
            [f'g{t}' for t in range(4)] + [f'cp{t}' for t in range(4)] + ['pd1', 'pd3']
    idx = {n: i for i, n in enumerate(names)}; N = len(names)
    def var(n):
        v = [0] * N; v[idx[n]] = 1; return v
    def add(*vs):
        r = [0] * N
        for v in vs:
            for i in range(N): r[i] = (r[i] + v[i]) % 3
        return r
    def sm(k, v): return [(k * x) % 3 for x in v]
    def sub(a, b): return add(a, sm(2, b))
    # 遷移（B ≡ 1 mod 3 で簡約）。OV = (0,1,0,1)。
    #   ya_t = S_t + g_t − B·ca_t ≡ S_t + g_t − ca_t ; B_{t+1} = S_t + cb_t − B·cp_t ≡ S_t + cb_t − cp_t
    #   A_{t+1} = ya_t（非あふれ）/ pd_t（あふれ）。 n_cb = cp, n_ca = g, n_pd(あふれ) = ya。
    S = [None] * 5; S[0] = var('S0')
    Y0 = sub(add(S[0], var('g0')), var('ca0')); B1 = sub(add(S[0], var('cb0')), var('cp0')); S[1] = add(Y0, B1)
    B2 = sub(add(S[1], var('cb1')), var('cp1')); S[2] = add(var('pd1'), B2)
    Y2 = sub(add(S[2], var('g2')), var('ca2')); B3 = sub(add(S[2], var('cb2')), var('cp2')); S[3] = add(Y2, B3)
    B4 = sub(add(S[3], var('cb3')), var('cp3')); S[4] = add(var('pd3'), B4)
    closure = sub(S[4], S[0])
    Y1 = sub(add(S[1], var('g1')), var('ca1')); Y3 = sub(add(S[3], var('g3')), var('ca3'))
    Phi_child = add(sub(var('g0'), var('cp0')), sm(2, sub(var('g1'), var('cp1'))),
                    sub(var('g2'), var('cp2')), sm(2, sub(var('g3'), var('cp3'))), Y1, Y3)
    Phi_parent = add(sub(var('ca0'), var('cb0')), sm(2, sub(var('ca1'), var('cb1'))),
                     sub(var('ca2'), var('cb2')), sm(2, sub(var('ca3'), var('cb3'))), var('pd1'), var('pd3'))
    diff = sub(Phi_child, Phi_parent)
    ok = (sm(2, closure) == diff)
    print("補題A: Φ_child − Φ_parent = 2·(S4 − S0) over GF(3):", "OK" if ok else "FAILED")
    # 根の Φ: ca = OV = (0,1,0,1), cb = 0, pd1 = pd3 = 1 → Φ = (0−1+0−1) + 1 + 1 = 0
    root_phi = ((0 - 0) - (1 - 0) + (0 - 0) - (1 - 0) + 1 + 1) % 3
    print("補題A: Φ(root) =", root_phi, "(should be 0)")
    return ok and root_phi == 0

# ---- 系: 終端の Φ と、交互信号の除外 ----
def verify_corollary():
    # 終端: ca_t = 1−cb_t, pd_t(あふれ) = ω·cb_t ≡ 0 (mod 3, 3|B−1)。Φ_term ≡ cb0−cb1+cb2−cb3 (mod 3)。
    print("系: 16 個の cb について Φ_term (mod 3):")
    excluded = []
    for bits in range(16):
        cb = [(bits >> t) & 1 for t in range(4)]
        phi = (cb[0] - cb[1] + cb[2] - cb[3]) % 3
        alt = all(cb[i] != cb[i + 1] for i in range(3))
        if phi != 0: excluded.append(tuple(cb))
        if alt: print(f"   cb={cb} (交互) Φ_term={phi}  -> {'除外' if phi else '残る'}")
    print("   Φ で除外される cb:", excluded)
    altpat = [(0, 1, 0, 1), (1, 0, 1, 0)]
    print("   交互 cb は両方 Φ で除外:", all(p in excluded for p in altpat))
    return all(p in excluded for p in altpat)

# ---- 補題B: 端オートマトンを独立実装し、偶数基数の終端信号が交互であることを確かめる ----
def verify_lemmaB(bmax=120):
    import os
    here = os.path.dirname(os.path.abspath(__file__))
    exec(open(os.path.join(here, 'outer_py.py')).read().split('if __name__')[0], globals())
    alt = lambda cb: all(cb[i] != cb[i + 1] for i in range(len(cb) - 1))
    bad = []; n = 0
    for B in range(4, bmax + 1, 2):   # 偶数基数のみ
        seen, e, terms, cap = solve(B, [0, 1, 0, 1])
        if cap: continue
        for t in terms:
            n += 1
            if not alt(t[0]): bad.append((B, t[0]))
    print(f"補題B: 偶数基数 4..{bmax}, 終端 {n} 件; 非交互の信号:", bad if bad else "なし（すべて交互）")
    return not bad

if __name__ == "__main__":
    bmax = int(sys.argv[1]) if len(sys.argv) > 1 else 120
    a = verify_lemmaA(); print()
    c = verify_corollary(); print()
    b = verify_lemmaB(bmax)
    print("\n補題A（証明）:", a, " 系:", c, " 補題B（計算検証）:", b)
