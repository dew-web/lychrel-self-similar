// shiftcheck.c — 2^b 進法の λ の跳ね上がりの仕組みを確かめる。
// 仮説: 回文に近い数では逆順加算はほぼ2倍なので、桁が増えないステップ（N）が b 回続くと、数は ×2^b = ×B、
//       つまり「1桁ずらしただけ」になり、数字の並びが残る。
// 一様乱数の D 桁の数から逆順加算を回し、桁が増えたステップ（O）のたびに、その前に N が n 回続いていたなら、
// 今の数の数字と「n+1〜n+3 ステップ前の数を s 桁ずらしたもの」が一致する割合を測る（s = 0, 1, 2 と前の数の選び方で最大）。
// 真ん中の半分の桁だけを比べる。無関係なら一致率は 1/B。
// usage: shiftcheck B D samples steps seed
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "window.h"

#define H 12
#define NM 10

int main(int argc, char **argv) {
    int B = atoi(argv[1]), D0 = atoi(argv[2]), NS = atoi(argv[3]), K = atoi(argv[4]);
    rng_state = strtoull(argv[5], 0, 10) * 0x9E3779B97F4A7C15ull + 11;
    int DM = D0 + K + 4;
    uint8_t *hist[H]; int len[H];
    for (int i = 0; i < H; i++) hist[i] = malloc(DM);
    uint8_t *x = malloc(DM), *t = malloc(DM);
    double agree[NM + 1] = {0}, cnt[NM + 1] = {0};
    for (int smp = 0; smp < NS; smp++) {
        int D = D0;
        for (int i = 0; i < D; i++) x[i] = (uint8_t)(rng64() % B);
        if (!x[D - 1]) x[D - 1] = 1;
        int since = -1;
        for (int k = 0; k < K; k++) {
            memcpy(hist[k % H], x, D); len[k % H] = D;              // ステップ k の前の数
            int c = 0;
            for (int i = 0; i < D; i++) t[i] = (uint8_t)(x[i] + x[D - 1 - i]);
            for (int i = 0; i < D; i++) { int v = t[i] + c; c = v >= B; x[i] = (uint8_t)(v - (c ? B : 0)); }
            if (c) x[D++] = 1;
            if (c) {
                if (since >= 0 && since <= NM && k >= 20 && since + 1 < H) {
                    int n = since;
                    double best = 0;
                    for (int back = n; back <= n + 2 && back < H - 1 && k - back >= 0; back++)
                    for (int sh = 0; sh <= 2; sh++) {
                        uint8_t *y = hist[(k - back) % H]; int Dy = len[(k - back) % H];   // back+1 ステップ前の数
                        long same = 0, tot = 0;
                        for (int i = D / 4; i < 3 * D / 4; i++) { int j = i - sh; if (j < 0 || j >= Dy) continue; same += x[i] == y[j]; tot++; }
                        if (tot && (double)same / tot > best) best = (double)same / tot;
                    }
                    agree[n] += best; cnt[n]++;
                }
                since = 0;
            } else if (since >= 0) since++;
        }
    }
    printf("B=%d chance=%.3f | best digit agreement with a number n+1..n+3 steps earlier, shifted by 0..2:", B, 1.0 / B);
    for (int n = 0; n <= 8; n++) if (cnt[n] > 0) printf(" n%d:%.3f(%.0f)", n, agree[n] / cnt[n], cnt[n]);
    printf("\n");
    return 0;
}
