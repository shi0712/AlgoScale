#include <bits/stdc++.h>
using namespace std;

constexpr int MOD = 998244353;
constexpr int G = 3;

long long power(long long a, long long b) {
    long long res = 1;
    a %= MOD;
    while (b > 0) {
        if (b & 1) res = res * a % MOD;
        a = a * a % MOD;
        b >>= 1;
    }
    return res;
}

void ntt(vector<int>& a, bool invert) {
    int n = (int)a.size();
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }
    for (int len = 2; len <= n; len <<= 1) {
        long long wlen = power(G, (MOD - 1) / len);
        if (invert) wlen = power(wlen, MOD - 2);
        for (int i = 0; i < n; i += len) {
            long long w = 1;
            for (int j = 0; j < len / 2; j++) {
                int u = a[i + j];
                int v = (int)(1LL * a[i + j + len / 2] * w % MOD);
                a[i + j] = u + v < MOD ? u + v : u + v - MOD;
                a[i + j + len / 2] = u - v >= 0 ? u - v : u - v + MOD;
                w = w * wlen % MOD;
            }
        }
    }
    if (invert) {
        long long inv_n = power(n, MOD - 2);
        for (int& x : a) x = (int)(1LL * x * inv_n % MOD);
    }
}

vector<int> multiply(const vector<int>& a, const vector<int>& b) {
    if (a.empty() || b.empty()) return {};
    int sz = (int)a.size() + (int)b.size() - 1;
    if (min(a.size(), b.size()) <= 32) {
        vector<int> res(sz, 0);
        for (size_t i = 0; i < a.size(); i++) {
            for (size_t j = 0; j < b.size(); j++) {
                res[i + j] = (int)((res[i + j] + 1LL * a[i] * b[j]) % MOD);
            }
        }
        return res;
    }
    int n = 1;
    while (n < sz) n <<= 1;
    vector<int> fa(a.begin(), a.end()), fb(b.begin(), b.end());
    fa.resize(n);
    fb.resize(n);
    ntt(fa, false);
    ntt(fb, false);
    for (int i = 0; i < n; i++) fa[i] = (int)(1LL * fa[i] * fb[i] % MOD);
    ntt(fa, true);
    fa.resize(sz);
    return fa;
}

