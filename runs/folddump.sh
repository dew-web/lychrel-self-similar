# 自明でない閉路をもつ全パターンについて、閉路（端＋列）を書き出し、中央で折り返せる列を選ぶ
mkdir -p work/folddump && cd work/folddump
for f in ../cycscan/B*.txt; do
  b=$(basename $f .txt); B=$(echo $b | sed 's/B\([0-9]*\)_P.*/\1/')
  for ov in $(grep NONTRIVIAL $f | sed 's/.*ov=//'); do
    [ ${#ov} -ge 3 ] || continue
    timeout 600 ../../bin/outauto2cyc_w -cyc -w -cap 22 A $B $ov > /dev/null 2>&1
  done
done
python3 ../../explore/foldcheck.py cyc_*.txt > fold.txt
grep -v "c = \[\]" fold.txt
