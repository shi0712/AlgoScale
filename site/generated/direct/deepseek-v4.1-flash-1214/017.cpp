#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<int> trump(n);
    for (int i = 0; i < n; ++i) cin >> trump[i];

    vector<vector<long long>> A(n, vector<long long>(m));
    vector<vector<long long>> D(n, vector<long long>(m));

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j)
            cin >> A[i][j];

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j)
            cin >> D[i][j];

    const int N = 1 << m;

    // parent[S] = S with its lowest set bit removed.
    // rankIndex[S] = index of that lowest set bit.
    vector<int> parent(N, 0);
    vector<unsigned char> rankIndex(N, 0);

    for (int S = 1; S < N; ++S) {
        parent[S] = S & (S - 1);
        rankIndex[S] = (unsigned char)__builtin_ctz((unsigned)S);
    }

    // For every subset S:
    // sumDef[S]    = total minimum number of trump cards needed by regular suits.
    // leftover[S]  = total number of trump cards left after covering trump attacks.
    // bad[S]       = number of trump suits whose own attacks cannot be covered.
    vector<long long> sumDef(N, 0);
    vector<long long> leftover(N, 0);
    vector<int> bad(N, 0);

    // Temporary arrays reused for every suit.
    vector<long long> w(N, 0);
    vector<long long> def(N, 0);
    vector<unsigned char> valid(N, 0);

    for (int s = 0; s < n; ++s) {
        bool nonzero = false;
        for (int r = 0; r < m; ++r) {
            if (A[s][r] != 0 || D[s][r] != 0) {
                nonzero = true;
                break;
            }
        }
        if (!nonzero) continue;

        const auto& ar = A[s];
        const auto& dr = D[s];

        w[0] = 0;

        if (trump[s] == 0) {
            // Regular suit:
            // def[S] = max over selected ranks r of
            //   (attacker cards at ranks >= r) - (same-suit defender cards at ranks > r),
            // clamped to at least zero.
            def[0] = 0;

            for (int S = 1; S < N; ++S) {
                int h = parent[S];
                int r = rankIndex[S];

                long long wh = w[h];
                long long a = ar[r];
                long long d = dr[r];

                w[S] = wh + a - d;

                long long cand = a + wh;
                long long v = def[h];
                if (cand > v) v = cand;

                def[S] = v;
                sumDef[S] += v;
            }
        } else {
            // Trump suit:
            // All attacker cards of this suit must be beaten by higher cards
            // of the same suit. For every selected rank r:
            //   attacker cards at ranks >= r <= defender cards at ranks > r.
            valid[0] = 1;

            for (int S = 1; S < N; ++S) {
                int h = parent[S];
                int r = rankIndex[S];

                long long wh = w[h];
                long long a = ar[r];
                long long d = dr[r];

                long long curW = wh + a - d;
                w[S] = curW;

                bool ok = valid[h] && (a + wh <= 0);
                valid[S] = (unsigned char)ok;

                if (!ok) ++bad[S];

                // curW is attacker - defender for this suit, so -curW is leftover.
                leftover[S] -= curW;
            }
        }
    }

    // A subset S is feasible for the defender if:
    // 1. Every trump suit can beat its own trump attacks within S.
    // 2. The leftover trump cards suffice for all deficits of regular suits.
    unsigned int defenderWinningRanks = 0;

    for (int S = 1; S < N; ++S) {
        if (bad[S] == 0 && sumDef[S] <= leftover[S]) {
            defenderWinningRanks |= (unsigned int)S;
        }
    }

    // The outcome depends only on the rank of the initial attack.
    long long answer = 0;
    for (int r = 0; r < m; ++r) {
        if ((defenderWinningRanks & (1u << r)) == 0) {
            for (int s = 0; s < n; ++s) {
                answer += A[s][r];
            }
        }
    }

    cout << answer << '\n';
    return 0;
}
