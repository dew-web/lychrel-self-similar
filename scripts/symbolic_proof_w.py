#!/usr/bin/env python3
"""中央に周期語の列が1本ある族 N(m) = TOP · w^m · BOT を、すべての m について記号計算で証明する。
symbolic_proof.py の方法（列の長さを m の1次式のまま逆順加算する）を、1種類の数字の列から「語のくり返し」に広げたもの。

表し方: 最下位からの項の並び。項は ('L', d)（1桁）か ('R', w, (a, b))（語 w を a·m + b 回くり返す。w は下位から）。
逆順加算: 位置の区切り（各項の始まりと、その鏡の位置）で区間に分ける。1つの区間の中では、下の数字も鏡の数字も
周期的なので、列和も周期 Lc（2つの語の長さの最小公倍数）で周期的になる。繰り上がりは数周期で周期的になる
（1周期通したときの写像は 0 固定・1 固定・素通しのどれかで、2回で落ち着く）ので、出力も周期 Lc の語のくり返しになる。
区間の長さが m によるときは、先頭の数周期と末尾のあまりを1桁ずつ計算し、中ほどを語のくり返しとして出す。
比較の前に、項の並びを正規形（列をできるだけ下から始め、くり返しを最大にのばす）に直す。

usage: symbolic_proof_w.py B T L x0      T は1周期のステップ数、L は中央の語の長さ、x0 は上位から（基数が 10 を超えるなら "." 区切り）"""
import sys, math, functools

def add(x, y): return (x[0] + y[0], x[1] + y[1])
def sub(x, y): return (x[0] - y[0], x[1] - y[1])
def scal(k, x): return (k * x[0], k * x[1])
M0 = None
def cmpf(x, y):                      # m >= M0 で常に成り立つ大小（変わるなら例外）
    if x == y: return 0
    da, db = x[0] - y[0], x[1] - y[1]
    if da == 0: return -1 if db < 0 else 1
    v0 = da * M0 + db
    if da > 0 and v0 > 0: return 1
    if da < 0 and v0 < 0: return -1
    raise ValueError("order not fixed")

def length(it): return (0, 1) if it[0] == 'L' else scal(len(it[1]), it[2])

