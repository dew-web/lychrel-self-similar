# 後ろ向き閉包による判定と、記号計算による証明の再現（docs/NOTES-2026-12-24-signal.md）。
# usage: env BMAX4=2258 BMAX6=300 NP=8 sh runs/backscan.sh
# 出力は work/backscan/。B ≡ 3 (mod 4) の一部の基数は閉包が大きく、数値版では overflow（未判定）になる。
set -e
OUT=work/backscan; mkdir -p $OUT bin
gcc -O2 -o bin/p4back explore/p4back.c
gcc -O2 -o bin/p2kback explore/p2kback.c
NP=${NP:-8}
# 1) 周期4: 非交互の終端からの閉包（数値）。根の後続が入れば非交互の信号の端文字列が存在する。
seq 2 ${BMAX4:-2258} | xargs -P $NP -I{} ./bin/p4back {} {} > $OUT/p4_nonalt.txt
# 2) 記号計算（B を法 64 の剰余類ごとに変数のまま）: 定理3・反転則・周期2
seq 0 63 | awk '$1%4!=3' | xargs -P $NP -I{} python3 explore/p2ksym.py 2 nonalt {} > $OUT/sym_p4_nonalt.txt
seq 0 63 | xargs -P $NP -I{} python3 explore/p2ksym.py 2 h1bad {} > $OUT/sym_p4_flip.txt
seq 0 63 | xargs -P $NP -I{} python3 explore/p2ksym.py 3 h1bad {} > $OUT/sym_p6_flip.txt
seq 1 2 63 | xargs -P $NP -I{} python3 explore/p2ksym.py 1 all {} > $OUT/sym_p2_odd.txt
# 3) 周期6・すべての終端からの閉包（数値）。hit=1 が端文字列の存在。
seq 2 ${BMAX6:-300} | xargs -P $NP -I{} ./bin/p2kback 3 {} {} all > $OUT/p6_all.txt
# 4) 保存済みの端文字列で定理1・2を照合
python3 explore/signal_check.py > $OUT/signal_check.txt
echo "p4 hits with B%4!=3: $(grep 'rootsucc_in_Cbad=[1-9]' $OUT/p4_nonalt.txt | grep -vc 'mod4=3' || true)"
for f in $OUT/sym_*.txt; do echo "$f: classes $(grep -c '^P=' $f), not closed $(grep -c done=False $f), collisions $(grep -v 'collisions=\[\]' $f | grep -c '^P=' || true)"; done
echo "p6 hits with B%6==4: $(grep 'hit=[1-9]' $OUT/p6_all.txt | grep -c 'mod6=4' || true), undecided: $(grep -c overflow $OUT/p6_all.txt || true)"
