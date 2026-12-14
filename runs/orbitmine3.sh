# 短い語のくり返しだけの数から軌道を回して、自己相似な形を拾う（端は桁あふれから自然にできる）
gcc -O2 -o bin/orbitmine3 explore/orbitmine.c || exit 1
mkdir -p work/orbitmine3
seq 3 64 | xargs -P 16 -I{} sh -c './bin/orbitmine3 {} -{} 3000 -3000 > work/orbitmine3/B{}.txt 2> work/orbitmine3/B{}.sum'
cat work/orbitmine3/*.sum
echo "== kinds found"
cat work/orbitmine3/B*.txt | grep -v SCALING | awk '{print $1, $8, $9}' | sort | uniq -c | sort -k2,2V
echo "== scaling candidates"
grep -h SCALING work/orbitmine3/B*.txt | head -30
