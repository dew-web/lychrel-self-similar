#!/usr/bin/env python3
"""gen_data.py — families/ の族から Lean のデータ（Lychrel/Data.lean と Lychrel/Main.lean）を書き出す。
各族について、1周期の長さ P、ランの伸び δ、成り立つ最小の m0 を直接計算で求める（Lean でもう一度確かめる）。
usage: python3 lean/gen_data.py   （リポジトリの直下で実行）"""
import re, sys, os
sys.path.insert(0, "scripts")
from symbolic_proof2 import templ  # noqa: E402

DIG = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"

def step(d, B):
    n, o, c = len(d), [], 0
    for i in range(n):
        v = d[i] + d[n - 1 - i] + c; o.append(v % B); c = v // B
    return o + [1] if c else o

def evalP(parts, m):          # parts は上位から: ("lit", [...]) / ("run", d)。返り値は下位から
    big = []
    for kind, v in parts:
        big += v if kind == "lit" else [v] * m
    return big[::-1]

def direct(B, P, delta, parts, m):
    d = evalP(parts, m)
    for _ in range(P):
        if d == d[::-1]: return False
        d = step(d, B)
    return d == evalP(parts, m + delta)

def find_delta(B, P, parts, m=40):
    d = evalP(parts, m)
    for _ in range(P): d = step(d, B)
    for delta in range(1, 2 * P + 1):
        if d == evalP(parts, m + delta): return delta
    return None

FAMS = []   # (名前, B, P, parts（上位から）, 説明)

def add(name, B, P, parts, desc):
    FAMS.append((name, B, P, parts, desc))

# 1. 9進の族 N(m) = P 8^m C 0^m S（論文の主定理）
digs = lambda s: [int(c, 36) for c in s]
add("b9", 9, 10, [("lit", digs("1012563461128208006630705832188788502108582878207")), ("run", 8),
                  ("lit", digs("10581")), ("run", 0), ("lit", digs("782087205811204808870238508037588811821254465208"))],
    "9進、ランが2本（論文の定理1）")

# 2. ダイヤル型
add("b13d8", 13, 20, [("lit", digs("16997073BBBB03300775553316A87388201760AB688A29A1C425C")), ("run", 8),
                      ("lit", digs("90514C2A929995BAC5710387478A51335567710231AABC37168A6"))], "13進、ダイヤル型 d=8")
add("b13d4", 13, 20, [("lit", digs("1699716BA12AC883AC02401B3926B211C99CC5577799B6245944ACB56C216442A32B08A70")), ("run", 4),
                      ("lit", digs("3C7B80A23A333712075BC94585427B9977655BCA9B222A52A3A11410CA4880A219C7168A6"))], "13進、ダイヤル型 d=4")
add("b4d1", 4, 12, [("lit", digs("10332020022301310")), ("run", 1), ("lit", digs("03101333133113230"))], "4進、ダイヤル型 d=1")
add("b4d2", 4, 12, [("lit", digs("103320200023")), ("run", 2), ("lit", digs("302333113230"))], "4進、ダイヤル型 d=2")

# 3. families/ のランが2本の族
for fn in sorted(os.listdir("families")):
    path = os.path.join("families", fn)
    txt = open(path).read()
    base = re.match(r"base(\d+)_period(\d+)", fn)
    if not base or fn.startswith(".") or "dial" in fn or "word" in fn: continue
    # 形式1: TOP/CEN/BOT の列
    for blk in re.split(r"(?=^B=\d+ P=\d+ par0=\d+:)", txt, flags=re.M):
        h = re.match(r"B=(\d+) P=(\d+) par0=(\d+): top \d+ \+ run (\d+)\^m \+ center \d+ \+ run (\d+)\^\(m\+(\d+)\)", blk)
        if not h: continue
        B, P, par, a, c, off = map(int, h.groups())
        lists = {k: [int(v) for v in re.findall(r"\d+", re.search(k + r": \[(.*?)\]", blk, re.S).group(1))] if re.search(k + r": \[(.*?)\]", blk, re.S) else [] for k in ("TOP", "CEN", "BOT")}
        parts = [("lit", lists["TOP"]), ("run", a), ("lit", lists["CEN"]), ("run", c), ("lit", [c] * off + lists["BOT"])]
        add(f"b{B}p{P}q{par}", B, P, parts, f"{B}進、ランが2本、周期{P}（{fn}、par0={par}）")
    # 形式2: FULL NUMBER
    k = 0
    for blk in re.split(r"(?=^B=\d+ P=\d+ par0=\d+ delta)", txt, flags=re.M):
        h = re.match(r"B=(\d+) P=(\d+) par0=(\d)", blk)
        mm = re.search(r"FULL NUMBER x0 \((\d+) digits\): (.*)", blk)
        if not h or not mm: continue
        B, P, par = int(h.group(1)), int(h.group(2)), int(h.group(3))
        s = mm.group(2).strip()
        x = [int(t) for t in s.split()] if B > 36 else [DIG.index(ch) for ch in s]
        top, (a, l1), cen, (c, l2), bot = templ(x)
        if l1 != l2: continue
        add(f"b{B}p{P}x{k}", B, P, [("lit", top), ("run", a), ("lit", cen), ("run", c), ("lit", bot)],
            f"{B}進、ランが2本、周期{P}（{fn}、{k + 1}つ目）")
        k += 1

def lean_list(l): return "[" + ", ".join(map(str, l)) + "]"

data, main, report = [], [], []
for name, B, P, parts, desc in FAMS:
    delta = find_delta(B, P, parts)
    if delta is None: print("skip (no delta):", name); continue
    lits = sum(len(v) for kind, v in parts if kind == "lit")
    M0 = lits + 2 * P + 10
    ok = [direct(B, P, delta, parts, m) for m in range(M0)]
    if not all(ok[M0 // 2:]): print("skip (direct fails):", name); continue
    m0 = next(m for m in range(M0) if all(ok[m:]))
    lo = []
    for kind, v in reversed(parts):
        lo.append(f".lit {lean_list(v[::-1])}" if kind == "lit" else f".run {v}")
    data.append(f"/-- {desc}。F^{P}(N(m)) = N(m+{delta})、m ≥ {m0} -/\n"
                f"def {name} : Fam := {{ B := {B}, P := {P}, δ := {delta}, m0 := {m0}, M0 := {M0}, fuel := 1000000, "
                f"parts := [{', '.join(lo)}] }}\n")
    main.append(f"theorem {name}_check : {name}.check = true := by native_decide\n"
                f"/-- {desc}: m ≥ {m0} の N(m) はすべて基数 {B} のリクレル数 -/\n"
                f"theorem {name}_lychrel : ∀ m, {name}.m0 ≤ m → ∀ t, isPal (iter {name}.B t ({name}.N m)) = false :=\n"
                f"  {name}.lychrel {name}_check (by decide)\n")
    report.append(f"{name}: B={B} P={P} delta={delta} m0={m0} M0={M0}")

open("lean/Lychrel/Data.lean", "w").write(
    "-- gen_data.py が families/ から書き出したデータ（手で直さない）。parts は下位から。\n"
    "import Lychrel.Family\n\nnamespace Lychrel\n\n" + "\n".join(data) + "\nend Lychrel\n")
open("lean/Lychrel/Main.lean", "w").write(
    "-- gen_data.py が書き出した各族の定理（手で直さない）。\n"
    "import Lychrel.Data\n\nnamespace Lychrel\n\n" + "\n".join(main) + "\nend Lychrel\n")
print("\n".join(report)); print(len(report), "families")
