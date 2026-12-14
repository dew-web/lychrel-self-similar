// orbitmine.c — 実際の軌道から、自己相似な形を機械的に拾う（自動機械で組み立てる方法とは逆向きの探し方）。
//
// 各基数 B で、種 seed = lo..hi（B 進に直したもの）から逆順加算を回す。毎ステップ、数字の並びを
// 「短い語（長さ 1〜4）が何回もくり返す部分」＝長い列 と、それ以外の数字に分け、
// 長い列の長さを伏せた「形」のハッシュを取る。同じ形が P ステップごとに4回続き、桁数が等差で増えていれば、
// 自己相似な族の候補として報告する（回文になった種は捨てる）。
// 報告には、長い列の語の一覧を付ける。0 と B−1 の2本だけなら Seal–Brown 型、ほかは新しい型の候補。
//
// さらに、同じ形が「間隔がだんだん伸びながら」4回以上戻ってくる軌道も [SCALING?] として報告する
// （周期が m とともに伸びる族。一定周期の自動機械では見つからない型）。
// lo < 0 のときは「形のある種」を hi 個ためす（乱数の種は -lo）。種の形は次の2つを交互に使う:
//   (a) 両端が乱数（各 2〜10 桁）で、中央に乱数の数字 d（1〜B−2）の一様な列 80 桁
//   (b) 両端が乱数で、ω^40 · 乱数の中心（1〜6 桁）· 0^40（Seal–Brown 型の形）
// steps に負の数を与えると、代わりに (c) 乱数の語 w（長さ 1〜6）を 120 桁ぶんくり返しただけの数を使う
//   （端は逆順加算の桁あふれから自然にできる）
// usage: orbitmine B lo hi steps
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define MAXD 20000
#define HIST 1024
static int B;
static uint8_t x[MAXD], y[MAXD];

