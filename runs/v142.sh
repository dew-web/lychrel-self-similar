# B=142・周期8・01010101 の端文字列を、窓の直接シミュレーション（outauto3 -w）と定理1・2、独立な逆向き計算で確かめる
gcc -O2 -o bin/outauto3 src/outauto3.c || exit 1
mkdir -p work/v142 && cd work/v142
../../bin/outauto3 -w -cap 27 A 142 01010101 | grep -E 'terminal|single'
python3 ../../explore/signal_laws.py files outer_B142_*.txt
cd ../../explore && python3 -c "
import p2kback
for s in ['11010010','01001011','00101101','10110100']:
    print('backward reach', s, p2kback.reach(s,142,8,cap=3000000), flush=True)
"
