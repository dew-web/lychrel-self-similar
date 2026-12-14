# 本体の写像（explore/bulkmap.c）を基数・語の長さごとに全数で調べる
cd explore && gcc -O2 -o bulkmap bulkmap.c || exit 1
for B in $(seq 3 40); do for p in 1 2; do ./bulkmap $B $p 0; ./bulkmap $B $p 1; done; done
for B in $(seq 3 16); do ./bulkmap $B 3 0; ./bulkmap $B 3 1; done
for B in $(seq 3 7); do ./bulkmap $B 4 0; ./bulkmap $B 4 1; done
