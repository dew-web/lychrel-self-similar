cd work/reduced
for r in "3 60" "61 100" "101 130" "131 155" "156 175" "176 195" "196 210" "211 222" "223 233" "234 242" "243 249" "250 256"; do set -- $r; echo "../../bin/reduced $1 $2 > red_$1.txt"; done | xargs -P 12 -I{} sh -c "{}"
cat red_*.txt | sort -t= -k2 -n > all.txt
