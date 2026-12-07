#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

int mod_pow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

struct TestCase {
    int n, m;
    vector<int> a;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    vector<TestCase> tests(T);
    int maxN = 0;
    for (auto &tc : tests) {
        cin >> tc.n >> tc.m;
        tc.a.resize(tc.n);
        for (int &x : tc.a) cin >> x;
        maxN = max(maxN, 2 * tc.m);
    }

    vector<int> fact(maxN + 1), invfact(maxN + 1), invInt(maxN + 1);
    fact[0] = 1;
    for (int i = 1; i <= maxN; ++i) {
        fact[i] = 1LL * fact[i - 1] * i % MOD;
    }
    invfact[maxN] = mod_pow(fact[maxN], MOD - 2);
    for (int i = maxN; i >= 1; --i) {
        invfact[i - 1] = 1LL * invfact[i] * i % MOD;
    }
    for (int i = 1; i <= maxN; ++i) {
        invInt[i] = 1LL * fact[i - 1] * invfact[i] % MOD;
    }

    vector<int> pow2(maxN + 1);
    pow2[0] = 1;
    for (int i = 1; i <= maxN; ++i) {
        pow2[i] = 2LL * pow2[i - 1] % MOD;
    }

    /*
        C[j][k] is the coefficient of (y)_k in (2y)_j,
        where (x)_j is the falling factorial.
    */
    vector<vector<int>> C(maxN + 1);
    C[0] = {1};
    for (int j = 0; j < maxN; ++j) {
        C[j + 1].assign(j + 2, 0);
        for (int k = 0; k <= j + 1; ++k) {
            long long v = 0;
            if (k > 0) v += 2LL * C[j][k - 1];
            if (k <= j) v += 1LL * (2 * k - j) * C[j][k];
            v %= MOD;
            if (v < 0) v += MOD;
            C[j + 1][k] = (int)v;
        }
    }

    for (const auto &tc : tests) {
        int N = 2 * tc.m;

        if (tc.n == 1) {
            cout << 0 << '\n';
            continue;
        }

        /*
            q[k] = (m)_k / (N)_k.
            For a hypergeometric sample Y,
            E[(Y)_k] = q[k] * (x)_k.
        */
        vector<int> q(N + 1);
        q[0] = 1;
        for (int k = 1; k <= N; ++k) {
            if (k <= tc.m) {
                long long v = 1LL * q[k - 1] * (tc.m - k + 1) % MOD;
                v = v * invInt[N - k + 1] % MOD;
                q[k] = (int)v;
            } else {
                q[k] = 0;
            }
        }

        /*
            Source function:
              s(0)=s(N)=0,
              s(x)=1-x/N for 0<x<N.

            Its falling-factorial expansion is obtained from
              s(x)=1-x/N-[x=0].
        */
        vector<int> src(N + 1);
        src[0] = 0;
        src[1] = (1 - invInt[N] + MOD) % MOD;
        for (int k = 2; k <= N; ++k) {
            src[k] = invfact[k];
            if ((k & 1) == 0) src[k] = MOD - src[k];
        }

        /*
            Solve (I-P)g=s in the falling-factorial basis.

            P(x)_j = sum_k C[j][k] * q[k] * (x)_k.
        */
        vector<int> g(N + 1, 0);

        for (int k = N; k >= 2; --k) {
            if (q[k] == 0) {
                g[k] = src[k];
                continue;
            }

            long long acc = 0;
            for (int j = k + 1; j <= N; ++j) {
                acc += 1LL * g[j] * C[j][k] % MOD;
                if (acc >= MOD) acc -= MOD;
            }

            int lambda = 1LL * pow2[k] * q[k] % MOD;
            int den = 1 - lambda;
            if (den < 0) den += MOD;

            int invDen = mod_pow(den, MOD - 2);
            long long num = (src[k] + 1LL * q[k] * acc) % MOD;
            g[k] = (int)(num * invDen % MOD);
        }

        /*
            The constant and linear falling-factorial terms are harmonic.
            Fix them using G(0)=G(N)=0.
        */
        vector<int> fallN(N + 1);
        fallN[0] = 1;
        for (int j = 1; j <= N; ++j) {
            fallN[j] = 1LL * fallN[j - 1] * (N - j + 1) % MOD;
        }

        long long sum = 0;
        for (int j = 2; j <= N; ++j) {
            sum += 1LL * g[j] * fallN[j] % MOD;
            if (sum >= MOD) sum -= MOD;
        }

        int rem = (int)((MOD - sum) % MOD);
        g[1] = 1LL * rem * invInt[N] % MOD;
        g[0] = 0;

        /*
            Evaluate G(x) for every x in [0,N].
        */
        vector<int> falling(N + 1, 1);
        vector<int> value(N + 1, 0);

        for (int j = 1; j <= N; ++j) {
            for (int x = j; x <= N; ++x) {
                falling[x] = 1LL * falling[x] * (x - j + 1) % MOD;
                value[x] = (value[x] + 1LL * g[j] * falling[x]) % MOD;
            }
        }

        long long answer = 0;
        for (int x : tc.a) {
            answer += value[N - x];
            if (answer >= MOD) answer -= MOD;
        }

        cout << answer % MOD << '\n';
    }

    return 0;
}
