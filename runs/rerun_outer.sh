# 両端の探索が時間切れ・途中終了だったものを、時間と上限を増やして解き直し、見つかった両端の解の中心も調べる
cd work
export OMP_NUM_THREADS=3 CORE_CAP_LOG=26
for f in atlas*/B*_P*/outer.txt censusodd/B*_P*/outer.txt p4scan/B*/outer.txt; do grep -q "rc=0" "$f" || dirname "$f"; done > outer_todo.txt
echo "outer searches to redo: $(wc -l < outer_todo.txt)"
one() {
  d=$1; cd $d
  case $d in
    p4scan/*) B=${d#p4scan/B}; args="A $B 0101"; opt="" ;;
    atlas_rep2/*) B=$(echo $d | sed 's/.*\/B\([0-9]*\)_P.*/\1/'); P=${d##*_P}; args="A $B $P"; opt="-rep 2" ;;
    atlasodd/*|censusodd/*) B=$(echo $d | sed 's/.*\/B\([0-9]*\)_P.*/\1/'); P=${d##*_P}; args="A $B $P"; opt="-odd" ;;
    *) B=$(echo $d | sed 's/.*\/B\([0-9]*\)_P.*/\1/'); P=${d##*_P}; args="A $B $P"; opt="" ;;
  esac
  timeout 21600 ../../../bin/outauto2.big -w -cap 27 -min 100000 $opt $args > outer.txt 2> outer.err; echo "rc=$?" >> outer.txt
  for o in outer_B*.txt; do [ -f "$o" ] || continue
    ov=$(head -1 $o | awk '{print $4}'); cin=$(head -1 $o | awk '{print $5}')
    case $d in atlasodd/*|censusodd/*) ov2=$ov$ov; cin2=$cin$cin ;; *) ov2=$ov; cin2=$cin ;; esac
    [ -s core_${ov}_${cin}.txt ] && grep -q "VERIFIED)\|no periodic core" core_${ov}_${cin}.txt && continue
    timeout 7200 ../../../bin/coreauto2wp10 $B $ov2 $cin2 $o > core_${ov}_${cin}.txt 2>&1; echo "rc=$?" >> core_${ov}_${cin}.txt
  done
  echo "$d: $(grep summary outer.txt | sed 's/.*patterns=/patterns=/' | cut -c1-90) $(tail -1 outer.txt) cores: $(grep -l 'VERIFIED)' core_*.txt 2>/dev/null | wc -l) found"
}
export -f one
cat outer_todo.txt | xargs -P 12 -L 1 bash -c 'one $0'
