// pair2.c — 外側2対の窓を、2つの列和 (s0, s1) のマルコフ連鎖として厳密に解き、仕掛けを1つずつ消して比べる。
//
// 外側2対の窓は、列和だけで閉じる（近似なし）。真ん中からのコイン m について c = [s1 + m >= B]、e = [s0 >= B]:
//   桁が増えない: s0' = 2 s0 + c,               s1' = (s1 mod B) + ((s1 + m) mod B)
//   桁が増える  : s0' = (s0 mod B) + 1,          s1' = ((s1 + e) mod B) + (s0 + c - B)
// mode:
//   0 = 完全版（2対の窓そのもの）
//   1 = あまりの受け渡しを消す: 桁が増えるとき s1' = ((s1 + e) mod B) + U（U は 0..B-1 の一様乱数）
//   2 = 2番目の対の2倍の桁を消す: 桁が増えないとき s1' = U + V（U, V は一様乱数。外側へ入る c は公平なコインになる）
// usage: pair2 mode B [B ...]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

int main(int argc, char **argv) {
    int mode = atoi(argv[1]);
    for (int ai = 2; ai < argc; ai++) {
        int B = atoi(argv[ai]);
        int S = 2 * B;
        long N = (long)S * S;
        double *p = calloc(N, sizeof(double)), *q = calloc(N, sizeof(double));
        double *uni = calloc(S, sizeof(double));            // 一様乱数 U の分布（mode 1）と U+V の分布（mode 2）
        for (int u = 0; u < B; u++) for (int v = 0; v < B; v++) uni[u + v] += 1.0 / ((double)B * B);   // U+V の分布
        p[1 * S + 1] = 1.0;
        double rate = 0;
        for (int it = 0; it < 300000; it++) {
            memset(q, 0, N * sizeof(double));
            double r = 0;
            for (int s0 = 0; s0 < S; s0++) for (int s1 = 0; s1 < S; s1++) {
                double w = p[(long)s0 * S + s1]; if (w == 0) continue;
                for (int m = 0; m <= 1; m++) {
                    double wm = 0.5 * w;
                    int c = s1 + m >= B;
                    if (s0 + c >= B) {
                        int e = s0 >= B, a = s0 + c - B, n0 = s0 % B + 1;
                        r += wm;
                        if (mode == 1) { double wu = wm / B; for (int u = 0; u < B; u++) q[(long)n0 * S + (s1 + e) % B + u] += wu; }
                        else { int n1 = (s1 + e) % B + a; q[(long)n0 * S + n1] += wm; }
                    } else {
                        int n0 = 2 * s0 + c;
                        if (mode == 2) { for (int k = 0; k <= 2 * B - 2; k++) q[(long)n0 * S + k] += wm * uni[k]; }
                        else { int n1 = s1 % B + (s1 + m) % B; q[(long)n0 * S + n1] += wm; }
                    }
                }
            }
            double diff = 0; for (long i = 0; i < N; i++) { double v = 0.5 * p[i] + 0.5 * q[i]; diff += fabs(v - p[i]); p[i] = v; }
            rate = r;
            if (diff < 1e-12) break;
        }
        printf("B=%d mode=%d rate=%.5f\n", B, mode, rate);
        fflush(stdout);
        free(p); free(q); free(uni);
    }
    return 0;
}
