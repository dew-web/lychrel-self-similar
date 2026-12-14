# ダイヤル数型（中央に一様な数字の列があり、その数字が B−1 を法とした倍々で巡る型、旧称「型C」）を、基数ごとに全パターンで探す
mkdir -p work/typec && cd work/typec
for B in $(seq 3 40); do
  for d0 in $(seq 1 $((B - 2))); do
    # d0 が倍々で戻るまでの周期 q（mod B−1）。0 や B−1 に落ちるなら飛ばす
    q=0; d=$d0; while :; do d=$(( (2 * d) % (B - 1) )); q=$((q + 1)); [ $d -eq $d0 ] && break; [ $q -gt 40 ] && break; done
    [ $q -gt 40 ] && continue
    for P in $(seq $q $q 16); do
      out=C_B${B}_d${d0}_P${P}.txt
      timeout 900 ../../bin/outauto2 -w -cap 24 C $B $P $d0 > $out 2>&1
      n=$(grep -c "terminal" $out); s=$(grep summary $out | sed 's/.*patterns=/patterns=/' | cut -c1-70)
      [ "$n" -gt 0 ] && echo "B=$B d0=$d0 P=$P: terminals=$n  $s"
    done
  done
done
echo done
