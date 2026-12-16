# Seal–Brown 型の中心で、上限 2^30 でも未決だった 45 件を、改良版（coreauto4t -run）で解き直す。
# 注意: 以前の再計算（rerun_undecided.sh）は、同じ ov の「最初の」端のファイルを使っていたので、中心の信号 cin と
# 端の信号が食い違う場合があった（中心は見つかっても、数全体の確かめに失敗して「未決」になる）。ここでは cin が一致する
# 端のファイルを選ぶ。桁あふれが奇数個のパターンでは、中心用に ov と cin を2回くり返しているので、ファイル名は半分で探す。
gcc -O2 -fopenmp -DDB=7 -DKW=4 -o bin/coreauto4t_d7k4 src/coreauto4t.c || exit 1
export OMP_NUM_THREADS=8 CORE_CAP_LOG=27
cd work
grep undecided stage3.txt | sort -u | while read B ov cin rest; do
  line=$(grep -m1 "^$B $ov $cin " stage3_in.txt); set -- $line; d=$(dirname $4)
  o=$(ls $d/outer_B*_ov${ov}_cin${cin}.txt 2>/dev/null | head -1)
  if [ -z "$o" ]; then h=$((${#ov} / 2)); o=$(ls $d/outer_B*_ov${ov:0:$h}_cin${cin:0:$h}.txt 2>/dev/null | head -1); fi
  [ -n "$o" ] || { echo "$B $ov $cin -> no matching outer file"; continue; }
  r=$(timeout 1800 ../bin/coreauto4t_d7k4 -run $B $ov $cin $o 2>/dev/null)
  st=undecided; echo "$r" | grep -q "VERIFIED)" && st=FOUND; [ $(echo "$r" | grep -c "no core of ANY length") -ge 2 ] && st=none
  echo "$B $ov $cin -> $st   [$o] $(echo "$r" | grep -o 'stored=[0-9]* dropped=[0-9]* depth=[0-9]*  [A-Z=>a-z ]*' | tr '\n' ' ')"
  echo "$r" | grep -E "FULL NUMBER|VERIFIED" | head -2 | sed 's/^/      /'
done
