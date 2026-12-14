// carrysum.c — 倍数判定（B-1 と B+1）が見ている量で、逆順加算の繰り上がりを追う。
//
// 数字の和 S(x) と交互和 A(x) = Σ (-1)^i a_i（a_0 が一の位）について、F(x) = x + rev(x) のとき厳密に
//   S(F x) = 2 S(x) - (B-1) C          C = そのステップの繰り上がりの回数
//   A(F x) = A(x) + A(rev x) - (B+1) K   K = Σ_i (-1)^i c_{i+1}（位置の偶奇で符号をつけた繰り上がりの数）
//   A(rev x) = (-1)^(D-1) A(x)
// が成り立つ。C と K を数字の和・交互和から求め、繰り上がりを直接数えた値と一致することも確かめる。
// 次のステップで繰り上がりのない回文（型A）になるには C = 0（したがって K = 0）が必要。
//
// usage: carrysum B start steps [burn=2000]     start: "196"（10進のみ）か "rand:桁数:シード"
// 出力: C/(D/2) と K/sqrt(D/2) の平均・標準偏差、桁が増えた直後（O）と増えなかった直後（N）で分けた値、
//       1つ前のステップとの相関、C/(D/2) の最小値、C を正規分布とみなしたとき C = 0 が何標準偏差離れているか。
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "window.h"

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: carrysum B start steps [burn]\n"); return 2; }
    int B = atoi(argv[1]); const char *start = argv[2]; long steps = atol(argv[3]); long burn = argc > 4 ? atol(argv[4]) : 2000;
    long d0; uint64_t seed = 1;
    if (!strncmp(start, "rand:", 5)) { d0 = atol(start + 5); const char *q = strchr(start + 5, ':'); if (q) seed = strtoull(q + 1, 0, 10); }
    else d0 = (long)strlen(start);
    uint8_t *a = calloc(d0 + burn + steps + 16, 1); long D = d0;
    rng_state = seed * 0x9E3779B97F4A7C15ull + 5;
    if (!strncmp(start, "rand:", 5)) { for (long i = 0; i < d0; i++) a[i] = (uint8_t)(rng64() % B); if (!a[d0 - 1]) a[d0 - 1] = 1; }
    else for (long i = 0; i < d0; i++) a[i] = (uint8_t)(start[d0 - 1 - i] - '0');
    long mism = 0; double n[2] = {0}, sc[2] = {0}, sc2[2] = {0}, sk[2] = {0}, sk2[2] = {0};
    double prevc = NAN, cc = 0, ncc = 0, sxc = 0, sxc2 = 0, minc = 1e9, minz = 1e9; int prevO = 1; long kzero = 0;
    for (long t = 0; t < burn + steps; t++) {
        long S = 0, A = 0;
        for (long i = 0; i < D; i++) { S += a[i]; A += (i & 1) ? -a[i] : a[i]; }
        long Arev = (D & 1) ? A : -A;
        long Dold = D;
        long h = D / 2;
        for (long i = 0; i < h; i++) { uint8_t s = (uint8_t)(a[i] + a[D - 1 - i]); a[i] = s; a[D - 1 - i] = s; }
        if (D & 1) a[h] = (uint8_t)(2 * a[h]);
        int c = 0; long Cdir = 0, Kdir = 0;
        for (long i = 0; i < D; i++) { int v = a[i] + c; c = v >= B; a[i] = (uint8_t)(v - (c ? B : 0)); if (c) { Cdir++; Kdir += (i & 1) ? -1 : 1; } }
        if (c) a[D++] = 1;
        long S2 = 0, A2 = 0;
        for (long i = 0; i < D; i++) { S2 += a[i]; A2 += (i & 1) ? -a[i] : a[i]; }
        long C = (2 * S - S2) / (B - 1), K = (A + Arev - A2) / (B + 1);
        if (C * (B - 1) != 2 * S - S2 || K * (B + 1) != A + Arev - A2 || C != Cdir || K != Kdir) mism++;
        if (t >= burn) {
            double half = Dold / 2.0, x = C / half, y = K / sqrt(half);
            int st = prevO;
            n[st]++; sc[st] += x; sc2[st] += x * x; sk[st] += y; sk2[st] += y * y;
            if (!isnan(prevc)) { cc += x * prevc; ncc++; }
            sxc += x; sxc2 += x * x; prevc = x;
            if (x < minc) minc = x;
            if (K == 0) kzero++;
        }
        prevO = c;
    }
    double N = n[0] + n[1], mu = sxc / N, sd = sqrt(sxc2 / N - mu * mu);
    printf("# carrysum: base %d, start %s, %ld steps after %ld, final %ld digits; identity mismatches = %ld\n", B, start, steps, burn, D, mism);
    printf("C/(D/2) (carries per digit pair): mean %.4f sd %.4f  lag-1 corr %.3f  min %.4f\n", mu, sd, (cc / ncc - mu * mu) / (sd * sd), minc);
    for (int st = 1; st >= 0; st--) {
        double m = sc[st] / n[st], s = sqrt(sc2[st] / n[st] - m * m), mk = sk[st] / n[st], skd = sqrt(sk2[st] / n[st] - mk * mk);
        printf("  after %s (%4.1f%%): C/(D/2) mean %.4f sd %.4f | K/sqrt(D/2) mean %+.4f sd %.4f\n", st ? "O" : "N", 100 * n[st] / N, m, s, mk, skd);
    }
    printf("steps with K = 0: %.4f\n", kzero / N);
    (void)minz;
    return 0;
}
