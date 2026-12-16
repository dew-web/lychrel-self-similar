# coreauto5t（2層同時の深さ優先探索）で、時間切れだった2件を解き直す
gcc -O2 -fopenmp -DDB=4 -DKW=4 -o bin/coreauto5t_d4k4 src/coreauto5t.c && gcc -O2 -fopenmp -DDB=7 -DKW=4 -o bin/coreauto5t_d7k4 src/coreauto5t.c || exit 1
export OMP_NUM_THREADS=8 CORE_CAP_LOG=28
echo "== 5進 周期32（偶奇とも）"
time ./bin/coreauto5t_d4k4 work/wordscan/B5_P2-odd/cyc_B5_P2_ov01_0.txt 16 0 2> work/coretail4/layers5t_B5.txt | cut -c1-250
echo "== 7進 Seal–Brown 型 周期24（桁あふれ奇数個、以前の未決）"
cd work && time ../bin/coreauto5t_d7k4 -run 7 001010110001001010110001 110110010010110110010010 atlasodd/B7_P12/outer_B7_P12_ov001010110001_cin110110010010.txt 2> ../work/coretail4/layers5t_B7sb.txt | cut -c1-250
