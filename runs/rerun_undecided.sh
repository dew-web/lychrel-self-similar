# 未決（状態数の上限か時間切れ）の中心と両端を、上限と時間を増やして解き直す
cd work
export OMP_NUM_THREADS=5
export R=$(cd .. && pwd)/bin/coreauto2wp10
[ -x "$R" ] || { echo "missing $R"; exit 1; }
find . -name '*.rerun2[68].txt' -delete
mk() {  # 中心のファイル名から、解き直すコマンドを作る
  f=$1; d=$(dirname $f); b=$(basename $f .txt)
  case $d in
    atlasodd/*) oddp=1 ;; *) oddp=0 ;;
  esac
  case $d in
    p4scan/*) B=${d#p4scan/B}; cin=${b#core_}; cin=${cin#corebig_}; ov=0101; o=$(ls $d/outer_B*.txt | head -1) ;;
    *) B=$(echo $d | sed 's/.*\/B\([0-9]*\)_P.*/\1/'); x=${b#core_}; ov=${x%_*}; cin=${x#*_}; o=$(ls $d/outer_B*_ov${ov}_cin*.txt 2>/dev/null | head -1) ;;
  esac
  [ -n "$o" ] || return
  if [ $oddp = 1 ]; then ov=$ov$ov; cin=$cin$cin; fi
  echo "$B $ov $cin $o $f"
}
find atlas atlas_rep2 atlas3 atlas4 atlasodd censusodd p4scan -name 'core*.txt' 2>/dev/null | while read f; do grep -q "CAPACITY\|rc=124" "$f" && mk "$f"; done > undecided.txt
echo "undecided centers: $(wc -l < undecided.txt)"
run() {  # B ov cin outer orig caplog timeout
  out=$5.rerun$6.txt
  [ -x "$R" ] || { echo "missing R"; return; }
  CORE_CAP_LOG=$6 timeout $7 $R $1 $2 $3 $4 > $out 2>&1; echo "rc=$?" >> $out
  st=undecided; grep -q "VERIFIED)" $out && st=FOUND; [ $(grep -c "no periodic core" $out) -ge 2 ] && st=none
  echo "$1 $2 $3 cap2^$6 -> $st"
}
export -f run
echo "== stage 1: cap 2^26, 1 h each"
cat undecided.txt | xargs -P 8 -L 1 bash -c 'run $0 $1 $2 $3 $4 26 3600' | tee stage1.txt
grep undecided stage1.txt | while read B ov cin rest; do grep "^$B $ov $cin " undecided.txt; done > stage2_in.txt
echo "== stage 2: cap 2^28, 6 h each ($(wc -l < stage2_in.txt) cases)"
cat stage2_in.txt | xargs -P 5 -L 1 bash -c 'run $0 $1 $2 $3 $4 28 21600' | tee stage2.txt
echo "== summary"; cat stage1.txt stage2.txt | awk '{print $NF}' | sort | uniq -c
grep FOUND stage1.txt stage2.txt
