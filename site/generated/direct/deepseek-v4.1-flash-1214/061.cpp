#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static constexpr int MOD = 998244353;
static constexpr int MAXN = 4005;

int64 fact[MAXN], invFact[MAXN], pow2Val[MAXN];

int64 modPow(int64 a, int64 e) {
    int64 r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

void init() {
    fact[0] = 1;
    for (int i = 1; i < MAXN; ++i) {
        fact[i] = fact[i - 1] * i % MOD;
    }

    invFact[MAXN - 1] = modPow(fact[MAXN - 1], MOD - 2);
    for (int i = MAXN - 1; i >= 1; --i) {
        invFact[i - 1] = invFact[i] * i % MOD;
    }

    pow2Val[0] = 1;
    for (int i = 1; i < MAXN; ++i) {
        pow2Val[i] = pow2Val[i - 1] * 2 % MOD;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init();

    int T;
    cin >> T;

    while (T--) {
        int n, m;
        cin >> n >> m;

        const int N = 2 * m;

        vector<int> a(n);
        vector<int64> sumComb(N + 1, 0);

        for (int i = 0; i < n; ++i) {
            cin >> a[i];

            // Add C(a[i], k) for all k >= 2.
            for (int k = 2; k <= a[i]; ++k) {
                int64 comb = fact[a[i]] * invFact[k] % MOD
                           * invFact[a[i] - k] % MOD;
                sumComb[k] += comb;
                if (sumComb[k] >= MOD) sumComb[k] -= MOD;
            }
        }

        /*
         * h[k] = probability that a uniformly random k-subset of the
         * initial elements belongs to one single initial set:
         *
         * h[k] = sum_i C(a_i, k) / C(N, k).
         */
        vector<int64> h(N + 1, 0);
        h[1] = 1;
        for (int k = 2; k <= N; ++k) {
            // 1 / C(N, k) = k! (N-k)! / N!
            int64 invCombNk = fact[k] * fact[N - k] % MOD * invFact[N] % MOD;
            h[k] = sumComb[k] * invCombNk % MOD;
        }

        /*
         * Transition probability from k ancestral lineages to j lineages
         * in one backward step:
         *
         * c = k - j      : number of lineage-lineage pairs
         * s = 2j - k     : remaining lineages paired with non-lineages
         * q = m - j      : pairs among remaining non-lineages
         *
         * P(k, j) = k!(N-k)!m!/N! * 2^s / (s! c! q!)
         */
        auto transitionProb = [&](int k, int j) -> int64 {
            int s = 2 * j - k;
            int c = k - j;
            int q = m - j;

            if (s < 0 || c < 0 || q < 0) return 0;

            int64 res = fact[k] * fact[N - k] % MOD;
            res = res * fact[m] % MOD;
            res = res * invFact[N] % MOD;
            res = res * pow2Val[s] % MOD;
            res = res * invFact[s] % MOD;
            res = res * invFact[c] % MOD;
            res = res * invFact[q] % MOD;
            return res;
        };

        /*
         * K_t is the number of distinct ancestral lineages after going
         * backward t rounds. It is non-increasing.
         *
         * reach[k] = probability that the chain ever reaches k.
         * Expected number of time indices spent in state k is
         * reach[k] / (1 - P(k,k)).
         *
         * E[T] = sum_{k>=2} (1 - h[k]) * expected_time_spent_at_k.
         */
        vector<int64> reach(N + 1, 0);
        reach[N] = 1;

        int64 answer = 0;

        for (int k = N; k >= 2; --k) {
            if (reach[k] == 0) continue;

            int64 stayProb = (k <= m ? transitionProb(k, k) : 0);
            int64 leaveProb = (1 - stayProb + MOD) % MOD;
            int64 invLeave = modPow(leaveProb, MOD - 2);

            int64 expectedVisits = reach[k] * invLeave % MOD;
            int64 badProb = (1 - h[k] + MOD) % MOD;

            answer = (answer + expectedVisits * badProb) % MOD;

            // Propagate to the next state after eventually leaving k.
            int lo = max(2, (k + 1) / 2);   // ceil(k/2)
            int hi = min(k - 1, m);

            for (int j = lo; j <= hi; ++j) {
                int64 p = transitionProb(k, j);
                int64 add = reach[k] * p % MOD * invLeave % MOD;
                reach[j] += add;
                if (reach[j] >= MOD) reach[j] -= MOD;
            }
        }

        cout << answer << '\n';
    }

    return 0;
}
