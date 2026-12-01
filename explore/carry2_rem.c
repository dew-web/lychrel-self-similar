// carry2_rem.c — 外側2対の窓で、桁あふれのときに外側の対に残るあまり a = (s0 + c) - B の分布と、
// a ごとの、次のステップで2番目の対から外側へ繰り上がり c が出る確率を測る。
// 仮説: B = q*2^j + 1 では a が小さく偏り（c が出にくい）、B = q*2^j + 2 では a が大きく偏る（c が出やすい）。
// usage: carry2_rem B steps seed
#include <stdio.h>
#include <stdlib.h>
#include "window.h"
int main(int argc, char **argv) {
    int B = atoi(argv[1]); long steps = atol(argv[2]); rng_state = strtoull(argv[3], 0, 10) * 0x9E3779B97F4A7C15ull + 3;
    uint8_t bot[2] = {3, 5}, top[2] = {1, 2};
    double na[10] = {0}, ca[10] = {0}, n = 0; int lastq = -1;
    for (long t = 0; t < steps + 100000; t++) {
        int s0 = bot[0] + top[0], s1 = bot[1] + top[1], m = (int)(rng64() & 1);
        int c = s1 + m >= B;
        if (t >= 100000 && lastq >= 0) { ca[lastq] += c; }
        lastq = -1;
        int o = wstep(B, 2, bot, top, m, 0);
        if (o && t >= 100000) { int a = s0 + c - B; int q = (10 * a) / B; if (q > 9) q = 9; na[q]++; n++; lastq = q; }
    }
    printf("B=%3d  a/B deciles at overflow (share / P(next c=1)):", B);
    for (int q = 0; q < 10; q++) printf(" %.2f/%.2f", na[q] / n, na[q] ? ca[q] / na[q] : 0);
    printf("\n");
    return 0;
}
