# 実際の軌道から自己相似な形を拾う（基数 3〜64、種 1〜20000、3000 ステップ）
gcc -O2 -o bin/orbitmine explore/orbitmine.c || exit 1
mkdir -p work/orbitmine
seq 3 64 | xargs -P 16 -I{} sh -c './bin/orbitmine {} 1 20000 3000 > work/orbitmine/B{}.txt 2> work/orbitmine/B{}.sum'
cat work/orbitmine/*.sum
echo "== new-kind candidates"
cat work/orbitmine/B*.txt | grep "NEW KIND" | awk '{print $1, $4, $5, $8}' | sort | uniq -c | sort -k2,2V | head -100
