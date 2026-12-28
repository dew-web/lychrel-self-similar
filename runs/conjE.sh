# 予想E: 周期4・0101、B ≡ 2 (mod 12) なら信号 1010 はない、B ≡ 6 (mod 12) なら 0101 はない（記号的な逆向き閉包）
cd explore
python3 p4sym_drive.py 1010 12 2 > ../work/p4sym/conjE_1010_r2.txt 2>&1 &
python3 p4sym_drive.py 0101 12 6 > ../work/p4sym/conjE_0101_r6.txt 2>&1 &
wait
