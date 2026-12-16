# 先読み1段（LOOK=1、既定）と2段（LOOK=2）の比較。8スレッド
gcc -O2 -fopenmp -DDB=6 -o bin/coreauto5t src/coreauto5t.c && gcc -O2 -fopenmp -DDB=4 -DKW=4 -o bin/coreauto5t_d4k4 src/coreauto5t.c || exit 1
export OMP_NUM_THREADS=8 CORE_CAP_LOG=27
t() { local s=$(date +%s.%N); "$@" > /tmp/bl_$$ 2>&1; local e=$(date +%s.%N); printf "%8.1f s  %s\n" $(echo "$e - $s" | bc) "$(grep -E '^B=' /tmp/bl_$$ | head -2 | grep -o 'stored=[0-9]* dropped=[0-9]* depth=[0-9]*  [=>A-Za-z ]*' | tr '\n' '|')"; }
for look in 1 2; do
  echo "== LOOK=$look"
  t env LOOK=$look ./bin/coreauto5t work/wordscan/B19_P2-odd/cyc_B19_P2_ov01_0.txt 8 0
  ( cd work && t env LOOK=$look ../bin/coreauto5t -run 6 010101010101 010101010101 atlas/B6_P12/outer_B6_P12_ov010101010101_cin010101010101.txt )
  t env LOOK=$look ./bin/coreauto5t_d4k4 work/wordscan/B5_P2-odd/cyc_B5_P2_ov01_0.txt 16 0
done
