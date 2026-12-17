# 履歴つきの λ を転送行列で厳密に計算する（explore/lamhist.c）。O N^n O と、その前に段を足したときの収束
gcc -O3 -march=native -fopenmp -o bin/lamhist explore/lamhist.c -lm || exit 1
export OMP_NUM_THREADS=16
run() { ./bin/lamhist "$@"; }
echo "== 2^b 進: O N^n O"
for H in OO ONO ONNO ONNNO ONNNNO; do run 16 $H; done
for H in NONNO OONNO NNONNO NOONNO ONONNO OOONNO; do run 4 $H; done
for H in NONNNO OONNNO; do run 8 $H; done
echo "== 2^b+1 進と 10進: O N^n O"
for B in 9 17 10; do for H in OO ONO ONNO ONNNO ONNNNO; do run $B $H; done; done
echo "== 2^b-1 進"
for H in OO ONO ONNO ONNNO ONNNNO; do run 15 $H; done
