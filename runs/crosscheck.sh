# 旧版（coreauto2w: 数字の組、先読みなし）と新版（coreauto5t: 列和、2層同時の刈り込み）の判定を、
# これまでに見つかった端の解すべて（基数 2〜62、上限 2^24、各60秒）で比べる。
gcc -O2 -DDB=6 -o bin/coreauto2w6 src/coreauto2w.c && gcc -O2 -fopenmp -DDB=7 -DKW=4 -o bin/coreauto5t_d7k4 src/coreauto5t.c || exit 1
export CORE_CAP_LOG=24 OMP_NUM_THREADS=4
cd work
verdict() { if echo "$1" | grep -q "VERIFIED)"; then echo FOUND; elif [ $(echo "$1" | grep -cE "no periodic core of ANY length|no core of ANY length") -ge 2 ]; then echo none; else echo undecided; fi; }
for o in $(ls atlas*/B*_P*/outer_B*_ov*_cin*.txt censusodd/B*_P*/outer_B*_ov*_cin*.txt 2>/dev/null); do
  set -- $(head -1 $o); B=$1; ov=$4; cin=$5
  [ $B -le 62 ] || continue
  case $o in atlasodd/*|censusodd/*) ov=$ov$ov; cin=$cin$cin ;; esac
  a=$(timeout 60 ../bin/coreauto2w6 $B $ov $cin $o 2>/dev/null); va=$(verdict "$a")
  b=$(timeout 60 ../bin/coreauto5t_d7k4 -run $B $ov $cin $o 2>/dev/null); vb=$(verdict "$b")
  echo "$B $ov $cin old=$va new=$vb"
done > crosscheck.txt
echo "== totals"; awk '{print $4, $5}' crosscheck.txt | sort | uniq -c
echo "== disagreements where both decided"; awk '$4 != "old=undecided" && $5 != "new=undecided" { o = substr($4, 5); n = substr($5, 5); if (o != n) print }' crosscheck.txt
