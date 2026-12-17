// lamhist.c — 一様乱数の数から、桁の増え方の履歴 H（N=増えない, O=増える）どおりに逆順加算した数の
//   「良い対の連なり」の減衰率 λ を、転送行列の最大固有値として厳密に計算する（行列は作らずにべき乗法）。
// 状態（対 i を処理する前）: 段 l=0..k-1 ごとに c_l（下側の繰り上がり、外→内）, h_l（上側が外へ出す繰り上がりの要求）,
//   O の段ではさらに u_l（1つ外側の対の上側の数字）。対 i の列和 s を選び、各段の g_l（内側から上側に入る繰り上がり）を推測する。
//   段 l の列和 σ: 下側 (σ+c) mod B、上側 (σ+g) mod B、[σ+g>=B] == h を要求。
//   次の段の列和: N なら 下側+上側（同じ対）、O なら 下側 + u（1つ外側の対の上側）。最後の段の列和 <= B-1 が「良い対」。
// W モード（環境変数 W=1）: 窓の前後に条件なしの遷移を BURN 対（既定 24）かけて境界の分布を作り、
//   W(j) = (窓の外の重み)ᵀ M^j (窓に入る分布) を j=1..24 で厳密に計算し、relax.c と同じ j=4..16 の当てはめの λ も出す。
// usage: lamhist B H [iters]     例: lamhist 16 ONNNNO
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <omp.h>
int main(int argc, char **argv) {
    int B = atoi(argv[1]); const char *H = argv[2]; int k = strlen(H), iters = argc > 3 ? atoi(argv[3]) : 3000;
    int nO = 0, oidx[32]; for (int l = 0; l < k; l++) { oidx[l] = -1; if (H[l] == 'O') oidx[l] = nO++; }
    long nu = 1; for (int j = 0; j < nO; j++) nu *= B;
    long S = (1L << (2 * k)) * nu;
    double *p = malloc(sizeof(double) * (2 * B - 1));
    for (int s = 0; s < 2 * B - 1; s++) p[s] = (double)(s + 1 < 2 * B - 1 - s ? s + 1 : 2 * B - 1 - s) / ((double)B * B);
    double *v = malloc(sizeof(double) * S), *w = malloc(sizeof(double) * S);
    for (long i = 0; i < S; i++) v[i] = 1.0 / S;
    int nt = omp_get_max_threads(); double **buf = malloc(sizeof(double *) * nt);
    for (int t = 0; t < nt; t++) buf[t] = malloc(sizeof(double) * S);
    double lam = 0, prev = -1;
#define STEP(CONS) do { \
        _Pragma("omp parallel") \
        { \
            int t = omp_get_thread_num(); double *b = buf[t]; memset(b, 0, sizeof(double) * S); \
            _Pragma("omp for schedule(dynamic, 256)") \
            for (long st = 0; st < S; st++) { \
                double x = v[st]; if (x == 0) continue; \
                int c[32], h[32], u[32]; long r = st; \
                for (int l = 0; l < k; l++) { c[l] = r & 1; h[l] = (r >> 1) & 1; r >>= 2; } \
                for (int j = 0; j < nO; j++) { u[j] = r % B; r /= B; } \
                for (int s = 0; s < 2 * B - 1; s++) for (int gm = 0; gm < (1 << k); gm++) { \
                    int sig = s, ok = 1, c2[32], u2[32]; \
                    for (int l = 0; l < k; l++) { \
                        int g = (gm >> l) & 1; \
                        if ((sig + g >= B) != h[l]) { ok = 0; break; } \
                        int lo = (sig + c[l]) % B, up = (sig + g) % B; c2[l] = sig + c[l] >= B; \
                        if (H[l] == 'N') sig = lo + up; else { sig = lo + u[oidx[l]]; u2[oidx[l]] = up; } \
                    } \
                    if (!ok || ((CONS) && sig > B - 1)) continue; \
                    long ns = 0; for (int j = nO - 1; j >= 0; j--) ns = ns * B + u2[j]; \
                    for (int l = k - 1; l >= 0; l--) ns = (ns << 2) | (((gm >> l) & 1) << 1) | c2[l]; \
                    b[ns] += x * p[s]; \
                } \
            } \
            _Pragma("omp for") \
            for (long i = 0; i < S; i++) { double a = 0; for (int q = 0; q < nt; q++) a += buf[q][i]; w[i] = a; } \
        } } while (0)
    if (getenv("W")) {
        int burn = getenv("BURN") ? atoi(getenv("BURN")) : 24; double Wj[25], scale = 0;
        // 窓の内側の重み: 条件なしの遷移の転置を burn 回かけた end = (M0ᵀ)^burn 1（内側の繰り上がりの正しい分布、定数倍を除く）
        double *end = malloc(sizeof(double) * S), *e2 = malloc(sizeof(double) * S), *tmp;
        for (long st = 0; st < S; st++) end[st] = 1;
        for (int b2 = 0; b2 < burn; b2++) {
            #pragma omp parallel for schedule(dynamic, 256)
            for (long st = 0; st < S; st++) {
                int c[32], h[32], u[32]; long r = st; double acc = 0;
                for (int l = 0; l < k; l++) { c[l] = r & 1; h[l] = (r >> 1) & 1; r >>= 2; }
                for (int j = 0; j < nO; j++) { u[j] = r % B; r /= B; }
                for (int s = 0; s < 2 * B - 1; s++) for (int gm = 0; gm < (1 << k); gm++) {
                    int sig = s, ok = 1, c2[32], u2[32];
                    for (int l = 0; l < k; l++) {
                        int g = (gm >> l) & 1;
                        if ((sig + g >= B) != h[l]) { ok = 0; break; }
                        int lo = (sig + c[l]) % B, up = (sig + g) % B; c2[l] = sig + c[l] >= B;
                        if (H[l] == 'N') sig = lo + up; else { sig = lo + u[oidx[l]]; u2[oidx[l]] = up; }
                    }
                    if (!ok) continue;
                    long ns = 0; for (int j = nO - 1; j >= 0; j--) ns = ns * B + u2[j];
                    for (int l = k - 1; l >= 0; l--) ns = (ns << 2) | (((gm >> l) & 1) << 1) | c2[l];
                    acc += p[s] * end[ns];
                }
                e2[st] = acc;
            }
            double nr = 0; for (long i = 0; i < S; i++) nr += e2[i]; for (long i = 0; i < S; i++) end[i] = e2[i] / nr * S;
        }
        for (int j = 1; j <= 24; j++) {
            STEP(1); double tot = 0; for (long i = 0; i < S; i++) { v[i] = w[i]; tot += v[i] * end[i]; }
            double nr = 0; for (long i = 0; i < S; i++) nr += v[i]; for (long i = 0; i < S; i++) v[i] /= nr;
            scale += log(nr); Wj[j] = scale + log(tot / nr);
        }
        double sx = 0, sy = 0, sxx = 0, sxy = 0; int nn = 0;
        for (int j = 4; j <= 16; j++) { sx += j; sy += Wj[j]; sxx += (double)j * j; sxy += j * Wj[j]; nn++; }
        printf("B=%d H=%s states=%ld fitted(j=4..16)=%.6f  ratio24=%.6f  W1=%.4f\n", B, H, S,
               exp((nn * sxy - sx * sy) / (nn * sxx - sx * sx)), exp(Wj[24] - Wj[23]), exp(Wj[1]));
        (void)tmp; return 0;
    }
    for (int it = 0; it < iters; it++) {
        STEP(1);
        double nrm = 0; for (long i = 0; i < S; i++) nrm += w[i];
        lam = nrm; for (long i = 0; i < S; i++) v[i] = w[i] / nrm;
        if (fabs(lam - prev) < 1e-13 && it > 50) break; prev = lam;
    }
    printf("B=%d H=%s states=%ld lambda=%.10f\n", B, H, S, lam);
    return 0;
}
