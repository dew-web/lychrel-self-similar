# 未解決の基数で、中央で折り返せない周期語の列に中心を合わせる（coreauto2t）。δ が列の長さ L の倍数になる m を選ぶ
ROOT=$(pwd)
gcc -O2 -DDB=6 -o bin/coreauto2t6 src/coreauto2t.c || exit 1
mkdir -p work/coretail2
for b in ${BASES:-3 5 6 7 10 12 14 15 18 19 21 22 23 24 25 27 28 29 30 31 33 34 35 36 37 38 39 40}; do
  for d in work/wordscan/B${b}_P*; do
    [ -f $d/fold.txt ] || continue
    grep "c = \[\]" $d/fold.txt | cut -d: -f1 | while read f; do
      L=$(head -1 $d/$f | awk '{print $4}'); P=$(head -1 $d/$f | awk '{print $2}')
      for m in $(seq 1 $((2 * L))); do
        [ $((m * P)) -le 60 ] || break
        echo "== B=$b $d/$f L=$L m=$m"
        CORE_CAP_LOG=24 timeout 1200 ./bin/coreauto2t6 $d/$f $m 2>&1 | grep -v "skipped" | cut -c1-300
      done
    done
  done
done > work/coretail2/log_${BASES// /_}.txt
grep -B1 "CORE FOUND\|VERIFIED\|FAILED" work/coretail2/log_*.txt | head -40
