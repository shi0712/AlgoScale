#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;
static constexpr int MAXN = 2005;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<int> inv(MAXN, 0);
    inv[1] = 1;
    for (int i = 2; i < MAXN; ++i) {
        inv[i] = MOD - (long long)(MOD / i) * inv[MOD % i] % MOD;
    }

    int T;
    cin >> T;

    while (T--) {
        int n;
        cin >> n;

        vector<int> p(n + 1), pos(n + 1);
        bool alreadySorted = true;

        for (int i = 1; i <= n; ++i) {
            cin >> p[i];
            pos[p[i]] = i;
            if (p[i] != i) alreadySorted = false;
        }

        if (alreadySorted) {
            cout << 0 << '\n';
            continue;
        }

        // Here n >= 2.
        const int invM = inv[n - 1];                 // x = 1 / (n - 1)
        const int invN = inv[n];
        const int scale = (long long)n * invM % MOD; // n / (n - 1)

        int base = invM + 1;
        if (base >= MOD) base -= MOD;

        vector<int> powBase(n + 1, 1);
        for (int i = 1; i <= n; ++i) {
            powBase[i] = (long long)powBase[i - 1] * base % MOD;
        }

        /*
         * P[a][b] is the expected-attempt value H for a binary pattern
         * consisting of a zeros followed by b ones.
         *
         * P[a][b] = 1 + x * (
         *      sum_{a' < a} P[a'][b] + sum_{b' < b} P[a][b']
         * ),  x = 1/(n-1).
         */
        vector<vector<int>> P(n + 1, vector<int>(n + 1, 0));
        vector<int> colSum(n + 1, 0);

        for (int a = 0; a <= n; ++a) {
            int rowSum = 0;
            for (int b = 0; b <= n; ++b) {
                int s = colSum[b] + rowSum;
                if (s >= MOD) s -= MOD;

                int val = (1 + (long long)invM * s) % MOD;
                P[a][b] = val;

                colSum[b] += val;
                if (colSum[b] >= MOD) colSum[b] -= MOD;

                rowSum += val;
                if (rowSum >= MOD) rowSum -= MOD;
            }
        }

        int sumExpectedAfterFirst = 0;

        vector<char> seen(n + 2, false);
        int mex = 1;
        int prefixMax = 0;
        vector<int> prefOne(n + 1, 0);

        // After the first operation with cut i, the chosen set is p[1..i].
        // For i=n the result is always sorted, so it contributes zero.
        for (int i = 1; i < n; ++i) {
            int v = p[i];
            seen[v] = true;
            prefixMax = max(prefixMax, v);
            while (mex <= n && seen[mex]) ++mex;

            // Build prefix counts of values already in p[1..i].
            prefOne[0] = 0;
            for (int val = 1; val <= n; ++val) {
                prefOne[val] = prefOne[val - 1] + (pos[val] <= i ? 1 : 0);
            }

            int l = mex;        // smallest value not in the chosen set
            int r = prefixMax;  // largest value in the chosen set

            if (l >= r) continue; // already sorted after this operation

            // Number of inner ones in (l, r). The right endpoint r is excluded.
            int B = prefOne[r - 1] - prefOne[l];

            // H for interval [l, r].
            int H = powBase[B];

            // Classify chains by the largest selected inner zero z.
            for (int z = l + 1; z < r; ++z) {
                if (pos[z] <= i) continue; // must be a zero

                int onesLeft = prefOne[z - 1] - prefOne[l];
                int a = (z - l - 1) - onesLeft;       // inner zeros left of z
                int b = prefOne[r - 1] - prefOne[z];  // inner ones right of z

                int contribution = P[a + 1][b] - P[a][b];
                if (contribution < 0) contribution += MOD;

                H += contribution;
                if (H >= MOD) H -= MOD;
            }

            // E = n/(n-1) * H.
            int E = (long long)scale * H % MOD;
            sumExpectedAfterFirst += E;
            if (sumExpectedAfterFirst >= MOD) sumExpectedAfterFirst -= MOD;
        }

        // One mandatory first operation, then average over its n possible cuts.
        int answer = (1 + (long long)sumExpectedAfterFirst * invN) % MOD;
        cout << answer << '\n';
    }

    return 0;
}
