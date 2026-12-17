# lam_proofcheck.py — docs/NOTES-2026-12-17-decay.md の定理を機械で確かめる。
#   1. M_N の手で求めた成分（L_a, H_a）が lam_exact.lam_N と一致し、特性多項式が偶奇で次の形になる
#   2. 奇数の B: 4次式は x0=B(B+1)/2 で負、x0+1/32+y（y>=0）で係数がすべて正 → 最大の実根は (x0, x0+1/32)
#   3. M_O: (0,1,0) と (1,0,B-1) を除く全状態が1つの強連結成分で、(0,0,0) に自己ループがある（B=2..60）
#   4. λ_O の三角関数の特性方程式の根が lam_exact.lam_O と一致し、B(λ_O-2/π) → (16-π²)/π³
# 必要なもの: numpy, sympy, mpmath。 usage: python3 lam_proofcheck.py
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, sympy as sp
from mpmath import mp, mpf, asin, cos, pi, exp, mpc, re, findroot, nstr
from lam_exact import lam_N, lam_O

n, x, y = sp.symbols('n x y')
def MN_sym(B, K0, K1, K2):
    L = lambda K: (K + 1) * (K + 2) / sp.Integer(2); H = lambda K: (K + 1) * (2 * B - 2 - K) / sp.Integer(2)
    # 列 = いまの状態 (c,h) = 00,01,10,11、行 = 次の状態 (c',g)
    return sp.Matrix([[L(K0), 0, L(K1), 0], [L(K1), B, L(K2), 0], [0, H(K0), B, H(K1)], [0, H(K1), 0, H(K2) + B]]) / B**2

print("== 1. M_N")
for name, B, K in [("odd B=2n+1", 2*n+1, (n, n-1, n-1)), ("even B=2n", 2*n, (n-1, n-1, n-2))]:
    M = MN_sym(B, *K); cp = sp.factor(sp.expand((M * B**2).charpoly(x).as_expr()))
    print(name, ": det(x - B^2 M) =", cp)
    for nv in (1, 2, 5, 20):
        Bv = int(B.subs(n, nv)); r = max(abs(np.linalg.eigvals(np.array(M.subs(n, nv).evalf(), dtype=float))))
        assert abs(r - lam_N(Bv)) < 1e-12, (Bv, r)
    if name.startswith("odd"): p_odd = sp.expand(4 * cp)
print("   hand-derived matrix == lam_N  OK")

print("== 2. odd B bounds")
x0 = (n + 1) * (2 * n + 1)
print("   p(x0) =", sp.factor(p_odd.subs(x, x0)))
q = sp.expand(p_odd.subs(x, x0 + sp.Rational(1, 32) + y))
ok = all(all(c >= 0 for c in sp.Poly(sp.expand(cf), n).all_coeffs()) for cf in sp.Poly(q, y).all_coeffs())
print("   all coefficients of p(x0+1/32+y) in (n,y) are >= 0:", ok)

print("== 3. M_O class structure")
def MO(B):
    P = [min(s + 1, 2*B - 1 - s) / B**2 for s in range(2*B - 1)]; M = np.zeros((4*B, 4*B)); idx = lambda c, h, u: (c*2 + h)*B + u
    for c in (0, 1):
        for h in (0, 1):
            for u in range(B):
                for s, ps in enumerate(P):
                    for g in (0, 1):
                        if (s + g >= B) != h or (s + c) % B + u > B - 1: continue
                        M[idx(int(s + c >= B), g, (s + g) % B), idx(c, h, u)] += ps
    return M, idx
bad = []
for B in range(2, 61):
    M, idx = MO(B); R = ((M > 0) | np.eye(4*B, dtype=bool)).astype(np.int64)
    for _ in range(10): R = ((R @ R) > 0).astype(np.int64)
    a = idx(0, 0, 0); out = {i for i in range(4*B) if not (R[a, i] and R[i, a])}
    if out != {idx(0, 1, 0), idx(1, 0, B - 1)} or M[a, a] <= 0: bad.append(B)
print("   B=2..60:", "OK" if not bad else bad)

print("== 4. trig characteristic equation for lambda_O")
mp.dps = 50
def det_O(lam, B):
    B = mpf(B); kap = (B + 1) / (lam * B**2); th = 2 * asin(kap / 2); al = (th * (B - mpf(1)/2) - pi/2) / 2
    ap = 1 / (B + 1); b0 = -ap / kap - ap * B
    c1 = cos(th - al); cB = cos(th * (B - 1) - al); N = B - 1; z = exp(mpc(0, 1) * th)
    sC = re(exp(mpc(0, -1) * al) * (N * z - z**2 * (1 - z**N) / (1 - z)) / (1 - z))
    sE = ap * N * (N + 1) * (N + 2) / 6 + (b0 + 1) * N * (N + 1) / 2
    e1 = [-lam * B**2 * c1 - cB, -lam * B**2 * (ap + b0) - (ap * (B - 1) + b0) - 1, lam * B**2 - 1 / (lam * B)]
    e2 = [lam * B**2 * cB, lam * B**2 * (ap * (B - 1) + b0), -1]
    e3 = [-sC / (lam * B**2), lam * B - 1 - sE / (lam * B**2), 0]
    return mp.det(mp.matrix([e1, e2, e3]))
for B in (2, 3, 4, 10, 17, 40):
    r = findroot(lambda l: det_O(l, B), mpf(lam_O(B)))
    assert abs(r - lam_O(B)) < 1e-10, (B, r)
print("   root == lam_O for B=2,3,4,10,17,40  OK")
c1 = (16 - pi**2) / pi**3
for B in (10**4, 10**6, 10**8, 10**10):
    r = findroot(lambda l: det_O(l, B), 2/pi + mpf('0.2')/B)
    print("   B=%-12d B(lam-2/pi)=%s   (16-pi^2)/pi^3=%s" % (B, nstr(B * (r - 2/pi), 13), nstr(c1, 13)))
