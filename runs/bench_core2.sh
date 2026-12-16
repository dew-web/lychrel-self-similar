# coreauto4t（子を作り終えてから先読み）と coreauto5t（2層同時の深さ優先探索）の速さを比べる。8スレッド
for v in 4t 5t; do gcc -O2 -fopenmp -DDB=6 -o bin/coreauto$v src/coreauto$v.c || exit 1; gcc -O2 -fopenmp -DDB=4 -DKW=4 -o bin/coreauto${v}_d4k4 src/coreauto$v.c || exit 1; done
export OMP_NUM_THREADS=8 CORE_CAP_LOG=27
t() { local s=$(date +%s.%N); "$@" > /tmp/bench_out_$$ 2>&1; local e=$(date +%s.%N); printf "%8.1f s  %s\n" $(echo "$e - $s" | bc) "$(grep -E 'stored' /tmp/bench_out_$$ | head -1 | cut -c1-110)"; }
for v in 4t 5t; do
  echo "== $v: 19進 周期16、深さ11まで";  t env MAXDEPTH=11 ./bin/coreauto$v work/wordscan/B19_P2-odd/cyc_B19_P2_ov01_0.txt 8 0
  echo "== $v: 19進 周期16、深さ無制限";  t ./bin/coreauto$v work/wordscan/B19_P2-odd/cyc_B19_P2_ov01_0.txt 8 0
  echo "== $v: 6進 Seal–Brown 型 周期12";  ( cd work && t ../bin/coreauto$v -run 6 010101010101 010101010101 atlas/B6_P12/outer_B6_P12_ov010101010101_cin010101010101.txt )
  echo "== $v: 5進 周期32、深さ10まで";   t env MAXDEPTH=10 ./bin/coreauto${v}_d4k4 work/wordscan/B5_P2-odd/cyc_B5_P2_ov01_0.txt 16 0
done
