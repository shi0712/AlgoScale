#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;
static constexpr int PRIMITIVE_ROOT = 3;
static constexpr int THRESHOLD = 64;

class FastScanner {
    static constexpr int BUFSIZE = 1 << 20;
    char buffer[BUFSIZE];
    int pos = 0, len = 0;

    inline char getChar() {
        if (pos >= len) {
            len = (int)fread(buffer, 1, BUFSIZE, stdin);
            pos = 0;
            if (len == 0) return 0;
        }
        return buffer[pos++];
    }

public:
    int nextInt() {
        char c;
        do {
            c = getChar();
        } while (c < '0' || c > '9');
        int x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return x;
    }
};

long long modPow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

// roots[len + j] is the appropriate root of unity for butterfly of size len.
vector<int> roots = {0, 1};

void ensureRoots(int n) {
    if ((int)roots.size() >= n) return;

    int k = __builtin_ctz((int)roots.size());
    roots.resize(n);

    while ((1 << k) < n) {
        int z = (int)modPow(PRIMITIVE_ROOT, (MOD - 1) >> (k + 1));
        int begin = 1 << (k - 1);
        int end = 1 << k;
        for (int i = begin; i < end; ++i) {
            roots[2 * i] = roots[i];
            roots[2 * i + 1] = (long long)roots[i] * z % MOD;
        }
        ++k;
    }
}

void ntt(int* a, int n, bool inverse) {
    ensureRoots(n);

    // Bit-reversal permutation.
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }

    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += 2 * len) {
            for (int j = 0; j < len; ++j) {
                int u = a[i + j];
                int v = (long long)a[i + j + len] * roots[len + j] % MOD;

                int x = u + v;
                if (x >= MOD) x -= MOD;

                int y = u - v;
                if (y < 0) y += MOD;

                a[i + j] = x;
                a[i + j + len] = y;
            }
        }
    }

    if (inverse) {
        reverse(a + 1, a + n);
        int invN = (int)modPow(n, MOD - 2);
        for (int i = 0; i < n; ++i) {
            a[i] = (long long)a[i] * invN % MOD;
        }
    }
}

vector<int> gcoef;
vector<int> Ncoef;
vector<int> rhs;
vector<int> invs;
vector<int> workBuf;
vector<vector<int>> transformedG;

// Computes Ncoef[k] for k in [l, r) using the recurrence
// k * N[k] = sum_{j=1..k} g[j] * N[k-j].
void cdq(int l, int r) {
    int len = r - l;

    if (len <= THRESHOLD) {
        for (int i = l; i < r; ++i) {
            if (i == 0) {
                Ncoef[0] = 1;
            } else {
                Ncoef[i] = (long long)rhs[i] * invs[i] % MOD;
            }

            int cur = Ncoef[i];
            for (int k = i + 1; k < r; ++k) {
                int add = (long long)cur * gcoef[k - i] % MOD;
                int val = rhs[k] + add;
                if (val >= MOD) val -= MOD;
                rhs[k] = val;
            }
        }
        return;
    }

    int mid = (l + r) >> 1;
    cdq(l, mid);

    int lg = __builtin_ctz(len);

    fill(workBuf.begin(), workBuf.begin() + len, 0);
    for (int t = 0; t < len / 2; ++t) {
        workBuf[t] = Ncoef[l + t];
    }

    ntt(workBuf.data(), len, false);

    const vector<int>& b = transformedG[lg];
    for (int i = 0; i < len; ++i) {
        workBuf[i] = (long long)workBuf[i] * b[i] % MOD;
    }

    ntt(workBuf.data(), len, true);

    // Cyclic convolution of size len is sufficient: wrapped terms only
    // affect indices < len/2.
    for (int u = 0; u < len / 2; ++u) {
        int idx = mid + u;
        int val = rhs[idx] + workBuf[len / 2 + u];
        if (val >= MOD) val -= MOD;
        rhs[idx] = val;
    }

    cdq(mid, r);
}

int main() {
    FastScanner fs;

    int n = fs.nextInt();

    vector<int> dList;
    dList.reserve(n);

    int m = 0;
    for (int i = 0; i < n; ++i) {
        int a = fs.nextInt();
        m += a;
        if (a > 0) {
            // The factor is (1 - x^(a+1)) / (1 - x).
            dList.push_back(a + 1);
        }
    }

    int h = m / 2;

    // We need coefficients up to h. Pad to a power of two for CDQ.
    int sizePow = 1;
    while (sizePow < h + 1) sizePow <<= 1;

    int positiveCount = (int)dList.size();

    // Compute g[j] = r - sum_{d | j} count[d] * d.
    vector<int> countD(sizePow, 0);
    for (int d : dList) {
        if (d < sizePow) ++countD[d];
    }

    gcoef.assign(sizePow, 0);
    int rmod = positiveCount % MOD;
    for (int j = 1; j < sizePow; ++j) {
        gcoef[j] = rmod;
    }

    for (int d = 2; d < sizePow; ++d) {
        if (countD[d] == 0) continue;
        int sub = (long long)countD[d] * d % MOD;
        for (int j = d; j < sizePow; j += d) {
            int val = gcoef[j] - sub;
            if (val < 0) val += MOD;
            gcoef[j] = val;
        }
    }

    // Modular inverses of 1 .. sizePow-1.
    invs.assign(sizePow, 0);
    if (sizePow > 1) {
        invs[1] = 1;
        for (int i = 2; i < sizePow; ++i) {
            invs[i] = MOD - (long long)(MOD / i) * invs[MOD % i] % MOD;
        }
    }

    Ncoef.assign(sizePow, 0);
    rhs.assign(sizePow, 0);
    workBuf.assign(sizePow, 0);

    int logN = __builtin_ctz(sizePow);
    transformedG.resize(logN + 1);

    // Precompute NTT of g[1..L-1, 0] for every power-of-two L used by CDQ.
    for (int lg = 1; lg <= logN; ++lg) {
        int L = 1 << lg;
        if (L <= THRESHOLD) continue;

        transformedG[lg].assign(L, 0);
        for (int j = 1; j < L; ++j) {
            transformedG[lg][j] = gcoef[j];
        }
        ntt(transformedG[lg].data(), L, false);
    }

    cdq(0, sizePow);

    // Answer = sum_k f^(m-k,k) * (N_k - N_{k-1}), 0 <= k <= floor(m/2).
    long long ans = 0;
    long long comb = 1;      // C(m, 0)
    long long prevComb = 0;  // C(m, -1)

    for (int k = 0; k <= h; ++k) {
        long long f = comb - prevComb;
        if (f < 0) f += MOD;

        int delta = Ncoef[k];
        if (k > 0) {
            delta -= Ncoef[k - 1];
            if (delta < 0) delta += MOD;
        }

        ans = (ans + f * delta) % MOD;

        if (k < h) {
            long long nextComb = comb * (m - k) % MOD * invs[k + 1] % MOD;
            prevComb = comb;
            comb = nextComb;
        }
    }

    printf("%lld\n", ans);
    return 0;
}