// Computes [z^m] P(z) / (1 - y * Q(z)) as a polynomial in y, where Q(0) = 0.
vector<int> power_projection(const vector<int>& P, const vector<int>& Q, int m) {
    int K = 1;
    // N has z-deg <= m, y-deg < K (stride K)
    // D has z-deg <= m, y-deg <= K (stride K + 1)
    vector<int> N(m + 1, 0);
    for (int i = 0; i <= m && i < (int)P.size(); i++) N[i] = P[i];

    vector<int> D((m + 1) * 2, 0);
    D[0] = 1; // y^0 * z^0
    for (int i = 1; i <= m && i < (int)Q.size(); i++) {
        D[i * 2 + 1] = Q[i] == 0 ? 0 : MOD - Q[i];
    }

    while (m > 0) {
        int L_y = 2 * K + 1;
        int L_z = 2 * m + 1;
        int ntt_len = 1;
        while (ntt_len < L_z * L_y) ntt_len <<= 1;

        vector<int> fN(ntt_len, 0), fD(ntt_len, 0), fDm(ntt_len, 0);
        for (int iz = 0; iz <= m; iz++) {
            for (int iy = 0; iy < K; iy++) {
                fN[iz * L_y + iy] = N[iz * K + iy];
            }
            for (int iy = 0; iy <= K; iy++) {
                int val = D[iz * (K + 1) + iy];
                fD[iz * L_y + iy] = val;
                if (iz & 1) {
                    fDm[iz * L_y + iy] = val == 0 ? 0 : MOD - val;
                } else {
                    fDm[iz * L_y + iy] = val;
                }
            }
        }

        ntt(fN, false);
        ntt(fD, false);
        ntt(fDm, false);

        for (int i = 0; i < ntt_len; i++) {
            fN[i] = (int)(1LL * fN[i] * fDm[i] % MOD);
            fD[i] = (int)(1LL * fD[i] * fDm[i] % MOD);
        }

        ntt(fN, true);
        ntt(fD, true);

        int nm = m >> 1;
        int nK = K << 1;
        vector<int> nN((nm + 1) * nK, 0);
        vector<int> nD((nm + 1) * (nK + 1), 0);

        int parity = m & 1;
        for (int iz = 0; iz <= nm; iz++) {
            int src_z_N = 2 * iz + parity;
            if (src_z_N <= 2 * m) {
                for (int iy = 0; iy < nK; iy++) {
                    nN[iz * nK + iy] = fN[src_z_N * L_y + iy];
                }
            }
            int src_z_D = 2 * iz;
            for (int iy = 0; iy <= nK; iy++) {
                nD[iz * (nK + 1) + iy] = fD[src_z_D * L_y + iy];
            }
        }

        N.swap(nN);
        D.swap(nD);
        m = nm;
        K = nK;
    }

    while (!N.empty() && N.back() == 0) N.pop_back();
    return N;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    string s;
    if (!(cin >> n >> s)) return 0;

    vector<int> fact(n + 2, 1), inv_fact(n + 2, 1);
    for (int i = 1; i <= n + 1; i++) fact[i] = (int)(1LL * fact[i - 1] * i % MOD);
    inv_fact[n + 1] = (int)power(fact[n + 1], MOD - 2);
    for (int i = n; i >= 0; i--) inv_fact[i] = (int)(1LL * inv_fact[i + 1] * (i + 1) % MOD);

    // W(z) = sum_{c >= 2} (c - 1) / c! * z^c
    vector<int> W(n + 1, 0);
    for (int c = 2; c <= n; c++) {
        W[c] = (int)(1LL * (c - 1) * inv_fact[c] % MOD);
    }

    // P_A1(z) = z * e^z = sum_{c >= 1} 1 / (c - 1)! * z^c
    vector<int> P_A1(n + 1, 0);
    for (int c = 1; c <= n; c++) {
        P_A1[c] = inv_fact[c - 1];
    }

    vector<int> P_1 = {1};

    unordered_map<int, vector<int>> cache_F, cache_A1;
    auto get_F = [&](int m) -> const vector<int>& {
        auto it = cache_F.find(m);
        if (it != cache_F.end()) return it->second;
        return cache_F[m] = power_projection(P_1, W, m);
    };
    auto get_A1 = [&](int m) -> const vector<int>& {
        auto it = cache_A1.find(m);
        if (it != cache_A1.end()) return it->second;
        return cache_A1[m] = power_projection(P_A1, W, m);
    };

    // Split s into independent R^a L^b blocks
    vector<vector<int>> polys;
    for (int i = 0; i < n; ) {
        int a = 0, b = 0;
        while (i < n && s[i] == 'R') { a++; i++; }
        while (i < n && s[i] == 'L') { b++; i++; }

        if (a == 0) {
            const auto& A1b = get_A1(b);
            vector<int> G_poly(A1b.size() + 1, 0);
            for (size_t k = 0; k < A1b.size(); k++) G_poly[k + 1] = A1b[k];
            polys.push_back(move(G_poly));
        } else if (b == 0) {
            const auto& A1a = get_A1(a);
            vector<int> G_poly(A1a.size() + 1, 0);
            for (size_t k = 0; k < A1a.size(); k++) G_poly[k + 1] = A1a[k];
            polys.push_back(move(G_poly));
        } else {
            const auto& A1a = get_A1(a);
            const auto& A1b = get_A1(b);
            const auto& Fa = get_F(a);
            const auto& Fb = get_F(b);

            vector<int> prod_A = multiply(A1a, A1b);
            vector<int> prod_F = multiply(Fa, Fb);

            size_t sz = max(prod_A.size() + 1, prod_F.size());
            vector<int> G_poly(sz, 0);
            for (size_t k = 0; k < prod_A.size(); k++) {
                G_poly[k + 1] = (G_poly[k + 1] + prod_A[k]) % MOD;
            }
            for (size_t k = 0; k < prod_F.size(); k++) {
                G_poly[k] = (G_poly[k] + prod_F[k]) % MOD;
                if (k >= 1) {
                    G_poly[k - 1] = (G_poly[k - 1] - prod_F[k] + MOD) % MOD;
                }
            }
            while (!G_poly.empty() && G_poly.back() == 0) G_poly.pop_back();
            polys.push_back(move(G_poly));
        }
    }

    // Multiply all block polynomials using a min-heap by size
    auto cmp = [&](int i, int j) {
        return polys[i].size() > polys[j].size();
    };
    priority_queue<int, vector<int>, decltype(cmp)> pq(cmp);
    for (int i = 0; i < (int)polys.size(); i++) pq.push(i);

    while (pq.size() > 1) {
        int i = pq.top(); pq.pop();
        int j = pq.top(); pq.pop();
        polys[i] = multiply(polys[i], polys[j]);
        polys[j].clear();
        pq.push(i);
    }

    const auto& ans = polys[pq.top()];
    for (int k = 1; k <= n; k++) {
        int val = (k < (int)ans.size()) ? (int)(1LL * ans[k] * fact[n] % MOD) : 0;
        cout << val << (k == n ? '\n' : ' ');
    }

    return 0;
}
