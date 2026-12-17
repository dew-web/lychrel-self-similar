# altscan で中心が未決だった件を、8スレッド・上限 2^28・各2時間で解き直す
ROOT=$(pwd)
gcc -O2 -fopenmp -DDB=6 -DKW=6 -o bin/coreauto5t_d6k6 src/coreauto5t.c && gcc -O2 -fopenmp -DDB=7 -DKW=6 -o bin/coreauto5t_d7k6 src/coreauto5t.c && gcc -O2 -fopenmp -DDB=8 -DKW=6 -o bin/coreauto5t_d8k6 src/coreauto5t.c || exit 1
export OMP_NUM_THREADS=8 CORE_CAP_LOG=28
grep -h -- "-> undecided" work/altscan/log_B*.txt | while read Bf Pf ovf cinf rest; do
  B=${Bf#B=}; P=${Pf#P=}; ov=${ovf#ov=}; cin=${cinf#cin=}
  [ $B -le ${BMAX:-64} ] && [ $B -ge ${BMIN:-0} ] || continue
  d=$ROOT/work/altscan/B${B}_P${P}; o=$d/outer_B${B}_P${P}_ov${ov}_cin${cin}.txt
  k=$((P / 2)); ov2=$ov; cin2=$cin; [ $((k % 2)) = 1 ] && { ov2=$ov$ov; cin2=$cin$cin; }
  bin=$ROOT/bin/coreauto5t_d8k6; [ $B -le 63 ] && bin=$ROOT/bin/coreauto5t_d7k6; [ $B -le 31 ] && bin=$ROOT/bin/coreauto5t_d6k6
  r=$(timeout 7200 $bin -run $B $ov2 $cin2 $o 2>&1 | grep -v '^  s0=')
  st=undecided; echo "$r" | grep -q "VERIFIED)" && st=FOUND; [ $(echo "$r" | grep -c "no core of ANY length") -ge 2 ] && st=none
  echo "B=$B P=$P cin=$cin -> $st  $(echo "$r" | grep -o 'stored=[0-9]* dropped=[0-9]* depth=[0-9]*  [=>A-Za-z ]*' | tr '\n' '|')"
  [ $st = FOUND ] && { echo "$r" > $d/core_$cin.txt; echo "*** FOUND B=$B P=$P cin=$cin"; }
done
