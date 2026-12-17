# 交互パターン (01)^k に絞った探索（リクレル数が知られていない基数）。端: outauto3、中心: coreauto5t
# 使い方: env BASES="..." KS="..." bash runs/altscan.sh
ROOT=$(pwd)
gcc -O2 -o bin/outauto3 src/outauto3.c && gcc -O2 -fopenmp -DDB=8 -DKW=4 -o bin/coreauto5t_d8k4 src/coreauto5t.c || exit 1
mkdir -p work/altscan
one() {  # 基数 B のすべての k
  B=$1
  for k in $KS; do
    ov=$(printf '01%.0s' $(seq 1 $k)); P=${#ov}
    d=$ROOT/work/altscan/B${B}_P${P}; mkdir -p $d; cd $d
    timeout 1800 $ROOT/bin/outauto3 -w -cap 24 A $B $ov > outer.txt 2>&1
    for o in outer_B*_cin*.txt; do [ -f "$o" ] || continue
      cin=$(head -1 $o | awk '{print $5}'); ov2=$ov; cin2=$cin
      [ $((k % 2)) = 1 ] && { ov2=$ov$ov; cin2=$cin$cin; }      # 桁あふれが奇数個: 中心は2周期分
      r=$(OMP_NUM_THREADS=1 CORE_CAP_LOG=26 timeout 1800 $ROOT/bin/coreauto5t_d8k4 -run $B $ov2 $cin2 $o 2>/dev/null)
      st=undecided; echo "$r" | grep -q "VERIFIED)" && st=FOUND; [ $(echo "$r" | grep -c "no core of ANY length") -ge 2 ] && st=none
      echo "B=$B P=$P ov=$ov cin=$cin -> $st"
      [ $st = FOUND ] && { echo "$r" > core_$cin.txt; echo "*** FOUND B=$B P=$P cin=$cin"; }
    done
    echo "B=$B P=$P outer: $(grep -o 'single pattern: .*' outer.txt | cut -c1-60)"
  done
}
export -f one; export ROOT KS
echo $BASES | tr ' ' '\n' | xargs -P ${NP:-8} -I{} bash -c 'one {} >> work/altscan/log_B{}.txt 2>&1'
grep -h "FOUND\|-> " work/altscan/log_B*.txt | grep -v "none$" | head -50
