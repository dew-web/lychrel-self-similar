# 交互の桁あふれ (01)^k の記号的な逆向き閉包（explore/p2ksym.py）。B ≡ 4 (mod 6) の類
cd explore; mkdir -p ../work/p2ksym
python3 p2ksym.py 2 4 0 1 2 > ../work/p2ksym/k2_check.txt 2>&1 &
python3 p2ksym.py 3 6 4 > ../work/p2ksym/k3_mod6r4.txt 2>&1 &
python3 p2ksym.py 4 6 4 > ../work/p2ksym/k4_mod6r4.txt 2>&1 &
python3 p2ksym.py 5 6 4 > ../work/p2ksym/k5_mod6r4.txt 2>&1 &
python3 p2ksym.py 6 6 4 > ../work/p2ksym/k6_mod6r4.txt 2>&1 &
wait
