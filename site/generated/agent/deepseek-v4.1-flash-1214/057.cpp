#include <bits/stdc++.h>
using namespace std;

static const int MOD = 998244353;
static const int MAXN = 1000000 + 5;

static int fact[MAXN], invfact[MAXN];
static int *gfact = fact, *ginvfact = invfact;
static int R;
static long long invfactR;

static inline int comb(int m) {
    if (m < R) return 0;
    return (int)((long long)gfact[m] * invfactR % MOD * ginvfact[m - R] % MOD);
}

static long long modpow(long long a, long long e) {
    long long r = 1;
    while (e) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

// Fast input
static char buf[1 << 20];
static size_t bufLen = 0, bufPos = 0;

static inline char nextChar() {
    if (bufPos >= bufLen) {
        bufLen = fread(buf, 1, sizeof(buf), stdin);
        bufPos = 0;
        if (bufLen == 0) return 0;
    }
    return buf[bufPos++];
}

static inline int readInt() {
    char c;
    do { c = nextChar(); } while (c && (c < '0' || c > '9'));
    int x = 0;
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        c = nextChar();
    }
    return x;
}

int main() {
    // Precompute factorials up to 1e6
    fact[0] = 1;
    for (int i = 1; i < MAXN; ++i) fact[i] = (long long)fact[i - 1] * i % MOD;
    invfact[MAXN - 1] = (int)modpow(fact[MAXN - 1], MOD - 2);
    for (int i = MAXN - 1; i > 0; --i) invfact[i - 1] = (long long)invfact[i] * i % MOD;

    int t = readInt();

    vector<int> par, cnt, start, childList, h, offDown, downFlat, B, st;

    string out;
    out.reserve(1 << 20);

    while (t--) {
        int n = readInt();
        int k = readInt();

        if (k == 1) {
            // read parents
            for (int i = 2; i <= n; ++i) readInt();
            out += to_string(n % MOD);
            out += '\n';
            continue;
        }
        if (k == 2) {
            for (int i = 2; i <= n; ++i) readInt();
            out += to_string((long long)n * (n - 1) % MOD);
            out += '\n';
            continue;
        }

        R = k - 1;
        invfactR = invfact[R];

        par.assign(n + 1, 0);
        cnt.assign(n + 2, 0);
        for (int i = 2; i <= n; ++i) {
            int p = readInt();
            par[i] = p;
            cnt[p]++;
        }

        // Build children CSR
        start.assign(n + 2, 0);
        int acc = 0;
        for (int i = 1; i <= n; ++i) {
            start[i] = acc;
            acc += cnt[i];
        }
        start[n + 1] = acc;
        childList.assign(acc, 0);
        // reuse cnt as cursor
        for (int i = 1; i <= n; ++i) cnt[i] = start[i];
        for (int i = 2; i <= n; ++i) {
            int p = par[i];
            childList[cnt[p]++] = i;
        }

        // Compute subtree heights
        h.assign(n + 1, 0);
        for (int v = n; v >= 2; --v) {
            int p = par[v];
            if (h[v] + 1 > h[p]) h[p] = h[v] + 1;
        }

        // Offsets for down arrays
        offDown.assign(n + 2, 0);
        int total = 0;
        for (int v = 1; v <= n; ++v) {
            offDown[v] = total;
            total += h[v] + 1;
        }
        offDown[n + 1] = total;

        downFlat.assign(total, 0);
        for (int v = 1; v <= n; ++v) downFlat[offDown[v]] = 1;

        // Bottom-up merge
        for (int v = n; v >= 1; --v) {
            int offv = offDown[v];
            int s = start[v], e = start[v + 1];
            for (int j = s; j < e; ++j) {
                int c = childList[j];
                int offc = offDown[c];
                int hc = h[c];
                for (int d = 0; d <= hc; ++d) {
                    downFlat[offv + d + 1] += downFlat[offc + d];
                }
            }
        }

        // Prepare DFS state
        int maxdepth = h[1];
        int base0 = 2 * maxdepth + 10;
        int Bsize = 5 * maxdepth + 50;
        B.assign(Bsize, 0);
        int base = base0;

        long long S = 0;
        {
            int off1 = offDown[1];
            int h1 = h[1];
            for (int d = 0; d <= h1; ++d) {
                B[base + d] = downFlat[off1 + d];
            }
            for (int d = 1; d <= h1; ++d) {
                int m = downFlat[off1 + d];
                if (m >= R) S += comb(m);
            }
            S %= MOD;
            if (S < 0) S += MOD;
        }
        int ans = (int)S;

        st.clear();
        st.reserve(n + 1);
        st.push_back(-1);
        for (int j = start[1]; j < start[2]; ++j) st.push_back(childList[j]);

        while (!st.empty()) {
            int x = st.back();
            st.pop_back();
            if (x > 0) {
                int v = x;
                int hv = h[v];
                int offv = offDown[v];
                // move from parent to v
                --base;
                {
                    int m = B[base + 1];
                    if (m >= R) S += comb(m);
                }
                B[base] = 1; // A_v[0] = v itself
                for (int d = 1; d <= hv + 2; ++d) {
                    int dv = (d <= hv ? downFlat[offv + d] : 0);
                    if (d >= 2) dv -= downFlat[offv + d - 2];
                    if (dv == 0) continue;
                    int idx = base + d;
                    int old = B[idx];
                    int nw = old + dv;
                    B[idx] = nw;
                    if (old >= R) S -= comb(old);
                    if (nw >= R) S += comb(nw);
                }
                S %= MOD;
                if (S < 0) S += MOD;
                ans += (int)S;
                if (ans >= MOD) ans -= MOD;

                st.push_back(-v);
                for (int j = start[v]; j < start[v + 1]; ++j) st.push_back(childList[j]);
            } else {
                int v = -x;
                if (v == 1) continue;
                int hv = h[v];
                int offv = offDown[v];
                // undo deltas
                for (int d = 1; d <= hv + 2; ++d) {
                    int dv = (d <= hv ? downFlat[offv + d] : 0);
                    if (d >= 2) dv -= downFlat[offv + d - 2];
                    if (dv == 0) continue;
                    int idx = base + d;
                    int old = B[idx];
                    int nw = old - dv;
                    B[idx] = nw;
                    if (old >= R) S -= comb(old);
                    if (nw >= R) S += comb(nw);
                }
                {
                    int m = B[base + 1];
                    if (m >= R) S -= comb(m);
                }
                B[base] = 0;
                ++base;
                S %= MOD;
                if (S < 0) S += MOD;
            }
        }

        out += to_string(ans);
        out += '\n';
    }

    fwrite(out.data(), 1, out.size(), stdout);
    return 0;
}
