# 履歴つきの W(j) を厳密に計算し、relax.c と同じ j=4..16 の当てはめで λ を出す（explore/lamhist.c、W=1）
gcc -O3 -march=native -fopenmp -o bin/lamhist explore/lamhist.c -lm || exit 1
export OMP_NUM_THREADS=16 W=1
for B in 4 8 9 10 15 16 17; do for H in OO ONO ONNO ONNNO ONNNNO; do ./bin/lamhist $B $H; done; done
echo "== 前に1段・2段足す"
for H in NONNO OONNO NNONNO NOONNO ONONNO OOONNO; do ./bin/lamhist 4 $H; done
for H in NONNNO OONNNO NNONNNO; do ./bin/lamhist 8 $H; done
for H in NONNNNO; do ./bin/lamhist 16 $H; done
for H in NONNNO OONNNO; do ./bin/lamhist 9 $H; done
