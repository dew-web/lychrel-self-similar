# 交互の桁あふれ（周期2: 01、周期4: 0101、周期6: 010101）の端の解を集め、Ψ（列和の写像）で検証・解析する。
# usage: env BMAX=150 BMAX6=100 NP=8 bash runs/sigma_scan.sh
ROOT=$(pwd); OUT=work/sigma; mkdir -p $OUT bin
gcc -O3 -march=native -o bin/outauto3 src/outauto3.c || exit 1
one() {  # $1 = pattern, $2 = base
  pat=$1; B=$2; d=$ROOT/$OUT/P${#pat}/B$B; mkdir -p $d; cd $d; rm -f outer_*.txt
  r=$(timeout 1800 $ROOT/bin/outauto3 -w -cap 26 A $B $pat 2>/dev/null | grep -oE 'single pattern: [A-Za-z ]+')
  echo "P=${#pat} B=$B: $r"
}
export -f one; export ROOT OUT
{ for B in $(seq 2 ${BMAX:-150}); do echo "01 $B"; echo "0101 $B"; done
  for B in $(seq 2 ${BMAX6:-100}); do echo "010101 $B"; done; } |
  xargs -P ${NP:-8} -L 1 bash -c 'one $0 $1' | sort -t= -k2,2n -k3,3n > $OUT/existence.txt
echo "== Psi check of every end string found =="
python3 explore/sigma_dyn.py check $(ls $OUT/P*/B*/outer_*.txt) > $OUT/check.txt
echo "end strings: $(wc -l < $OUT/check.txt), psi failures: $(grep -c 'psi_ok=False' $OUT/check.txt)"
