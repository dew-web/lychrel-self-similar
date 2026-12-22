# 周期4（桁あふれ 0101）を大きい基数で走査する。端: outauto3、中心: coreauto4t（列和だけを持つ。DB=11 で基数1023まで）
# usage: env BASES="601 602 ..." NP=16 [OUT=work/p4big] bash runs/p4big.sh
ROOT=$(pwd); OUT=${OUT:-work/p4big}; mkdir -p $OUT bin
gcc -O3 -march=native -o bin/outauto3_p4 src/outauto3.c && gcc -O3 -march=native -fopenmp -DDB=11 -DKW=2 -o bin/coreauto4t_d11 src/coreauto4t.c || exit 1
one() { B=$1; d=$ROOT/$OUT/B$B; mkdir -p $d; cd $d; rm -f outer_B*.txt core_*.txt
  t0=$(date +%s); timeout 7200 $ROOT/bin/outauto3_p4 -w -cap 26 A $B 0101 > outer.txt 2>&1; rc=$?; t1=$(date +%s)
  s=$(grep -o 'single pattern: .*' outer.txt | cut -c17-70)
  n=0
  for o in outer_B*_cin*.txt; do [ -f "$o" ] || continue; n=1
    cin=$(head -1 $o | awk '{print $5}')
    OMP_NUM_THREADS=1 CORE_CAP_LOG=24 timeout 7200 $ROOT/bin/coreauto4t_d11 -run $B 0101 $cin $o > core_$cin.txt 2>/dev/null; rc2=$?; t2=$(date +%s)
    st="undecided(rc=$rc2)"; grep -q "VERIFIED)" core_$cin.txt && st=FOUND
    [ "$st" != FOUND ] && [ $(grep -c "no core of ANY length" core_$cin.txt) -ge 2 ] && st=none
    echo "B=$B cin=$cin -> $st  outer $((t1-t0))s core $((t2-t1))s"
  done
  [ $n = 0 ] && echo "B=$B outer rc=$rc: $s  $((t1-t0))s"
}
export -f one; export ROOT OUT
echo $BASES | tr ' ' '\n' | xargs -P ${NP:-16} -I{} bash -c 'one {}'
