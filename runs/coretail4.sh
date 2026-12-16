# 改良した中心の自動機械（coreauto4t）で、周期語の列（パターン 01、端1対）の中心を深さ無制限で調べる
for v in "4 2" "5 2" "6 2" "4 4"; do set -- $v; gcc -O2 -fopenmp -DDB=$1 -DKW=$2 -o bin/coreauto4t_d$1k$2 src/coreauto4t.c || exit 1; done
export OMP_NUM_THREADS=8 CORE_CAP_LOG=27
mkdir -p work/coretail4
for x in "19 8 d6k2" "13 10 d5k2" "7 12 d4k2" "5 16 d4k4"; do
  set -- $x; f=$(ls work/wordscan/B$1_P2-odd/cyc_*.txt 2>/dev/null | head -1); [ -n "$f" ] || f=work/cycdump/cyc_B$1_P2_ov01_0.txt
  echo "== B=$1 m=$2 $f"
  timeout 10800 ./bin/coreauto4t_$3 $f $2 2> work/coretail4/layers_B$1.txt | cut -c1-300
  tail -2 work/coretail4/layers_B$1.txt
done
