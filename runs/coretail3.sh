# 対称性で出発位置を絞り、上限 2^30 で、いちばん軽い周期語の列（パターン 01、端1対）の中心を探す
gcc -O2 -DDB=5 -o bin/coreauto2t5 src/coreauto2t.c || exit 1
mkdir -p work/coretail3
for x in "19 8" "13 10" "7 12"; do
  set -- $x; f=$(ls work/wordscan/B$1_P2-odd/cyc_*.txt 2>/dev/null | head -1); [ -n "$f" ] || f=$(ls work/cycdump/cyc_B$1_P2_ov01_0.txt)
  echo "== B=$1 $f m=$2"
  CORE_CAP_LOG=30 ./bin/coreauto2t5 $f $2 2> work/coretail3/layers_B$1.txt | grep -v "skipped"
done
