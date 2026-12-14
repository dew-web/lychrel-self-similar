# verify_typec.py — 中央に一様な数字の列がある族（ダイヤル数型）を、直接の逆順加算で長く確かめる。
# x0 を与え、P ステップごとに「中央の一様な列が 2δ 桁伸びただけ」の形に戻るか、回文が出ないかを調べる。
# usage: python3 verify_typec.py B P digits(上位から、"." 区切り) periods
import sys
B, P = int(sys.argv[1]), int(sys.argv[2]); x = [int(a) for a in sys.argv[3].strip('.').split('.')][::-1]; per = int(sys.argv[4])
def center_run(x):          # 中央を含む一様な列 [l, r]
    D = len(x); m = D // 2; d = x[m]; l = m; r = m
    while l > 0 and x[l - 1] == d: l -= 1
    while r < D - 1 and x[r + 1] == d: r += 1
    return l, r, d
def shape(x):
    l, r, d = center_run(x); return x[:l], x[r + 1:], r - l + 1, d
bot0, top0, n0, d0 = shape(x)
print(f"x0: {len(x)} 桁、中央の列 = 数字 {d0} が {n0} 個、下の端 {len(bot0)} 桁、上の端 {len(top0)} 桁")
for k in range(1, per + 1):
    for s in range(P):
        D = len(x); c = 0; y = []
        for i in range(D):
            v = x[i] + x[D - 1 - i] + c; y.append(v % B); c = v // B
        if c: y.append(1)
        x = y
        if x == x[::-1]: print(f"palindrome at step {(k-1)*P+s+1}"); sys.exit(1)
    bot, top, n, d = shape(x)
    if bot != bot0 or top != top0 or d != d0:
        print(f"period {k}: 形が崩れた (中央の数字 {d}, 列 {n})"); sys.exit(1)
    if k <= 3 or k == per: print(f"period {k}: 同じ端、中央の列は数字 {d} が {n} 個（+{n - n0}）")
print(f"{per} 周期（{per * P} ステップ）すべて自己相似、回文なし")