// 位置 i から始まる、長さ w の語のくり返しの回数
static int reps(const uint8_t *a, int D, int i, int w) {
    if (i + w > D) return 0;
    int k = 1;
    while (i + (k + 1) * w <= D && !memcmp(a + i, a + i + k * w, w)) k++;
    return k;
}
// 形のハッシュと、長い列の情報。words に長い列の語を（最初の maxw 個まで）書く
static uint64_t shape(const uint8_t *a, int D, int *nlong, char *words, int wsz) {
    uint64_t h = 1469598103934665603ull; int i = 0; *nlong = 0; int wl = 0; if (wsz) words[0] = 0;
    while (i < D) {
        int bw = 0, bk = 0;
        for (int w = 1; w <= 4; w++) {
            int k = reps(a, D, i, w);
            if (k >= 3 && k * w >= 12 && (!bw || k * w > bk * bw)) { bw = w; bk = k; }
        }
        if (bw) {
            // 語が別の短い語のくり返しなら（例: 0101 = (01)^2）短い方を使う
            for (int w = 1; w < bw; w++) if (bw % w == 0 && reps(a, i + bw, i, w) * w >= bw) { bk = bk * bw / w; bw = w; break; }
            int len = bk * bw;
            h = (h ^ (0x9000 + bw)) * 1099511628211ull;
            for (int j = 0; j < bw; j++) h = (h ^ (0xA000 + a[i + j])) * 1099511628211ull;
            (*nlong)++;
            if (wl < wsz - 16) { wl += snprintf(words + wl, wsz - wl, "%s(", wl ? " " : ""); for (int j = 0; j < bw; j++) wl += snprintf(words + wl, wsz - wl, B > 10 ? "%d." : "%d", a[i + j]); wl += snprintf(words + wl, wsz - wl, ")"); }
            i += len;
        } else { h = (h ^ a[i]) * 1099511628211ull; i++; }
    }
    return h;
}

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: orbitmine B lo hi steps\n"); return 2; }
    B = atoi(argv[1]); long lo = atol(argv[2]), hi = atol(argv[3]); int steps = atoi(argv[4]), periodic = 0;
    if (steps < 0) { periodic = 1; steps = -steps; }
    static uint64_t H[HIST]; static int DH[HIST], NL[HIST];
    long npal = 0, nlong = 0, nfound = 0;
    #define SH 65536
    static uint64_t SK[SH]; static int ST[SH][6], SN[SH];
    uint64_t rng = (uint64_t)(lo < 0 ? -lo : 1) * 0x9E3779B97F4A7C15ull + 7;
    #define RND(n) ((int)((rng = rng * 6364136223846793005ull + 1442695040888963407ull) >> 33) % (n))
    long s0 = lo < 0 ? 1 : lo, s1 = hi;
    for (long s = s0; s <= s1; s++) {
        int D = 0;
        if (lo >= 0) { long v = s; while (v) { x[D++] = v % B; v /= B; } }
        else {
            if (periodic) {
                int w = 1 + RND(6), wd[6]; for (int i = 0; i < w; i++) wd[i] = RND(B);
                for (int i = 0; i < 120; i++) x[D++] = wd[i % w];
                if (!x[D - 1]) x[D - 1] = 1;
                goto seeded;
            }
            int e1 = 2 + RND(9), e2 = 2 + RND(9);
            for (int i = 0; i < e1; i++) x[D++] = RND(B);
            if (s % 2) { int d = 1 + RND(B - 2); for (int i = 0; i < 80; i++) x[D++] = d; }
            else { int c = 1 + RND(6); for (int i = 0; i < 40; i++) x[D++] = 0; for (int i = 0; i < c; i++) x[D++] = RND(B); for (int i = 0; i < 40; i++) x[D++] = B - 1; }
            for (int i = 0; i < e2; i++) x[D++] = RND(B);
            if (!x[D - 1]) x[D - 1] = 1;
        }
        seeded:
        if (!D) continue;
        int found = 0, pal = 0, scal = 0;
        memset(SK, 0, sizeof SK); memset(SN, 0, sizeof SN);
        for (int t = 0; t < steps && D < MAXD - 2; t++) {
            // 逆順加算
            int c = 0;
            for (int i = 0; i < D; i++) { int u = x[i] + x[D - 1 - i] + c; c = u >= B; y[i] = u - (c ? B : 0); }
            if (c) y[D++] = 1;
            memcpy(x, y, D);
            int ispal = 1; for (int i = 0, j = D - 1; i < j; i++, j--) if (x[i] != x[j]) { ispal = 0; break; }
            if (ispal) { pal = 1; break; }
            if (t < 100) continue;
            int nl; char words[256];
            uint64_t h = shape(x, D, &nl, words, 0);
            H[t % HIST] = h; DH[t % HIST] = D; NL[t % HIST] = nl;
            if (nl > 0 && !scal) {
                uint64_t k = h | 1; uint32_t q = (uint32_t)(k >> 20) & (SH - 1);
                while (SK[q] && SK[q] != k) q = (q + 1) & (SH - 1);
                if (!SK[q]) SK[q] = k;
                if (SN[q] < 6) ST[q][SN[q]++] = t; else { memmove(ST[q], ST[q] + 1, 5 * sizeof(int)); ST[q][5] = t; }
                if (SN[q] >= 5) {
                    int g1 = ST[q][SN[q] - 4] - ST[q][SN[q] - 5], g2 = ST[q][SN[q] - 3] - ST[q][SN[q] - 4], g3 = ST[q][SN[q] - 2] - ST[q][SN[q] - 3], g4 = ST[q][SN[q] - 1] - ST[q][SN[q] - 2];
                    if (g1 > 1 && g1 < g2 && g2 < g3 && g3 < g4) {
                        char wd[256]; int nl2; shape(x, D, &nl2, wd, sizeof wd);
                        printf("B=%d seed=%ld step=%d gaps=%d,%d,%d,%d digits=%d long-runs=%d words=%s [SCALING?]\n", B, s, t, g1, g2, g3, g4, D, nl2, wd);
                        fflush(stdout); scal = 1;
                    }
                }
            }
            if (nl == 0 || t < 100 + 4 * 200) continue;
            for (int P = 1; P <= 200; P++) {
                int ok = 1, inc = -1;
                for (int r = 1; r <= 4 && ok; r++) {
                    int a = (t - (r - 1) * P) % HIST, b = (t - r * P) % HIST;
                    if (H[a] != h || H[b] != h) ok = 0;
                    int d = DH[a] - DH[b];
                    if (d <= 0 || (inc >= 0 && d != inc)) ok = 0; inc = d;
                }
                if (ok) {
                    shape(x, D, &nl, words, sizeof words);
                    // 0 と B−1 の2本だけなら Seal–Brown 型
                    char sb1[32], sb2[32]; snprintf(sb1, sizeof sb1, "(0) (%d%s)", B - 1, B > 10 ? "." : ""); snprintf(sb2, sizeof sb2, "(%d%s) (0)", B - 1, B > 10 ? "." : "");
                    int known = !strcmp(words, sb1) || !strcmp(words, sb2);
                    printf("B=%d seed=%ld step=%d P=%d growth=%d digits=%d long-runs=%d words=%s %s\n", B, s, t, P, inc, D, nl, words, known ? "[Seal-Brown]" : "[NEW KIND?]");
                    fflush(stdout); found = 1; nfound++; break;
                }
            }
            if (found) break;
        }
        if (pal) npal++; else if (!found) nlong++;
    }
    fprintf(stderr, "B=%d seeds %ld..%ld: palindrome %ld, self-similar %ld, undecided %ld\n", B, lo, hi, npal, nfound, nlong);
    return 0;
}
