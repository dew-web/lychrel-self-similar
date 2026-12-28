# 周期2〜8の全桁あふれパターン（偶数個・奇数個）の端文字列の信号を集める。出力: B P ov cin
gcc -O2 -o bin/outauto3 src/outauto3.c || exit 1
mkdir -p work/sigscan; cd work/sigscan
one() { B=$1; P=$2; opt=""; [ "$3" = odd ] && opt=-odd
  ../../bin/outauto3 $opt -cap 22 A $B $P 2>/dev/null | awk -v B=$B -v P=$P '/ov=/{for(i=1;i<=NF;i++) if($i ~ /^ov=/) ov=substr($i,4)} /terminal cin=/{c=$2; sub("cin=","",c); print B, P, ov, c} /CAPACITY/{print B, P, ov, "CAP"}'; }
export -f one
{ for P in 2 3 4 5 6 7 8; do for B in $(seq 3 100); do echo "$B $P even"; [ $((P%2)) = 1 ] || echo "$B $P odd"; done; done; } | \
  xargs -P 16 -L 1 bash -c 'one $0 $1 $2' | sort -u > sig.txt
wc -l sig.txt
