# altscan で端の探索が上限（2^24）で決着しなかったものを、上限 2^27 で解き直し、見つかった端の解の中心を調べる。
# 見つかりやすい順: 同じ基数で、ほかの周期の端の解が多い基数から。
ROOT=$(pwd)
gcc -O2 -o bin/outauto3 src/outauto3.c && gcc -O2 -fopenmp -DDB=6 -DKW=6 -o bin/coreauto5t_d6k6 src/coreauto5t.c && gcc -O2 -fopenmp -DDB=7 -DKW=6 -o bin/coreauto5t_d7k6 src/coreauto5t.c && gcc -O2 -fopenmp -DDB=8 -DKW=6 -o bin/coreauto5t_d8k6 src/coreauto5t.c || exit 1
cd work/altscan
for f in log_B*.txt; do b=${f#log_B}; b=${b%.txt}; n=$(grep -c "OUTER SOLUTION EXISTS" $f); grep "INCONCLUSIVE" $f | awk -v n=$n '{print n, $1, $2}'; done | sort -k1,1nr -k3 -V | awk '{print $2, $3}' > outer_todo.txt
echo "outer patterns to redo: $(wc -l < outer_todo.txt)"; head -20 outer_todo.txt
one() {
  B=${1#B=}; P=${2#P=}; k=$((P / 2)); ov=$(printf '01%.0s' $(seq 1 $k)); d=$ROOT/work/altscan/B${B}_P${P}; cd $d
  timeout 7200 $ROOT/bin/outauto3 -w -cap 27 A $B $ov > outer27.txt 2>&1
  echo "B=$B P=$P outer27: $(grep -o 'single pattern: .*' outer27.txt | cut -c1-60)"
  bin=$ROOT/bin/coreauto5t_d8k6; [ $B -le 63 ] && bin=$ROOT/bin/coreauto5t_d7k6; [ $B -le 31 ] && bin=$ROOT/bin/coreauto5t_d6k6
  for o in outer_B*_cin*.txt; do [ -f "$o" ] || continue
    cin=$(head -1 $o | awk '{print $5}'); ov2=$ov; cin2=$cin; [ $((k % 2)) = 1 ] && { ov2=$ov$ov; cin2=$cin$cin; }
    r=$(OMP_NUM_THREADS=4 CORE_CAP_LOG=27 timeout 3600 $bin -run $B $ov2 $cin2 $o 2>&1 | grep -v '^  s0=')
    st=undecided; echo "$r" | grep -q "VERIFIED)" && st=FOUND; [ $(echo "$r" | grep -c "no core of ANY length") -ge 2 ] && st=none
    echo "B=$B P=$P cin=$cin core -> $st"
    [ $st = FOUND ] && { echo "$r" > core_$cin.txt; echo "*** FOUND B=$B P=$P cin=$cin"; }
  done
}
export -f one; export ROOT
cat outer_todo.txt | xargs -P 4 -L 1 bash -c 'one $0 $1' > outer27_log.txt 2>&1
grep -h "FOUND\|core ->" outer27_log.txt | head -40
