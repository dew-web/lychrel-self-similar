// carry2.c — 外側2対の窓で、2番目の対から最も外側の対へ入る繰り上がり c が、外側の状態とどう相関するかを測る。
//
// 1対の窓では c を独立なコインとみなし、桁の増え方は (B+1)/(3B-2) で基数によらない。
// 2対の窓で基数による違いが出るのは、c がコインでなくなるため。ここでは次を数える:
//   - 前回の桁あふれから何ステップ目か（n = 0, 1, 2, ...）ごとの P(c=1) と P(桁あふれ)
//   - 外側の対の和 s0 を4段階（s0/B の範囲）に分けたときの P(c=1)
// 真ん中から2番目の対へ入る繰り上がり m は確率 1/2 のコイン。
//
// usage: carry2 B steps seed
#include <stdio.h>
#include <stdlib.h>
#include "window.h"

#define NN 8

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: carry2 B steps seed\n"); return 2; }
    int B = atoi(argv[1]); long steps = atol(argv[2]); rng_state = strtoull(argv[3], 0, 10) * 0x9E3779B97F4A7C15ull + 1;
    if (B < 2 || B > 256) return 2;
    uint8_t bot[2] = {(uint8_t)(rng64() % B), (uint8_t)(rng64() % B)}, top[2] = {1, (uint8_t)(rng64() % B)};
    double nph[NN + 1] = {0}, cph[NN + 1] = {0}, oph[NN + 1] = {0}, ns0[4] = {0}, cs0[4] = {0}, nO = 0, nc = 0;
    int n = 0;
    for (long t = 0; t < steps + 100000; t++) {
        int s0 = bot[0] + top[0], s1 = bot[1] + top[1], m = (int)(rng64() & 1);
        int c = s1 + m >= B;
        int o = wstep(B, 2, bot, top, m, 0);
        if (t >= 100000) {
            int g = n < NN ? n : NN;
            nph[g]++; cph[g] += c; oph[g] += o; nO += o; nc += c;
            int q = (4 * s0) / (2 * B - 1); if (q > 3) q = 3;
            ns0[q]++; cs0[q] += c;
        }
        n = o ? 0 : n + 1;
    }
    printf("B=%d rate=%.4f k1formula=%.4f P(c=1)=%.4f\n", B, nO / steps, (B + 1.0) / (3.0 * B - 2), nc / steps);
    printf("  by n (steps since last O): ");
    for (int g = 0; g <= 5; g++) printf(" n%d[share %.3f, P(c) %.3f, P(O) %.3f]", g, nph[g] / steps, cph[g] / nph[g], oph[g] / nph[g]);
    printf("\n  by s0/B quarter of [0,2): ");
    for (int q = 0; q < 4; q++) printf(" q%d[share %.3f, P(c) %.3f]", q, ns0[q] / steps, cs0[q] / ns0[q]);
    printf("\n");
    return 0;
}
