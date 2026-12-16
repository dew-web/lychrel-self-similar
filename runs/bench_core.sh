# 中心の自動機械の速さを比べる（19進、パターン 01、列の長さ 4、周期 16、出発位置 0）
gcc -O2 -DDB=6 -o bin/coreauto2t6 src/coreauto2t.c && gcc -O2 -DDB=6 -o bin/coreauto3t6 src/coreauto3t.c && gcc -O2 -fopenmp -DDB=6 -o bin/coreauto4t src/coreauto4t.c || exit 1
F=work/wordscan/B19_P2-odd/cyc_B19_P2_ov01_0.txt
stamp() { awk -v t0=$(date +%s.%N) '{ cmd="date +%s.%N"; cmd | getline now; close(cmd); printf "[%7.2f s] %s\n", now - t0, $0; fflush() }'; }
echo "== old (coreauto2t: pairs, no lookahead), cap 2^24"
CORE_CAP_LOG=24 timeout 900 ./bin/coreauto2t6 $F 8 0 2>&1 | grep --line-buffered -E "depth|reachable" | head -12 | stamp
echo "== sums + lookahead, single thread (coreauto3t), cap 2^26"
CORE_CAP_LOG=26 timeout 900 ./bin/coreauto3t6 $F 8 0 2>&1 | grep --line-buffered -E "depth|stored" | head -14 | stamp
for th in 1 16; do
  echo "== parallel version (coreauto4t), $th threads, cap 2^26, depth <= 11"
  OMP_NUM_THREADS=$th MAXDEPTH=11 CORE_CAP_LOG=26 timeout 900 ./bin/coreauto4t $F 8 0 2>&1 | grep --line-buffered -E "depth|stored" | head -14 | stamp
done
