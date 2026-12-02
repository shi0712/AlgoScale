#include <bits/stdc++.h>
using namespace std;

const int MOD = 998244353;
const int G_ROOT = 3;

int modpow(int a, long long e) {
    int res = 1;
    while (e) {
        if (e & 1) res = (long long)res * a % MOD;
        a = (long long)a * a % MOD;
        e >>= 1;
    }
    return res;
}

vector<int> roots, inv_roots;
void init_roots() {
    int MAX_LOG = 20;
    roots.resize(MAX_LOG + 1);
    inv_roots.resize(MAX_LOG + 1);
    for (int i = 1; i <= MAX_LOG; ++i) {
        roots[i] = modpow(G_ROOT, (MOD - 1) >> i);
        inv_roots[i] = modpow(roots[i], MOD - 2);
    }
}

void ntt(vector<int>& a, bool invert) {
    int n = a.size();
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }
    for (int len = 2, level = 1; len <= n; len <<= 1, ++level) {
        int wlen = invert ? inv_roots[level] : roots[level];
        for (int i = 0; i < n; i += len) {
            int w = 1;
            int half = len >> 1;
            for (int j = 0; j < half; j++) {
                int u = a[i + j];
                int v = (long long)a[i + j + half] * w % MOD;
                a[i + j] = u + v < MOD ? u + v : u + v - MOD;
                a[i + j + half] = u - v >= 0 ? u - v : u - v + MOD;
                w = (long long)w * wlen % MOD;
            }
        }
    }
    if (invert) {
        int inv_n = modpow(n, MOD - 2);
        for (int &x : a) x = (long long)x * inv_n % MOD;
    }
}

vector<int> convolution(const vector<int>& a, const vector<int>& b) {
    if (a.empty() || b.empty()) return {};
    int need = a.size() + b.size() - 1;
    int n = 1;
    while (n < need) n <<= 1;
    vector<int> fa(a.begin(), a.end()), fb(b.begin(), b.end());
    fa.resize(n); fb.resize(n);
    ntt(fa, false); ntt(fb, false);
    for (int i = 0; i < n; i++) fa[i] = (long long)fa[i] * fb[i] % MOD;
    ntt(fa, true);
    fa.resize(need);
    return fa;
}

// CDQ globals
vector<int> G, T, S, inv;
const int B = 64;
const int THRESH = 20000;

void cdq(int l, int r) {
    if (r - l + 1 <= B) {
        for (int n = l; n <= r; ++n) {
            if (n == 0) G[0] = 1;
            else G[n] = (long long)(MOD - T[n]) * inv[n] % MOD;
            int gn = G[n];
            if (gn == 0) continue;
            for (int m = n + 1; m <= r; ++m) {
                T[m] = (T[m] + (long long)gn * S[m - n]) % MOD;
            }
        }
        return;
    }
    int mid = (l + r) >> 1;
    cdq(l, mid);
    int lenA = mid - l + 1;
    int lenB = r - l;
    int lenRight = r - mid;
    if ((long long)lenA * lenRight <= THRESH) {
        for (int i = l; i <= mid; ++i) {
            int gi = G[i];
            if (gi == 0) continue;
            int j_start = max(1, mid + 1 - i);
            int j_end = r - i;
            for (int j = j_start; j <= j_end; ++j) {
                T[i + j] = (T[i + j] + (long long)gi * S[j]) % MOD;
            }
        }
    } else {
        vector<int> A(lenA), B(lenB);
        for (int i = 0; i < lenA; ++i) A[i] = G[l + i];
        for (int i = 0; i < lenB; ++i) B[i] = S[i + 1];
        vector<int> C = convolution(A, B);
        for (int n = mid + 1; n <= r; ++n) {
            int idx = n - l - 1;
            if (idx >= 0 && idx < (int)C.size()) {
                T[n] = (T[n] + C[idx]) % MOD;
            }
        }
    }
    cdq(mid + 1, r);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_roots();

    int n;
    cin >> n;
    vector<int> a(n);
    long long m_ll = 0;
    for (int i = 0; i < n; ++i) {
        cin >> a[i];
        m_ll += a[i];
    }
    int m = (int)m_ll;
    int K = m / 2;

    int n_pos = 0;
    for (int i = 0; i < n; ++i) {
        if (a[i] > 0) n_pos++;
    }

    vector<int> c(K + 1, 0);
    for (int i = 0; i < n; ++i) {
        if (a[i] > 0) {
            int b = a[i] + 1;
            if (b <= K) c[b]++;
        }
    }

    S.assign(K + 1, 0);
    for (int b = 1; b <= K; ++b) {
        if (c[b] == 0) continue;
        int add = (long long)c[b] * b % MOD;
        for (int j = b; j <= K; j += b) {
            S[j] = (S[j] + add) % MOD;
        }
    }

    inv.assign(K + 1, 0);
    if (K >= 1) {
        inv[1] = 1;
        for (int i = 2; i <= K; ++i) {
            inv[i] = MOD - (long long)(MOD / i) * inv[MOD % i] % MOD;
        }
    }

    G.assign(K + 1, 0);
    T.assign(K + 1, 0);
    G[0] = 1;
    if (K >= 0) {
        cdq(0, K);
    }

    int maxN = max(m, n_pos + K) + 5;
    vector<int> fact(maxN + 1), invfact(maxN + 1);
    fact[0] = 1;
    for (int i = 1; i <= maxN; ++i) fact[i] = (long long)fact[i - 1] * i % MOD;
    invfact[maxN] = modpow(fact[maxN], MOD - 2);
    for (int i = maxN; i >= 1; --i) invfact[i - 1] = (long long)invfact[i] * i % MOD;

    auto C = [&](int N, int K) -> int {
        if (K < 0 || K > N) return 0;
        return (long long)fact[N] * invfact[K] % MOD * invfact[N - K] % MOD;
    };

    vector<int> H(K + 1);
    for (int r = 0; r <= K; ++r) {
        if (r == 0) H[r] = 1;
        else {
            int N = n_pos + r - 1;
            H[r] = (long long)fact[N] * invfact[r] % MOD * invfact[n_pos - 1] % MOD;
        }
    }

    vector<int> F = convolution(G, H);
    F.resize(K + 1);

    long long ans = 0;
    for (int k = 0; k <= K; ++k) {
        int Cmk = C(m, k);
        int Cmk1 = (k > 0) ? C(m, k - 1) : 0;
        int coeff = (Cmk - Cmk1 + MOD) % MOD;
        int diffF = (F[k] - (k > 0 ? F[k - 1] : 0) + MOD) % MOD;
        ans = (ans + (long long)coeff * diffF) % MOD;
    }
    cout << ans << "\n";
    return 0;
}
