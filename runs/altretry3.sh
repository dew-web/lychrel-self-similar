# altscan で未決だった (01)^k の中心を、coreauto5t・上限 2^28・8スレッドで解き直す。
# 検証も兼ねて、まず既知の6進の族を再現する。
# usage: env CASES="B:P B:P ..." bash runs/altretry3.sh    （P は端の周期。中心は k 奇なら 2P）
ROOT=$(pwd)
gcc -O3 -march=native -fopenmp -DDB=7 -DKW=6 -o bin/c5t_d7k6 src/coreauto5t.c || exit 1
export CORE_CAP_LOG=28 OMP_NUM_THREADS=8
# 検証: 6進の族（周期12、cin=010101010101）を既知の端ファイルから
echo "=== self-test: base 6 ==="
ls work/altscan/B6_P12 2>/dev/null >/dev/null && {
  o=$(ls work/altscan/B6_P12/outer_B6_P12_*.txt 2>/dev/null | head -1)
  [ -n "$o" ] && timeout 300 ./bin/c5t_d7k6 -run 6 010101010101 010101010101 "$o" 2>/dev/null | grep -E "CORE FOUND|VERIFIED|no core" | head -2
}
echo "=== undecided cases ==="
for c in $CASES; do
  B=${c%:*}; P=${c#*:}; k=$((P/2)); ov=$(printf '01%.0s' $(seq 1 $k))
  d=$ROOT/work/altscan/B${B}_P${P}
  o=$(ls $d/outer_B${B}_P${P}_ov${ov}_cin*.txt 2>/dev/null | head -1)
  [ -n "$o" ] || { echo "B=$B P=$P: no outer file"; continue; }
  cin=$(head -1 $o | awk '{print $5}'); ov2=$ov; cin2=$cin
  [ $((k%2)) = 1 ] && { ov2=$ov$ov; cin2=$cin$cin; }
  t0=$(date +%s)
  r=$(timeout 7000 ./bin/c5t_d7k6 -run $B $ov2 $cin2 $o 2>&1 | grep -vE '^  s0=')
  t1=$(date +%s)
  st=undecided; echo "$r" | grep -q "VERIFIED)" && st=FOUND
  [ "$st" != FOUND ] && [ $(echo "$r" | grep -c "no core of ANY length") -ge 2 ] && st=none
  echo "B=$B P=$P cin=$cin -> $st  ($((t1-t0))s)  $(echo "$r" | grep -oE 'stored=[0-9]+ dropped=[0-9]+ depth=[0-9]+ *[=>A-Za-z ]*' | tr '\n' '|')"
  [ $st = FOUND ] && { echo "$r" > $d/core5t_$cin.txt; echo "*** FOUND B=$B P=$P cin=$cin"; echo "$r" | grep -A1 "FULL NUMBER" | head -2; }
done
