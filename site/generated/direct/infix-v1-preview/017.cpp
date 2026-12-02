#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, m;
    cin >> n >> m;
    vector<int> t(n);
    for (int i = 0; i < n; i++) cin >> t[i];
    vector<vector<ll>> A(n, vector<ll>(m));
    vector<vector<ll>> D(n, vector<ll>(m));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++)
            cin >> A[i][j];
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++)
            cin >> D[i][j];

    int M = 1 << m;
    vector<ll> sum_match_trump(M, 0), sum_D_trump(M, 0);
    vector<ll> sum_match_non(M, 0), sum_A_non(M, 0);
    vector<bool> good_trump(M, true);
    vector<ll> sumA(M), sumD(M), f(M);

    for (int s = 0; s < n; s++) {
        for (int mask = 1; mask < M; mask++) {
            int r = __builtin_ctz(mask);
            int prev = mask ^ (1 << r);
            sumA[mask] = sumA[prev] + A[s][r];
            sumD[mask] = sumD[prev] + D[s][r];
            ll pool = sumD[prev] - f[prev];
            f[mask] = f[prev] + min(A[s][r], pool);
            if (t[s] == 1) {
                sum_match_trump[mask] += f[mask];
                sum_D_trump[mask] += sumD[mask];
                if (f[mask] != sumA[mask]) good_trump[mask] = false;
            } else {
                sum_match_non[mask] += f[mask];
                sum_A_non[mask] += sumA[mask];
            }
        }
    }

    vector<bool> good_rank(m, false);
    for (int mask = 1; mask < M; mask++) {
        if (good_trump[mask]) {
            ll U = sum_A_non[mask] - sum_match_non[mask];
            ll V = sum_D_trump[mask] - sum_match_trump[mask];
            if (U <= V) {
                for (int r = 0; r < m; r++) {
                    if (mask & (1 << r)) good_rank[r] = true;
                }
            }
        }
    }

    ll ans = 0;
    for (int s = 0; s < n; s++) {
        for (int r = 0; r < m; r++) {
            if (!good_rank[r]) ans += A[s][r];
        }
    }
    cout << ans << '\n';
    return 0;
}
