// carry2_mod.c — 外側2対の窓で、桁あふれの直後の状態を B-1 を法として調べる。
// 仮説: 桁あふれをまたいでも、外側2対の和 (s0 + s1) を B-1 で割ったあまりはほぼ2倍されるだけなので、
// B-1 が 2 で何回も割れる基数ではあまりが偏り、桁あふれ直後の繰り上がり c が偏る。
// 出力: 桁あふれ直後の w = (s0 + s1) mod (B-1) について、w が 2^j で割れる割合（j = 1..4）と、
//       w の偶奇ごとの、次のステップで c = 1 になる確率。
// usage: carry2_mod B steps seed
#include <stdio.h>
#include <stdlib.h>
#include "window.h"

int main(int argc, char **argv) {
    int B = atoi(argv[1]); long steps = atol(argv[2]); rng_state = strtoull(argv[3], 0, 10) * 0x9E3779B97F4A7C15ull + 7;
    uint8_t bot[2] = {3, 5}, top[2] = {1, 2};
    double nafter = 0, div[5] = {0}, npar[2] = {0}, cpar[2] = {0};
    int afterO = 0, wprev = 0;
    for (long t = 0; t < steps + 100000; t++) {
        int s0 = bot[0] + top[0], s1 = bot[1] + top[1], m = (int)(rng64() & 1);
        int c = s1 + m >= B;
        if (t >= 100000 && afterO) {
            int w = (s0 + s1) % (B - 1);
            nafter++;
            for (int j = 1; j <= 4; j++) if (w % (1 << j) == 0) div[j]++;
            npar[w & 1]++; cpar[w & 1] += c;
            (void)wprev;
        }
        afterO = wstep(B, 2, bot, top, m, 0);
    }
    printf("B=%3d  B-1 divisible by 2^%d | right after O: share of w=(s0+s1) mod (B-1) divisible by 2,4,8,16:", B,
           __builtin_ctz(B - 1));
    for (int j = 1; j <= 4; j++) printf(" %.3f", div[j] / nafter);
    printf("  (uniform: %.3f %.3f %.3f %.3f) | P(c=1 | w even)=%.3f  P(c=1 | w odd)=%.3f  share w even=%.3f\n",
           (double)((B - 2) / 2 + 1) / (B - 1), (double)((B - 2) / 4 + 1) / (B - 1), (double)((B - 2) / 8 + 1) / (B - 1), (double)((B - 2) / 16 + 1) / (B - 1),
           cpar[0] / npar[0], cpar[1] / npar[1], npar[0] / nafter);
    return 0;
}
