# verify_word.py — 中央に周期語の列が1本ある族 N(k) = TOP · w^k · BOT（w は長さ L の語）を、直接の逆順加算で長く確かめる。
# x0（上位から、区切りなしの数字列。基数が 10 を超えるなら "." 区切り）と周期 T を与え、
# T ステップごとに、両端が同じで中央の語のくり返しだけが伸びた形に戻るか、途中に回文が出ないかを調べる。
# usage: python3 verify_word.py B T x0 L periods
import sys
B, T = int(sys.argv[1]), int(sys.argv[2]); s = sys.argv[3]; L = int(sys.argv[4]); per = int(sys.argv[5])
x = [int(c) for c in (s.strip('.').split('.') if '.' in s else s)][::-1]
def shape(x):
    # 長さ L の語の、最も長いくり返し区間（中央を含むもの）
    D = len(x); m = D // 2; best = None
    for st in range(m - L, m + 1):
        if st < 0: continue
        l = st; r = st + L
        while l - L >= 0 and x[l - L:l] == x[l:l + L]: l -= L
        while r + L <= D and x[r:r + L] == x[r - L:r]: r += L
        if best is None or r - l > best[1] - best[0]: best = (l, r)
    l, r = best
    return x[:l], tuple(x[l:l + L]), (r - l) // L, x[r:]
b0, w0, k0, t0 = shape(x)
print(f"x0: {len(x)} 桁、中央の語 {list(w0)[::-1]}（上位から）× {k0}、下の端 {len(b0)} 桁、上の端 {len(t0)} 桁")
for k in range(1, per + 1):
    for st in range(T):
        D = len(x); c = 0; y = []
        for i in range(D):
            v = x[i] + x[D - 1 - i] + c; y.append(v % B); c = v // B
        if c: y.append(1)
        x = y
        if x == x[::-1]: print(f"palindrome at step {(k - 1) * T + st + 1}"); sys.exit(1)
    b, w, kk, t = shape(x)
    if (b, w, t) != (b0, w0, t0): print(f"period {k}: 形が崩れた"); sys.exit(1)
    if k <= 2 or k == per: print(f"period {k}: 同じ両端、語のくり返し {kk} 回（+{kk - k0}）")
print(f"{per} 周期（{per * T} ステップ）すべて自己相似、回文なし")
