# 交互の桁あふれ (01)^k の端文字列の有無を、B ≡ 4 (mod 6) のすべての基数で調べる（outauto3、前向きの判定）
gcc -O2 -o bin/outauto3 src/outauto3.c || exit 1
mkdir -p work/altmod6; cd work/altmod6
one() { B=$1; ov=$2; r=$(timeout 3000 ../../bin/outauto3 -cap 26 A $B $ov 2>/dev/null | grep -oE 'single pattern: [A-Za-z ]+|terminal cin=[01]+' | tr '\n' ' '); echo "$B $ov $r"; }
export -f one
{ for B in $(seq 4 6 400); do echo "$B 010101"; done
  for B in $(seq 4 6 250); do echo "$B 01010101"; done
  for B in $(seq 4 6 160); do echo "$B 0101010101"; done
  for B in $(seq 4 6 100); do echo "$B 010101010101"; done; } | xargs -P 16 -L 1 bash -c 'one $0 $1' | sort -k2,2 -k1,1n > altmod6.txt
grep -c . altmod6.txt; grep -v "no outer solution" altmod6.txt | head -40
