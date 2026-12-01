cd work/pair2
BASES="9 17 33 65 129 10 18 34 66 130 11 19 35 67 131 8 16 32 64 128 12 13 14 15 20 21 23 24 25 27 28 30 37 45 49 50 60 75 81 97 98 100 113 120 150 194 200 250"
for md in 0 1 2; do for B in $BASES; do echo "../../bin/pair2 $md $B > p${md}_B$B.txt"; done; done | xargs -P 16 -I{} sh -c "{}"
cat p*_B*.txt > all.txt
