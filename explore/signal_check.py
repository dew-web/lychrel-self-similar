#!/usr/bin/env python3
"""signal_check.py — check Theorems 1 and 2 of docs/NOTES-2026-12-24-signal.md on every stored type-A end string.

Theorem 1 (binary divisibility): W(c) = sum c_t 2^(P-1-t) is divisible by gcd(2^P - 1, B - 1), and 1 <= sum c <= P-1.
Theorem 2 (flip law): v_t = 1 implies c_{t+1} = 1 - c_t.
Each outer_*.txt file is first re-verified with the column-sum map Psi (explore/sigma_dyn.py); files that are not
Psi-consistent type-A end strings are skipped.
usage: python3 explore/signal_check.py [dir ...]      (default: work results families)"""
import sys, os
from math import gcd
from collections import Counter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sigma_dyn import check

dirs = sys.argv[1:] or ["work", "results", "families"]
files = []
for d in dirs:
    for root, _, names in os.walk(d):
        files += [os.path.join(root, n) for n in names if n.startswith("outer_") and n.endswith(".txt")]
seen = set(); skipped = 0; nD = 0; bad1 = []; flips = Counter(); bad2 = []; pairs = Counter()
for fn in sorted(files):
    try:
        r = check(fn)
    except Exception:
        skipped += 1; continue
    if not r["psi_ok"]:
        skipped += 1; continue
    B, P, v, c = r["B"], r["P"], r["v"], r["c"]
    key = (B, P, v, c, r["K"])
    if key in seen: continue
    seen.add(key)
    W = int(c, 2); D = gcd(2 ** P - 1, B - 1); s = c.count("1")
    if D > 1: nD += 1
    if W % D or not (1 <= s <= P - 1): bad1.append((B, P, v, c))
    for t in range(P):
        a, b = int(v[t]), int(v[(t + 1) % P]); cs = int(c[t]) + int(c[(t + 1) % P])
        pairs[(a, b, cs)] += 1
        if a == 1:
            flips[b] += 1
            if cs != 1: bad2.append((B, P, v, c, t))
print(f"type-A end strings: {len(seen)} (skipped files: {skipped}); periods: {sorted(set(k[1] for k in seen))}")
print(f"Theorem 1: checked {len(seen)}, with D>1: {nD}, violations: {len(bad1)} {bad1[:3]}")
print(f"Theorem 2: positions with v_t=1: {sum(flips.values())} (next v=0: {flips[0]}, next v=1: {flips[1]}), violations: {len(bad2)} {bad2[:3]}")
for a, b in ((0, 0), (0, 1)):
    print(f"  for comparison, v_t v_t+1 = {a}{b}: c_t+c_t+1 = 0/1/2 occurs {pairs[(a,b,0)]}/{pairs[(a,b,1)]}/{pairs[(a,b,2)]} times")
