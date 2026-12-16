# coreauto5t の探索の内訳（1状態あたりの深さ優先探索の節の数、位相 P に届く枝、刈り込みの位相）を測る
gcc -O2 -fopenmp -DDB=6 -o bin/coreauto5t src/coreauto5t.c && gcc -O2 -fopenmp -DDB=4 -DKW=4 -o bin/coreauto5t_d4k4 src/coreauto5t.c || exit 1
export OMP_NUM_THREADS=8 CORE_CAP_LOG=27 STATS=1
echo "== 19進 周期16（偶奇0）"; ./bin/coreauto5t work/wordscan/B19_P2-odd/cyc_B19_P2_ov01_0.txt 8 0 2>&1 | grep -E "STATS|stored" | grep -v "par0=1" | head -30
echo "== 5進 周期32（層10まで）"; MAXDEPTH=10 ./bin/coreauto5t_d4k4 work/wordscan/B5_P2-odd/cyc_B5_P2_ov01_0.txt 16 0 2>&1 | grep -E "STATS" | head -10
echo "== 6進 Seal–Brown 型（偶奇0）"; cd work && ../bin/coreauto5t -run 6 010101010101 010101010101 atlas/B6_P12/outer_B6_P12_ov010101010101_cin010101010101.txt 2>&1 | grep -E "STATS" | awk 'NR % 6 == 1' | head -10