def primitive(w):
    for p in range(1, len(w) + 1):
        if len(w) % p == 0 and w == w[:p] * (len(w) // p): return w[:p], len(w) // p
def canon(items):
    """正規形: 語は原始的にし、列はできるだけ下から始め（直前の1桁が語の続きなら列を1つずらす）、
    直後の完全な1周期は列に取り込み、同じ語の列が隣り合えばつなぐ。"""
    out = []
    for it in items:
        if it[0] == 'R':
            w, k = primitive(it[1]); n = scal(k, it[2])
            if n == (0, 0): continue
            if n[0] == 0 and n[1] <= 2:                  # 短い定数回のくり返しは1桁ずつに展開
                for _ in range(n[1]):
                    for d in w: out.append(('L', d))
                continue
            it = ('R', w, n)
            # 直前の1桁が語の最後の数字と同じなら、列を1つ下にずらす（ずらした分は列の後ろに1桁残る）
            tail = []
            while out and out[-1][0] == 'L' and out[-1][1] == it[1][-1]:
                out.pop(); w = it[1]; it = ('R', (w[-1],) + w[:-1], it[2]); tail.insert(0, ('L', w[-1]))
            # 直前が同じ語の列ならつなぐ
            if out and out[-1][0] == 'R' and out[-1][1] == it[1]:
                prev = out.pop(); it = ('R', it[1], add(prev[2], it[2]))
            out.append(it); out.extend(tail)
        else:
            out.append(it)
        # 直前の列に、後ろの完全な1周期を取り込む
        changed = True
        while changed:
            changed = False
            for j in range(len(out) - 1, -1, -1):
                if out[j][0] == 'R': break
            else: break
            r = out[j]; L = len(r[1]); after = out[j + 1:]
            if len(after) >= L and all(a[0] == 'L' for a in after[:L]) and tuple(a[1] for a in after[:L]) == r[1]:
                out[j] = ('R', r[1], add(r[2], (0, 1))); del out[j + 1:j + 1 + L]; changed = True
    return out

def F(items, B):
    starts = [(0, 0)]
    for it in items: starts.append(add(starts[-1], length(it)))
    D = starts[-1]
    for it in items:
        if it[0] == 'R' and cmpf(it[2], (0, 1)) < 0: raise ValueError("run too short")
    pts = []
    for p in starts + [sub(D, s) for s in starts]:
        if p not in pts: pts.append(p)
    pts.sort(key=functools.cmp_to_key(cmpf))
    def seg_at(p):                    # p を含む項の番号（starts[i] <= p < starts[i+1]）
        for i in range(len(items)):
            if cmpf(starts[i], p) <= 0 and cmpf(p, starts[i + 1]) < 0: return i
        raise ValueError("position")
    def digit_fn(i, base_off):         # 項 i の中で、項の始まりから base_off + k 番目の数字を返す関数
        it = items[i]
        if it[0] == 'L': return lambda k: it[1]
        w = it[1]; L = len(w)
        if base_off[0] % L: raise ValueError("phase depends on m")
        return lambda k: w[(base_off[1] + k) % L]
    out, c = [], 0
    for t in range(len(pts) - 1):
        lo, hi = pts[t], pts[t + 1]; ln = sub(hi, lo)
        i = seg_at(lo); dl = digit_fn(i, sub(lo, starts[i]))
        # 鏡: 位置 D−1−q（q = lo + k）。D−1−lo を含む項
        mp = sub(sub(D, lo), (0, 1)); jj = seg_at(mp); off = sub(mp, starts[jj])
        itj = items[jj]
        if itj[0] == 'L': dh = lambda k, d=itj[1]: d
        else:
            wj = itj[1]; Lj = len(wj)
            if off[0] % Lj: raise ValueError("mirror phase depends on m")
            dh = lambda k, wj=wj, Lj=Lj, o=off[1]: wj[(o - k) % Lj]
        Li = 1 if items[i][0] == 'L' else len(items[i][1]); Lj2 = 1 if itj[0] == 'L' else len(itj[1])
        Lc = Li * Lj2 // math.gcd(Li, Lj2)
        col = lambda k: dl(k) + dh(k)
        if ln[0] == 0:
            for k in range(ln[1]):
                v = col(k) + c; out.append(('L', v % B)); c = v // B
            continue
        if ln[0] < 0 or ln[0] % Lc: raise ValueError("bad run length")
        pre = 3 * Lc
        for k in range(pre):
            v = col(k) + c; out.append(('L', v % B)); c = v // B
        # 定常: 1周期通して繰り上がりが同じに戻ることを確かめる
        word = []; cc = c
        for k in range(pre, pre + Lc):
            v = col(k) + cc; word.append(v % B); cc = v // B
        if cc != c: raise ValueError("carry not periodic")
        rest = sub(ln, (0, pre)); q, r = rest[1] // Lc, rest[1] % Lc
        cnt = (rest[0] // Lc, q)
        out.append(('R', tuple(word), cnt))
        for k in range(r):
            v = col(pre + k) + c; out.append(('L', v % B)); c = v // B
    if c: out.append(('L', 1))
    return canon(out)

def rle_template(x, L):                # x は下位から。中央を含む、周期 L の最大の区間を、できるだけ下から始まる完全な周期で切り出す
    D = len(x); m = D // 2
    l = m
    while l - 1 >= 0 and l - 1 + L < D and x[l - 1] == x[l - 1 + L]: l -= 1
    R = m
    while R < D and R - L >= l and x[R] == x[R - L]: R += 1
    R = max(R, l + L)
    cnt = (R - l) // L
    return x[:l], tuple(x[l:l + L]), cnt, x[l + cnt * L:]
def step_num(d, B):
    n, o, c = len(d), [], 0
    for i in range(n):
        v = d[i] + d[n - 1 - i] + c; o.append(v % B); c = v // B
    return o + [1] if c else o
def items_of(bot, w, cnt, top): return [('L', d) for d in bot] + [('R', w, cnt)] + [('L', d) for d in top]
def concrete(items, m):
    out = []
    for it in items:
        if it[0] == 'L': out.append(it[1])
        else: out += list(it[1]) * (it[2][0] * m + it[2][1])
    return out

def main():
    global M0
    B, T, L = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]); s = sys.argv[4]
    x0 = [int(c) for c in (s.strip('.').split('.') if '.' in s else s)][::-1]
    bot, w, k0, top = rle_template(x0, L)
    N = lambda m: bot + list(w) * m + top
    M1 = 50; d = N(M1); temps = []
    for t in range(T):
        b, ww, kk, tp = rle_template(d, L); temps.append((b, ww, kk - M1, tp)); d = step_num(d, B)
    b, ww, kk, tp = rle_template(d, L); delta = kk - M1
    if (b, ww, tp) != (bot, w, top) or delta <= 0: print("does not return to its form"); return
    for cand in range(2, 400):
        M0 = cand
        try:
            ok = True
            for t in range(T):
                cur = canon(items_of(temps[t][0], temps[t][1], (1, temps[t][2]), temps[t][3]))
                nb, nw, nk, ntp = temps[t + 1] if t < T - 1 else (temps[0][0], temps[0][1], temps[0][2] + delta, temps[0][3])
                nxt = canon(items_of(nb, nw, (1, nk), ntp))
                got = F(cur, B)
                if got != nxt:
                    # 念のため、具体的な m で一致するかも見る（正規形の違いだけなら一致する）
                    if any(concrete(got, m) != concrete(nxt, m) for m in (M0, M0 + 1, M0 + 7)): ok = False; break
                    ok = False; print(f"  phase {t}: 正規形が一致しない（具体的な値は一致）"); break
            if ok: break
        except ValueError:
            continue
    else:
        print("symbolic check FAILED"); return
    if not ok: print("symbolic check FAILED"); return
    nonpal = True
    for t in range(T):
        it = canon(items_of(temps[t][0], temps[t][1], (1, temps[t][2]), temps[t][3]))
        rv = canon([(i[0], i[1]) if i[0] == 'L' else ('R', tuple(reversed(i[1])), i[2]) for i in reversed(it)])
        if rv == it: nonpal = False
    def direct(m):
        d = N(m)
        for _ in range(T):
            if d == d[::-1]: return False
            d = step_num(d, B)
        return d == N(m + delta)
    good = [direct(m) for m in range(M0 + 1)]
    mmin = next((m for m in range(M0 + 1) if all(good[m:])), None)
    print(f"base {B}: N(m) = TOP[{len(top)}] ({''.join(map(str, reversed(w))) if B <= 10 else w})^m BOT[{len(bot)}]（語は上位から）, "
          f"F^{T}(N(m)) = N(m+{delta})")
    print(f"  記号計算で m >= {M0} すべて OK; 途中の形はどれも対称でない: {nonpal}; 直接計算で {mmin} <= m <= {M0} OK"
          f"  ==> m >= {mmin} のすべてで証明（最小の数 {len(N(mmin))} 桁）")
main()
