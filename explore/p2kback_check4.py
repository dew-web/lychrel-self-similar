# p2kback (k=2) と p4back の preds が一致するか（正しさの確認）
import sys, random; sys.path.insert(0,'.')
import p4back, p2kback
for B in (6,9,10,13,16,107):
    for sig in ('1100','0011','0101','1010'):
        term=p4back.terminal(sig,B); seen={term}; st=[term]
        while st:
            C=st.pop(); P1=set(p4back.preds(C,B))
            C2=(C[0],C[1],(C[2],C[3])); P2={(x[0],x[1],x[2][0],x[2][1]) for x in p2kback.preds(C2,B,4)}
            if P1!=P2: print("MISMATCH",B,sig,C); sys.exit()
            for Q in P1:
                if Q not in seen: seen.add(Q); st.append(Q)
print("p2kback(k=2) == p4back on all closure states")
