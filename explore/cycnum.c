// cycnum.c — 端の自動機械の閉路（outauto2cyc -cyc -w が書く cyc_*.txt）から実際の数を作り、
// 中心を総当たりして、数全体が自己相似になる（P·L·k ステップで列が k 周期ぶん伸びた同じ形に戻る）ものを探す。
// 数の形: 下位から [端 K 対の下側] [列 L 対の下側]^r [中心] [列の上側]^r [端の上側]（上側は外側が最上位）。
// 中心 = c 対（下側 c 桁と上側 c 桁）と、桁数が奇数なら真ん中の1桁。
// usage: cycnum cycfile r cmax kmax
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int B, P, K, L, WA[64][4096], WB[64][4096];
static int build(int *x, int r, const int *clo, const int *chi, int c, int mid) {
    int D = 0, n = K + L * r;
    for (int i = 0; i < n; i++) x[D++] = i < K ? WB[0][i] : WB[0][K + (i - K) % L];
    for (int i = 0; i < c; i++) x[D++] = clo[i];
    if (mid >= 0) x[D++] = mid;
    for (int i = c - 1; i >= 0; i--) x[D++] = chi[i];
    for (int i = n - 1; i >= 0; i--) x[D++] = i < K ? WA[0][i] : WA[0][K + (i - K) % L];
    return D;
}
static int radd(int *x, int D) {
    static int t[1 << 16]; int c = 0;
    for (int i = 0; i < D; i++) t[i] = x[i] + x[D - 1 - i];
    for (int i = 0; i < D; i++) { int v = t[i] + c; c = v >= B; x[i] = v - (c ? B : 0); }
    if (c) x[D++] = 1;
    return D;
}
static int ispal(const int *x, int D) { for (int i = 0, j = D - 1; i < j; i++, j--) if (x[i] != x[j]) return 0; return 1; }

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: cycnum cycfile r cmax kmax\n"); return 2; }
    FILE *f = fopen(argv[1], "r"); char ovs[64], sl[8];
    if (fscanf(f, "%d %d %d %d %s", &B, &P, &K, &L, ovs) != 5) return 1;
    for (int t = 0; t < P; t++) {
        for (int i = 0; i < K; i++) fscanf(f, "%d", &WA[t][i]); fscanf(f, "%s", sl);
        for (int i = 0; i < L; i++) fscanf(f, "%d", &WA[t][K + i]); fscanf(f, "%s", sl);
        for (int i = 0; i < K; i++) fscanf(f, "%d", &WB[t][i]); fscanf(f, "%s", sl);
        for (int i = 0; i < L; i++) fscanf(f, "%d", &WB[t][K + i]);
    }
    fclose(f);
    int r = atoi(argv[2]), cmax = atoi(argv[3]), kmax = atoi(argv[4]);
    static int x[1 << 16], y[1 << 16]; int clo[16], chi[16]; long tried = 0, found = 0;
    printf("B=%d P=%d K=%d L=%d ov=%s r=%d\n", B, P, K, L, ovs, r);
    for (int c = 0; c <= cmax; c++) for (int par = 0; par <= 1; par++) {
        long tot = 1; for (int i = 0; i < 2 * c + par; i++) tot *= B;
        for (long code = 0; code < tot; code++) {
            long z = code; for (int i = 0; i < c; i++) { clo[i] = z % B; z /= B; chi[i] = z % B; z /= B; }
            int mid = par ? (int)(z % B) : -1;
            int D = build(x, r, clo, chi, c, mid); tried++;
            if (x[D - 1] == 0) continue;
            int bad = 0, steps = 0;
            for (int k = 1; k <= kmax && !bad; k++) {
                for (int s = 0; s < P * L; s++) { D = radd(x, D); steps++; if (ispal(x, D)) { bad = 1; break; } }
                if (bad) break;
                // P·L·k ステップ後に、列が何周期ぶん伸びた形と一致するか
                for (int dr = 1; dr <= 2 * k; dr++) {
                    int Dy = build(y, r + dr, clo, chi, c, mid);
                    if (Dy == D && !memcmp(x, y, sizeof(int) * D)) {
                        found++;
                        printf("FOUND c=%d mid=%d after %d steps: tail +%d periods. center lo:", c, mid, steps, dr);
                        for (int i = 0; i < c; i++) printf(" %d", clo[i]); printf(" hi:"); for (int i = 0; i < c; i++) printf(" %d", chi[i]);
                        int Dz = build(y, r, clo, chi, c, mid); printf("  x0 (%d digits, top first): ", Dz);
                        for (int i = Dz - 1; i >= 0; i--) printf(B <= 10 ? "%d" : "%d.", y[i]); printf("\n");
                        bad = 2; break;
                    }
                }
            }
        }
    }
    printf("tried %ld centers, found %ld\n", tried, found);
    return 0;
}
