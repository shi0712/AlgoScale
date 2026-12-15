#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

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

    const int M = 1 << m;
    vector<unsigned char> trumpBad(M, 0);
    vector<long long> sumDef(M, 0);

    vector<long long> rankTrumpA(m, 0), rankTrumpD(m, 0);
    for (int s = 0; s < n; ++s) {
        if (trump[s]) {
            for (int r = 0; r < m; ++r) {
                rankTrumpA[r] += A[s][r];
                rankTrumpD[r] += D[s][r];
            }
        }
    }

    vector<long long> TA(M), TD(M), DF(M);
    for (int s = 0; s < n; ++s) {
        bool hasA = false;
        bool hasD = false;
        for (int r = 0; r < m; ++r) {
            if (A[s][r] != 0) hasA = true;
            if (D[s][r] != 0) hasD = true;
        }
        if (!hasA) continue;  // deficiency is identically zero

        TA[0] = TD[0] = DF[0] = 0;
        if (!hasD) {
            // Deficiency is just the total attacker count of ranks in U.
            if (trump[s]) {
                for (int mask = 1; mask < M; ++mask) {
                    int lb = mask & -mask;
                    int l = __builtin_ctz((unsigned)lb);
                    int p = mask ^ lb;
                    long long ta = TA[p] + A[s][l];
                    TA[mask] = ta;
                    if (ta > 0) trumpBad[mask] = 1;
                }
            } else {
                for (int mask = 1; mask < M; ++mask) {
                    int lb = mask & -mask;
                    int l = __builtin_ctz((unsigned)lb);
                    int p = mask ^ lb;
                    long long ta = TA[p] + A[s][l];
                    TA[mask] = ta;
                    sumDef[mask] += ta;
                }
            }
            continue;
        }

        const bool isTrump = (trump[s] != 0);
        for (int mask = 1; mask < M; ++mask) {
            int lb = mask & -mask;
            int l = __builtin_ctz((unsigned)lb);
            int p = mask ^ lb;
            long long pa = TA[p], pd = TD[p];
            long long a = A[s][l], d = D[s][l];
            long long ta = pa + a;
            long long td = pd + d;
            TA[mask] = ta;
            TD[mask] = td;
            long long x = a + pa - pd;
            long long df = DF[p];
            if (x > df) df = x;
            DF[mask] = df;
            if (isTrump) {
                if (df > 0) trumpBad[mask] = 1;
            } else {
                sumDef[mask] += df;
            }
        }
    }

    vector<long long> trumpA(M), trumpD(M);
    trumpA[0] = trumpD[0] = 0;
    for (int mask = 1; mask < M; ++mask) {
        int lb = mask & -mask;
        int l = __builtin_ctz((unsigned)lb);
        int p = mask ^ lb;
        trumpA[mask] = trumpA[p] + rankTrumpA[l];
        trumpD[mask] = trumpD[p] + rankTrumpD[l];
    }

    int losingRanksMask = 0;
    for (int mask = 1; mask < M; ++mask) {
        if (trumpBad[mask]) continue;
        long long r = trumpD[mask] - trumpA[mask];
        if (sumDef[mask] <= r) {
            losingRanksMask |= mask;
        }
    }

    vector<long long> totalA(m, 0);
    for (int s = 0; s < n; ++s)
        for (int r = 0; r < m; ++r)
            totalA[r] += A[s][r];

    long long answer = 0;
    for (int r = 0; r < m; ++r) {
        if ((losingRanksMask & (1 << r)) == 0 && totalA[r] > 0) {
            answer += totalA[r];
        }
    }
    cout << answer << '\n';
    return 0;
}
