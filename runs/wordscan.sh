# リクレル数がまだ見つかっていない基数で、ダイヤル型・周期語型の族を探す
# 閉路（outauto2cyc -cyc -w）→ 中央で折り返せる列（foldcheck）→ 中心の総当たり（cycnum）→ 記号計算の証明（symbolic_proof_w）
ROOT=$(pwd)
gcc -O2 -o bin/outauto2cyc_w src/outauto2cyc.c && gcc -O2 -o bin/cycnum explore/cycnum.c || exit 1
mkdir -p work/wordscan
one() {  # 基数 B の全周期
  B=$1
  for P in 2 3 4 5 6 7 8 9 10 11 12; do
    for odd in "" "-odd"; do
      d=$ROOT/work/wordscan/B${B}_P${P}${odd}; mkdir -p $d; cd $d
      timeout 3600 $ROOT/bin/outauto2cyc_w -cyc -w -cap 22 -min 1000000000 $odd A $B $P > scan.txt 2>&1
      ls cyc_*.txt > /dev/null 2>&1 || continue
      python3 $ROOT/explore/foldcheck.py cyc_*.txt > fold.txt
      grep -v "c = \[\]" fold.txt | while read line; do
        f=$(echo "$line" | cut -d: -f1)
        cm=1; [ $B -le 12 ] && cm=2
        timeout 1800 $ROOT/bin/cycnum $f 4 $cm 6 > num_$f 2>&1
        grep FOUND num_$f | head -2 | while read fl; do
          T=$(echo "$fl" | sed 's/.*after \([0-9]*\) steps.*/\1/'); L=$(head -1 $f | awk '{print $4}')
          X=$(echo "$fl" | sed 's/.*top first): //')
          echo "== B=$B P=$P$odd $f T=$T L=$L"
          timeout 1800 python3 $ROOT/scripts/symbolic_proof_w.py $B $T $L "$X"
        done
      done
    done
  done
}
export -f one; export ROOT
BASES=${BASES:-"3 5 6 7 10 12 14 15 18 19 21 22 23 24 25 27 28 29 30 31 33 34 35 36 37 38 39 40"}
NP=${NP:-16}
echo "$BASES" | tr ' ' '\n' | xargs -P $NP -I{} bash -c 'one {} > work/wordscan/log_B{}.txt 2>&1'
echo "== results"
for b in $BASES; do cat work/wordscan/log_B$b.txt; done
