#include <iostream>
#include <vector>

using namespace std;

static constexpr int MOD = 998244353;
static constexpr int MAXN = 2005;

int P[MAXN][MAXN]; // P[A][H] = sum_{D=0}^{H-1} W(A, D)
int row_sum[MAXN];

long long mod_pow(long long base, long long exp) {
    long long res = 1;
    base %= MOD;
    while (exp > 0) {
        if (exp & 1) res = res * base % MOD;
        base = base * base % MOD;
        exp >>= 1;
    }
    return res;
}

void solve() {
    int n;
    cin >> n;
    vector<int> p(n + 1);
    bool sorted = true;
    for (int i = 1; i <= n; ++i) {
        cin >> p[i];
        if (p[i] != i) sorted = false;
    }
    if (sorted) {
        cout << 0 << '\n';
        return;
    }

    long long inv_n = mod_pow(n, MOD - 2);
    long long c = mod_pow(n - 1, MOD - 2);

    for (int d = 0; d < n; ++d) {
        row_sum[d] = 0;
    }

    // Compute W(A, D) and column prefix sums P[A][D + 1] for A + D <= n - 2
    for (int a = 0; a <= n - 2; ++a) {
        int col_sum = 0;
        int max_d = n - 2 - a;
        for (int d = 0; d <= max_d; ++d) {
            int w;
            if (a == 0 && d == 0) {
                w = static_cast<int>(n * c % MOD);
            } else {
                int s = row_sum[d] + col_sum;
                if (s >= MOD) s -= MOD;
                w = static_cast<int>(s * c % MOD);
            }
            col_sum += w;
            if (col_sum >= MOD) col_sum -= MOD;
            P[a][d + 1] = col_sum;

            row_sum[d] += w;
            if (row_sum[d] >= MOD) row_sum[d] -= MOD;
        }
    }

    // Maintain sorted prefix q[0..i1-1] and accumulate E_{U(i1)}(0, 0)
    vector<int> q(n);
    int total_e = 0;
    for (int i1 = 1; i1 <= n - 1; ++i1) {
        int x = p[i1];
        int idx = i1 - 1;
        while (idx > 0 && q[idx - 1] > x) {
            q[idx] = q[idx - 1];
            --idx;
        }
        q[idx] = x;

        for (int k = 1; k <= i1; ++k) {
            total_e += P[i1 - k][q[k - 1] - k];
            if (total_e >= MOD) total_e -= MOD;
        }
    }

    long long ans = (1 + total_e * inv_n) % MOD;
    cout << ans << '\n';
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    if (cin >> T) {
        while (T--) {
            solve();
        }
    }
    return 0;
}
