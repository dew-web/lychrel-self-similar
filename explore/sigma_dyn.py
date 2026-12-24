#!/usr/bin/env python3
"""sigma_dyn.py — 端の文字列を「列和の並び」で表した決定的な写像 Ψ と、outauto3 -w の出力の解析。

端の文字列（K 層）の状態は、各層の列和 σ_k = (上側の数字) + (下側の数字)（k=0 が最も外側）だけで決まる。
1ステップ Ψ:
  下側: cb_0 = 0、b'_k = (σ_k + cb_k) mod B、cb_{k+1} = [σ_k + cb_k ≥ B]。信号 c = cb_K（ランへ入る繰り上がり）。
  上側: g_{K-1} = 1 − c（中心が反転して返す繰り上がり）、t'_k = (σ_k + g_k) mod B、g_{k-1} = [σ_k + g_k ≥ B]。
        桁あふれ v = g_{-1}。
  v = 0: σ'_k = t'_k + b'_k。先頭 t'_0 ≥ 1 が必要。
  v = 1: 押し出される数字 t'_{K-1} = ω·c が必要（ω = B−1）。σ'_0 = 1 + b'_0、σ'_k = t'_{k-1} + b'_k。
端の解（周期 P・桁あふれ v）⟺ Ψ の周期点で、桁あふれの列が v のもの。
usage:
  python3 sigma_dyn.py check outer_*.txt     各ファイルを Ψ で検証し、信号・位相2の対称性を表示
"""
import sys

def step(sigma, B):
    """Ψ を1回。戻り値 (σ', c, v)、制約違反なら None。"""
    K = len(sigma); w = B - 1
    cb = 0; bnew = [0] * K
    for k in range(K):
        x = sigma[k] + cb
        bnew[k] = x - B if x >= B else x
        cb = 1 if x >= B else 0
    c = cb
    g = 1 - c; tnew = [0] * K
    for k in range(K - 1, -1, -1):
        x = sigma[k] + g
        tnew[k] = x - B if x >= B else x
        g = 1 if x >= B else 0
    v = g
    if v == 0:
        if tnew[0] == 0: return None
        return [tnew[k] + bnew[k] for k in range(K)], c, v
    if tnew[K - 1] != w * c: return None
    return [1 + bnew[0]] + [tnew[k - 1] + bnew[k] for k in range(1, K)], c, v

def read_outer(fn):
    lines = open(fn).read().split('\n')
    B, P, K, ov, cin = lines[0].split()
    B, P, K = int(B), int(P), int(K)
    tops, bots = [], []
    for t in range(P):
        a, b = lines[1 + t].split('|')
        tops.append([int(x) for x in a.split()]); bots.append([int(x) for x in b.split()])
    return B, P, K, ov, cin, tops, bots

def check(fn):
    B, P, K, ov, cin, tops, bots = read_outer(fn)
    sig = [[tops[t][k] + bots[t][k] for k in range(K)] for t in range(P)]
    ok = True; cs = ''; vs = ''
    for t in range(P):
        r = step(sig[t], B)
        if r is None: ok = False; break
        s2, c, v = r
        cs += str(c); vs += str(v)
        if s2 != sig[(t + 1) % P]: ok = False; break
    sym2 = (P % 2 == 0) and all(sig[t] == sig[(t + 2) % P] for t in range(P))
    return dict(B=B, P=P, K=K, ov=ov, cin=cin, psi_ok=ok and cs == cin and vs == ov, c=cs, v=vs, sym2=sym2)

if __name__ == "__main__":
    if sys.argv[1] == "check":
        for fn in sys.argv[2:]:
            r = check(fn)
            print(f"B={r['B']} P={r['P']} K={r['K']} ov={r['ov']} cin={r['cin']} psi_ok={r['psi_ok']} "
                  f"sym2={r['sym2']}")
