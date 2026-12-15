#include <bits/stdc++.h>
using namespace std;

static const int MOD = 998244353;
static const int NMAX = 1000;
static const int S = NMAX + 1;

// --- precomputation buffers ---
static int invv[NMAX + 5], factv[NMAX + 5];
static int bufA1[(NMAX + 2) * S], bufA2[(NMAX + 2) * S];
static int bufG1[(NMAX + 2) * S], bufG2[(NMAX + 2) * S];
static int Vk[NMAX + 1], TC[NMAX + 1];
static int cV[(NMAX + 1) * S];       // cV[n*S + k] = surjective valid count len n, k values
static int Wt[(NMAX + 1) * S];       // Wt[j*S + k] = [m^j] C(m,k)
static int coeffP[NMAX + 1];

// fast input
static char ibuf[1 << 20];
static size_t ipos = 0, ilen = 0;
inline char gc() {
    if (ipos >= ilen) {
        ilen = fread(ibuf, 1, sizeof(ibuf), stdin);
        ipos = 0;
        if (ilen == 0) return 0;
    }
    return ibuf[ipos++];
}
inline int readInt() {
    char c = gc();
    while (c < '0' || c > '9') c = gc();
    int x = 0;
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        c = gc();
    }
    return x;
}

int main() {
    // ---------- 1. Precompute surjective valid counts cV[n][k] ----------
    invv[1] = 1;
    for (int i = 2; i <= NMAX + 2; ++i)
        invv[i] = (int)(MOD - (long long)(MOD / i) * invv[MOD % i] % MOD);
    factv[0] = 1;
    for (int i = 1; i <= NMAX + 2; ++i)
        factv[i] = (long long)factv[i - 1] * i % MOD;

    int *prevA = bufA1, *curA = bufA2, *Gbuf = bufG1, *Gnew = bufG2;
    // row k=0: A_{0,j} = 1
    for (int j = 0; j <= NMAX + 1; ++j) prevA[j * S] = 1;

    // G^0_j = x / ((j+1)(1-jx)(1-(j+1)x))
    for (int j = 1; j <= NMAX; ++j) {
        static int f[NMAX + 1];
        f[0] = invv[j + 1];
        for (int m = 1; m <= NMAX; ++m)
            f[m] = (long long)j * f[m - 1] % MOD;
        int prev = 0;
        for (int m = 0; m <= NMAX; ++m) {
            int val = f[m] + prev;
            if (val >= MOD) val -= MOD;
            f[m] = val;
            prev = (long long)val * (j + 1) % MOD;
        }
        int *g = &Gbuf[j * S];
        g[0] = 0;
        for (int m = 1; m <= NMAX; ++m) g[m] = f[m - 1];
    }

    // TC = T_0(x/(1-x)) = 1
    TC[0] = 1;
    for (int n = 1; n <= NMAX; ++n) TC[n] = 0;

    for (int k = 1; k <= NMAX; ++k) {
        int *a1 = &prevA[1 * S];
        for (int n = k; n <= NMAX; ++n) {
            int val = TC[n];
            int ax = a1[n] - (n > 0 ? a1[n - 1] : 0);
            if (ax < 0) ax += MOD;
            val -= ax;
            if (val < 0) val += MOD;
            Vk[n] = val;
            cV[n * S + k] = val;
        }
        if (k == NMAX) break;

        int jmax = NMAX - k;
        int jupd = NMAX - k - 1;
        for (int j = 1; j <= jmax; ++j) {
            int *pj = &prevA[j * S];
            int *pj1 = &prevA[(j + 1) * S];
            int *gj = &Gbuf[j * S];
            int *out = &curA[j * S];
            int cj = j;
            int coefB = MOD - invv[j + 1];
            int Bprev = pj1[k - 1];
            bool doG = (j <= jupd);
            int *gnewj = doG ? &Gnew[j * S] : nullptr;
            int cG = j + k + 1;
            int gprev_old = gj[k];
            int gnew_prev = 0;

            // n = k
            {
                long long val = (long long)Vk[k] - pj[k] + pj1[k] + gj[k] + (long long)coefB * Bprev;
                val %= MOD;
                if (val < 0) val += MOD;
                out[k] = (int)val;
                Bprev = (pj1[k] + (long long)cj * Bprev) % MOD;
            }
            for (int n = k + 1; n <= NMAX; ++n) {
                int goldn = gj[n];
                long long val = (long long)Vk[n] - pj[n] + pj1[n] + goldn + (long long)coefB * Bprev;
                val %= MOD;
                if (val < 0) val += MOD;
                out[n] = (int)val;
                Bprev = (pj1[n] + (long long)cj * Bprev) % MOD;
                if (doG) {
                    long long gv = (long long)k * gprev_old + (long long)cG * gnew_prev;
                    gv %= MOD;
                    gnewj[n] = (int)gv;
                    gnew_prev = (int)gv;
                }
                gprev_old = goldn;
            }
        }

        // update TC to T_k(x/(1-x)) = k*x*TC/(1-(k+1)x)
        {
            int old_prev = TC[k - 1];
            int new_prev = 0;
            for (int n = k; n <= NMAX; ++n) {
                int old_cur = TC[n];
                long long nv = (long long)k * old_prev + (long long)(k + 1) * new_prev;
                nv %= MOD;
                TC[n] = (int)nv;
                old_prev = old_cur;
                new_prev = (int)nv;
            }
            TC[k - 1] = 0;
        }

        swap(prevA, curA);
        swap(Gbuf, Gnew);
    }

    // ---------- 2. Build Wt[j][k] = coefficient of m^j in C(m,k) ----------
    {
        static int pw1[NMAX + 1], pw2[NMAX + 1];
        pw1[0] = 1;
        for (int k = 1; k <= NMAX; ++k) {
            for (int j = 0; j <= k; ++j) {
                long long val = (j > 0 ? pw1[j - 1] : 0);
                val -= (long long)(k - 1) * pw1[j] % MOD;
                val %= MOD;
                if (val < 0) val += MOD;
                val = val * invv[k] % MOD;
                pw2[j] = (int)val;
            }
            for (int j = 0; j <= k; ++j) {
                Wt[j * S + k] = pw2[j];
                pw1[j] = pw2[j];
            }
        }
    }

    // ---------- 3. Read and bucket queries ----------
    int T = readInt();
    vector<int> qm(T), ans(T);
    vector<vector<int>> bucket(NMAX + 1);
    for (int i = 0; i < T; ++i) {
        int n = readInt(), m = readInt();
        qm[i] = m;
        bucket[n].push_back(i);
    }

    // ---------- 4. Answer queries by n groups ----------
    for (int n = 1; n <= NMAX; ++n) {
        auto &vec = bucket[n];
        if (vec.empty()) continue;
        // convert binomial basis cV[n][k] to monomial coefficients of P_n(m)
        coeffP[0] = 0;
        const int *cvn = &cV[n * S];
        for (int j = 1; j <= n; ++j) {
            __int128 sum = 0;
            const int *wtj = &Wt[j * S];
            for (int k = j; k <= n; ++k)
                sum += (long long)cvn[k] * wtj[k];
            coeffP[j] = (int)(sum % MOD);
        }

        int sz = (int)vec.size();
        int pos = 0;
        // batched Horner, 16 independent chains
        while (pos + 16 <= sz) {
            int x[16];
            int rr[16];
            for (int t = 0; t < 16; ++t) {
                int m = qm[vec[pos + t]];
                if (m >= MOD) m -= MOD;
                x[t] = m;
                rr[t] = coeffP[n];
            }
            for (int i = n - 1; i >= 0; --i) {
                int ai = coeffP[i];
                for (int t = 0; t < 16; ++t)
                    rr[t] = (int)(((long long)rr[t] * x[t] + ai) % MOD);
            }
            for (int t = 0; t < 16; ++t) ans[vec[pos + t]] = rr[t];
            pos += 16;
        }
        for (; pos < sz; ++pos) {
            int m = qm[vec[pos]];
            if (m >= MOD) m -= MOD;
            long long res = coeffP[n];
            for (int i = n - 1; i >= 0; --i)
                res = (res * m + coeffP[i]) % MOD;
            ans[vec[pos]] = (int)res;
        }
    }

    // ---------- 5. Output ----------
    {
        string out;
        out.reserve((size_t)T * 11);
        for (int i = 0; i < T; ++i) {
            out += to_string(ans[i]);
            out.push_back('\n');
        }
        fwrite(out.data(), 1, out.size(), stdout);
    }
    return 0;
}
