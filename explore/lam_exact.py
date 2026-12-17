# lam_exact.py — 一様乱数の数から1回逆順加算した数の、良い対の連なりの減衰率 λ を、転送行列で厳密に計算する。
#
# 記号: y は一様乱数の D 桁の数（D は十分大きい）。鏡の対 i（外側から 0, 1, 2, …）の列和 s_i = y_i + y_{D-1-i} は
#   独立で、P(s) = min(s+1, 2B-1-s)/B²（s = 0..2B-2）。x = F(y) の数字は
#     下側 x_i       = (s_i + c_i) mod B,   c_{i+1} = [s_i + c_i >= B]   （繰り上がりは外から内へ）
#     上側 x_{D-1-i} = (s_i + g_i) mod B,   g_{i-1} = [s_i + g_i >= B]   （繰り上がりは内から外へ）
#   良い対: x の鏡の位置の2数字の和が B-1 以下。
#
# 桁が増えなかった直後（N）: x の鏡の対 i は (x_i, x_{D-1-i})。
#   対 i を処理する前の状態を (c_i, h_i) とする（h_i = 対 i の上側の数字が外へ出す繰り上がり = g_{i-1}）。
#   s_i と g_i（= 内側から入る繰り上がり）を選び、[s_i + g_i >= B] = h_i を要求する。次の状態は (c_{i+1}, g_i)。
#   4×4 の行列 M_N の最大固有値が λ_N（良さを課さない行列の最大固有値は 1）。
# 桁が増えた直後（O）: x は D+1 桁で、鏡の位置は i <-> D-i。対 i は (x_i, x_{D-i})、x_{D-i} は1つ外側の対 i-1 の上側の数字。
#   状態に「対 i-1 の上側の数字 u = (s_{i-1} + g_{i-1}) mod B」を加える。良い対: (s_i + c_i) mod B + u <= B-1。
#   状態 (c, h, u)、4B×4B の行列 M_O の最大固有値が λ_O。
# usage: python3 lam_exact.py B [B ...]
import sys
import numpy as np

def p_sum(B):
    return [min(s + 1, 2 * B - 1 - s) / B**2 for s in range(2 * B - 1)]

def lam_N(B):
    P = p_sum(B); M = np.zeros((4, 4))
    for c in (0, 1):
        for h in (0, 1):
            for s, ps in enumerate(P):
                for g in (0, 1):
                    if (s + g >= B) != h: continue
                    lo = (s + c) % B; hi = (s + g) % B
                    if lo + hi > B - 1: continue
                    c2 = int(s + c >= B)
                    M[c2 * 2 + g, c * 2 + h] += ps
    return max(abs(np.linalg.eigvals(M)))

def lam_O(B):
    P = p_sum(B); n = 4 * B; M = np.zeros((n, n))
    idx = lambda c, h, u: (c * 2 + h) * B + u
    for c in (0, 1):
        for h in (0, 1):
            for u in range(B):
                for s, ps in enumerate(P):
                    for g in (0, 1):
                        if (s + g >= B) != h: continue
                        lo = (s + c) % B
                        if lo + u > B - 1: continue            # 良い対: 下側の数字 + 1つ外側の対の上側の数字
                        c2 = int(s + c >= B); u2 = (s + g) % B
                        M[idx(c2, g, u2), idx(c, h, u)] += ps
    return max(abs(np.linalg.eigvals(M)))

if __name__ == "__main__":
    print("# B  lambda_N(exact)  lambda_O(exact)   (B -> inf: 1/2, 2/pi = %.6f)" % (2 / np.pi))
    for a in sys.argv[1:]:
        B = int(a); print(f"{B:4d}  {lam_N(B):.6f}  {lam_O(B):.6f}")
