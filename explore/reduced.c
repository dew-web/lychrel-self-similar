// reduced.c — 桁の増え方の基数依存を説明する「縮約モデル」を厳密に解く。
//
// 1対の窓（外側の列和 s だけ）のモデルに、1点だけ変更を加える:
//   桁が増えないステップ: s -> 2s + c、c は公平なコイン
//   桁が増えるステップ  : s -> (s mod B) + 1、あまり a = s + c - B を覚えておく
//   桁が増えた直後のステップだけ、c は確率 (a + 1/2)/B で 1
//     （2番目の対に移ったあまり a と、2番目の対のもとの数字 b と真ん中のコイン m について、
//       c = [a + b + m >= B]、b は一様と近似）
// 状態 = (s, 直前の桁あふれのあまり a または「コイン」)。定常分布をべき乗法で求める。
// usage: reduced B1 B2      各基数について、縮約モデルと、比較用に1対の窓の式 (B+1)/(3B-2) を出す
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

int main(int argc, char **argv) {
    int B1 = atoi(argv[1]), B2 = atoi(argv[2]);
    for (int B = B1; B <= B2; B++) {
        int S = 2 * B;                 // s = 0..2B-1
        int A = B + 1;                 // 0..B-1 = あまり a、B = コイン
        long N = (long)S * A;
        double *p = calloc(N, sizeof(double)), *q = calloc(N, sizeof(double));
        p[1 * A + B] = 1.0;            // s = 1、コイン
        double rate = 0;
        for (int it = 0; it < 200000; it++) {
            memset(q, 0, N * sizeof(double));
            double r = 0;
            for (int s = 0; s < S; s++) for (int a = 0; a < A; a++) {
                double w = p[(long)s * A + a]; if (w == 0) continue;
                double p1 = a == B ? 0.5 : (a + 0.5) / B;
                for (int c = 0; c <= 1; c++) {
                    double wc = w * (c ? p1 : 1 - p1); if (wc == 0) continue;
                    if (s + c >= B) { int na = s + c - B; if (na > B - 1) na = B - 1; int ns = s % B + 1; q[(long)ns * A + na] += wc; r += wc; }
                    else { int ns = 2 * s + c; q[(long)ns * A + B] += wc; }
                }
            }
            double diff = 0; for (long i = 0; i < N; i++) { double v = 0.5 * p[i] + 0.5 * q[i]; diff += fabs(v - p[i]); p[i] = v; }
            rate = r;
            if (diff < 1e-13) break;
        }
        printf("B=%d reduced=%.5f k1formula=%.5f\n", B, rate, (B + 1.0) / (3.0 * B - 2));
        fflush(stdout);
        free(p); free(q);
    }
    return 0;
}
