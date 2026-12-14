# rerun_undecided.sh の2段目（上限 2^28）でも未決だった中心を、上限 2^30（プログラムの最大）で解き直す
# 1件あたり約 60GB 使うので、cpu_80（184GB）で3件ずつ並べる。1件4時間まで。基数・周期の小さいものから。
cd work
export OMP_NUM_THREADS=26
export R=$(cd .. && pwd)/bin/coreauto2wp10
[ -x "$R" ] || { echo "missing $R"; exit 1; }
[ -s stage2.txt ] || { echo "stage2.txt がない（2段目が終わっていない）"; exit 1; }
grep undecided stage2.txt | sort -u | while read B ov cin rest; do grep -m1 "^$B $ov $cin " undecided.txt; done \
  | awk '{print length($2), $1, $0}' | sort -n -k1,1 -k2,2 | cut -d' ' -f3- > stage3_in.txt
echo "== stage 3: cap 2^30, 4 h each ($(wc -l < stage3_in.txt) cases)"
run() {  # B ov cin outer orig caplog timeout
  out=$5.rerun$6.txt
  CORE_CAP_LOG=$6 timeout $7 $R $1 $2 $3 $4 > $out 2>&1; echo "rc=$?" >> $out
  st=undecided; grep -q "VERIFIED)" $out && st=FOUND; [ $(grep -c "no periodic core" $out) -ge 2 ] && st=none
  echo "$1 $2 $3 cap2^$6 -> $st"
}
export -f run
cat stage3_in.txt | xargs -P 3 -L 1 bash -c 'run $0 $1 $2 $3 $4 30 14400' | tee stage3.txt
echo "== summary"; awk '{print $NF}' stage3.txt | sort | uniq -c
grep FOUND stage3.txt
