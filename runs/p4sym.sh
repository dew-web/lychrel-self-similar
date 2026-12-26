# 周期4・0101 の信号ごとの記号的逆向き閉包（explore/p4sym.py）。各行は並列に走らせる
cd explore
python3 p4sym_drive.py 1100 4 0 1 2 > ../work/p4sym/s1100_r012.txt 2>&1 &
python3 p4sym_drive.py 0011 4 0 1 2 > ../work/p4sym/s0011_r012.txt 2>&1 &
python3 p4sym_drive.py 0101 2 1     > ../work/p4sym/s0101_odd.txt 2>&1 &
python3 p4sym_drive.py 1010 2 1     > ../work/p4sym/s1010_odd.txt 2>&1 &
python3 p4sym_drive.py 1100 128 107 115 > ../work/p4sym/s1100_sanity.txt 2>&1 &
wait
