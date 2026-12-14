# 端の自動機械の到達グラフの閉路（端のあとに周期語の列が続く形）を、全パターンで探す
gcc -O2 -o bin/outauto2cyc src/outauto2cyc.c || exit 1
mkdir -p work/cycscan
for B in 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 20 26; do
  for P in 2 3 4 5 6 7 8 9 10; do
    for odd in "" "-odd"; do
      timeout 600 ./bin/outauto2cyc -cyc -cap 22 -min 1000000000 $odd A $B $P > work/cycscan/B${B}_P${P}${odd}.txt 2>&1
      n=$(grep -c NONTRIVIAL work/cycscan/B${B}_P${P}${odd}.txt); s=$(grep summary work/cycscan/B${B}_P${P}${odd}.txt | sed 's/.*patterns=/patterns=/' | cut -c1-80)
      echo "B=$B P=$P ${odd:-even}: nontrivial-cycle patterns=$n  $s"
    done
  done
done
