# 形のある種（中央の一様な列、または 0 と B−1 の列＋乱数の両端）から軌道を回して、自己相似な形を拾う
gcc -O2 -o bin/orbitmine explore/orbitmine.c || exit 1
mkdir -p work/orbitmine2
seq 3 64 | xargs -P 16 -I{} sh -c './bin/orbitmine {} -{} 4000 3000 > work/orbitmine2/B{}.txt 2> work/orbitmine2/B{}.sum'
cat work/orbitmine2/*.sum
echo "== kinds found"
cat work/orbitmine2/B*.txt | grep -v SCALING | awk '{print $1, $8, $9}' | sort | uniq -c | sort -k2,2V
echo "== scaling candidates"
grep -h SCALING work/orbitmine2/B*.txt | head -30
