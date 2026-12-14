# rerun_outer.sh で6時間でも終わらなかった両端の探索（30・34・37進、周期20、-rep 2）を、23時間・上限 2^29 で解き直す
# 見つかった両端の解があれば、中心も上限 2^26 で調べる
cd work
export OMP_NUM_THREADS=4 CORE_CAP_LOG=26
one() {
  d=$1; cd $d
  B=$(echo $d | sed 's/.*\/B\([0-9]*\)_P.*/\1/'); P=${d##*_P}
  [ -f outer.txt ] && cp outer.txt outer.6h.txt
  timeout 82800 ../../../bin/outauto2.big -w -cap 29 -min 100000 -rep 2 A $B $P > outer.txt 2> outer.err; echo "rc=$?" >> outer.txt
  for o in outer_B*.txt; do [ -f "$o" ] || continue
    ov=$(head -1 $o | awk '{print $4}'); cin=$(head -1 $o | awk '{print $5}')
    [ -s core_${ov}_${cin}.txt ] && grep -q "VERIFIED)\|no periodic core" core_${ov}_${cin}.txt && continue
    timeout 3600 ../../../bin/coreauto2wp10 $B $ov $cin $o > core_${ov}_${cin}.txt 2>&1; echo "rc=$?" >> core_${ov}_${cin}.txt
  done
  echo "$d: $(grep summary outer.txt | sed 's/.*patterns=/patterns=/' | cut -c1-90) $(tail -1 outer.txt) cores: $(grep -l 'VERIFIED)' core_*.txt 2>/dev/null | wc -l) found"
}
export -f one
printf '%s\n' atlas_rep2/B30_P20 atlas_rep2/B34_P20 atlas_rep2/B37_P20 | xargs -P 3 -L 1 bash -c 'one $0'
