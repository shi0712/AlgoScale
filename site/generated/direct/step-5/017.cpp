#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<int> isTrump(n);
    for (int i = 0; i < n; ++i) cin >> isTrump[i];

    vector<vector<int64>> A(n, vector<int64>(m));
    vector<vector<int64>> D(n, vector<int64>(m));

    for (int i = 0; i < n; ++i)
        for (int r = 0; r < m; ++r)
            cin >> A[i][r];

    for (int i = 0; i < n; ++i)
        for (int r = 0; r < m; ++r)
            cin >> D[i][r];

    const int N = 1 << m;

    // Total trump defenders minus total trump attackers, for every rank set.
    vector<int64> trumpA(m, 0), trumpD(m, 0);
    for (int i = 0; i < n; ++i) {
        if (!isTrump[i]) continue;
        for (int r = 0; r < m; ++r) {
            trumpA[r] += A[i][r];
            trumpD[r] += D[i][r];
        }
    }

    vector<int64> pool(N, 0);
    for (int mask = 1; mask < N; ++mask) {
        int b = __builtin_ctz(static_cast<unsigned>(mask));
        int prev = mask & (mask - 1);
        pool[mask] = pool[prev] + trumpD[b] - trumpA[b];
    }

    // sumRegular[mask]: total universal trump cards required by regular suits.
    // bad[mask]: some trump suit cannot match its attackers internally.
    vector<int64> sumRegular(N, 0);
    vector<unsigned char> bad(N, 0);

    vector<int64> W(N), f(N);

    for (int i = 0; i < n; ++i) {
        bool hasAttackerCard = false;
        for (int r = 0; r < m; ++r) {
            if (A[i][r] > 0) {
                hasAttackerCard = true;
                break;
            }
        }
        if (!hasAttackerCard) continue;

        int64 w[m];
        for (int r = 0; r < m; ++r)
            w[r] = A[i][r] - D[i][r];

        W[0] = 0;
        f[0] = 0;

        for (int mask = 1; mask < N; ++mask) {
            int b = __builtin_ctz(static_cast<unsigned>(mask));
            int prev = mask & (mask - 1);

            W[mask] = W[prev] + w[b];

            // b is the lowest selected rank.
            int64 candidate = A[i][b] + W[prev];
            int64 value = f[prev];
            if (candidate > value) value = candidate;
            f[mask] = value;

            if (isTrump[i]) {
                if (value > 0) bad[mask] = 1;
            } else {
                sumRegular[mask] += value;
            }
        }
    }

    // A rank is safe for the defender iff it belongs to some feasible rank set.
    int feasibleUnion = 0;
    for (int mask = 0; mask < N; ++mask) {
        if (!bad[mask] && pool[mask] >= sumRegular[mask]) {
            feasibleUnion |= mask;
        }
    }

    int64 answer = 0;
    for (int i = 0; i < n; ++i) {
        for (int r = 0; r < m; ++r) {
            if (((feasibleUnion >> r) & 1) == 0) {
                answer += A[i][r];
            }
        }
    }

    cout << answer << '\n';
    return 0;
}
