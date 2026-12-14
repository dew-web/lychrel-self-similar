# 周期語の列から出発する中心の自動機械（coreauto2t）を小さい場合で試す
gcc -O2 -DDB=4 -o bin/coreauto2t4 src/coreauto2t.c || exit 1
cd work/cycdump
head -3 cyc_B5_P2_ov01_0.txt; tail -8 cyc_B5_P2_ov01_0.txt
for x in "cyc_B5_P2_ov01_0.txt 16" "cyc_B13_P2_ov01_0.txt 10" "cyc_B7_P2_ov01_0.txt 12" "cyc_B5_P4_ov0101_0.txt 8"; do
  echo "== $x"; CORE_CAP_LOG=24 timeout 1800 ../../bin/coreauto2t4 $x
done
