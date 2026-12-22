# 周期4（桁あふれ 0101）の「端解の有無」だけを広い基数で調べる（中心は見ない）。outauto3 は検証問題と無関係。
# usage: env LO=601 HI=900 NP=16 bash runs/p4outer.sh
ROOT=$(pwd); mkdir -p bin work/p4outer
gcc -O3 -march=native -o bin/outauto3_p4 src/outauto3.c || exit 1
one() { B=$1; r=$(timeout 3600 $ROOT/bin/outauto3_p4 A $B 0101 2>/dev/null | grep -oE 'single pattern: [a-zA-Z ]+'); echo "$B $r"; }
export -f one; export ROOT
seq ${LO:-601} ${HI:-900} | xargs -P ${NP:-16} -I{} bash -c 'one {}' | sort -n
