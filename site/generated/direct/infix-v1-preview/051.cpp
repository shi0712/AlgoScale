#include <bits/stdc++.h>
using namespace std;

const int MOD = 1000000007;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n, Q;
    cin >> n >> Q;
    string s;
    cin >> s;
    
    vector<int> type(n);
    int m = 0;
    for (int i = 0; i < n; ++i) {
        if (s[i] == '?') {
            type[i] = -1;
            m++;
        } else if (s[i] == 'a') {
            type[i] = 0;
        } else if (s[i] == 'b') {
            type[i] = 1;
        } else {
            type[i] = 2;
        }
    }
    
    int sz = m + 1;
    int total_size = sz * sz;
    vector<int> dp0(total_size, 0), dp1(total_size, 0), dp2(total_size, 0);
    vector<int> ndp0(total_size, 0), ndp1(total_size, 0), ndp2(total_size, 0);
    
    int q = 0;
    if (n > 0) {
        if (type[0] == -1) {
            dp0[1 * sz + 0] = 1;
            dp1[0 * sz + 1] = 1;
            dp2[0 * sz + 0] = 1;
            q = 1;
        } else {
            int f = type[0];
            if (f == 0) dp0[0] = 1;
            else if (f == 1) dp1[0] = 1;
            else dp2[0] = 1;
            q = 0;
        }
    }
    
    for (int pos = 1; pos < n; ++pos) {
        if (type[pos] == -1) {
            int q_new = q + 1;
            for (int i = 0; i <= q_new; ++i) {
                int base = i * sz;
                int max_j = q_new - i;
                // ndp0
                if (i > 0) {
                    int* ndp0_ptr = &ndp0[base];
                    int* dp1_ptr = &dp1[base - sz];
                    int* dp2_ptr = &dp2[base - sz];
                    for (int j = 0; j <= max_j; ++j) {
                        int val = dp1_ptr[j] + dp2_ptr[j];
                        if (val >= MOD) val -= MOD;
                        ndp0_ptr[j] = val;
                    }
                } else {
                    int* ndp0_ptr = &ndp0[base];
                    for (int j = 0; j <= max_j; ++j) {
                        ndp0_ptr[j] = 0;
                    }
                }
                // ndp1
                {
                    int* ndp1_ptr = &ndp1[base];
                    ndp1_ptr[0] = 0;
                    int* dp0_ptr = &dp0[base];
                    int* dp2_ptr = &dp2[base];
                    for (int j = 1; j <= max_j; ++j) {
                        int val = dp0_ptr[j-1] + dp2_ptr[j-1];
                        if (val >= MOD) val -= MOD;
                        ndp1_ptr[j] = val;
                    }
                }
                // ndp2
                {
                    int limit = min(max_j, q - i);
                    int* ndp2_ptr = &ndp2[base];
                    int* dp0_ptr = &dp0[base];
                    int* dp1_ptr = &dp1[base];
                    for (int j = 0; j <= limit; ++j) {
                        int val = dp0_ptr[j] + dp1_ptr[j];
                        if (val >= MOD) val -= MOD;
                        ndp2_ptr[j] = val;
                    }
                    for (int j = limit + 1; j <= max_j; ++j) {
                        ndp2_ptr[j] = 0;
                    }
                }
            }
            swap(dp0, ndp0);
            swap(dp1, ndp1);
            swap(dp2, ndp2);
            q = q_new;
        } else {
            int f = type[pos];
            if (f == 0) {
                for (int i = 0; i <= q; ++i) {
                    int base = i * sz;
                    int max_j = q - i;
                    int* ndp0_ptr = &ndp0[base];
                    int* ndp1_ptr = &ndp1[base];
                    int* ndp2_ptr = &ndp2[base];
                    int* dp1_ptr = &dp1[base];
                    int* dp2_ptr = &dp2[base];
                    for (int j = 0; j <= max_j; ++j) {
                        int val = dp1_ptr[j] + dp2_ptr[j];
                        if (val >= MOD) val -= MOD;
                        ndp0_ptr[j] = val;
                        ndp1_ptr[j] = 0;
                        ndp2_ptr[j] = 0;
                    }
                }
            } else if (f == 1) {
                for (int i = 0; i <= q; ++i) {
                    int base = i * sz;
                    int max_j = q - i;
                    int* ndp0_ptr = &ndp0[base];
                    int* ndp1_ptr = &ndp1[base];
                    int* ndp2_ptr = &ndp2[base];
                    int* dp0_ptr = &dp0[base];
                    int* dp2_ptr = &dp2[base];
                    for (int j = 0; j <= max_j; ++j) {
                        int val = dp0_ptr[j] + dp2_ptr[j];
                        if (val >= MOD) val -= MOD;
                        ndp1_ptr[j] = val;
                        ndp0_ptr[j] = 0;
                        ndp2_ptr[j] = 0;
                    }
                }
            } else { // f == 2
                for (int i = 0; i <= q; ++i) {
                    int base = i * sz;
                    int max_j = q - i;
                    int* ndp0_ptr = &ndp0[base];
                    int* ndp1_ptr = &ndp1[base];
                    int* ndp2_ptr = &ndp2[base];
                    int* dp0_ptr = &dp0[base];
                    int* dp1_ptr = &dp1[base];
                    for (int j = 0; j <= max_j; ++j) {
                        int val = dp0_ptr[j] + dp1_ptr[j];
                        if (val >= MOD) val -= MOD;
                        ndp2_ptr[j] = val;
                        ndp0_ptr[j] = 0;
                        ndp1_ptr[j] = 0;
                    }
                }
            }
            swap(dp0, ndp0);
            swap(dp1, ndp1);
            swap(dp2, ndp2);
        }
    }
    
    // Compute F and rowPref
    vector<int> F(total_size, 0);
    vector<int> rowPref(total_size, 0);
    for (int i = 0; i <= m; ++i) {
        int base = i * sz;
        int sum_row = 0;
        int max_j = m - i;
        for (int j = 0; j <= m; ++j) {
            int idx = base + j;
            int val = 0;
            if (j <= max_j) {
                val = dp0[idx];
                val += dp1[idx];
                if (val >= MOD) val -= MOD;
                val += dp2[idx];
                if (val >= MOD) val -= MOD;
            }
            F[idx] = val;
            if (j <= max_j) {
                sum_row += val;
                if (sum_row >= MOD) sum_row -= MOD;
            }
            rowPref[idx] = sum_row;
        }
    }
    
    // Compute 2D prefix P in F
    for (int i = 0; i <= m; ++i) {
        int base = i * sz;
        for (int j = 0; j <= m; ++j) {
            int idx = base + j;
            int val = F[idx];
            if (i > 0) {
                val += F[(i-1)*sz + j];
                if (val >= MOD) val -= MOD;
            }
            if (j > 0) {
                val += F[base + j - 1];
                if (val >= MOD) val -= MOD;
            }
            if (i > 0 && j > 0) {
                val -= F[(i-1)*sz + j - 1];
                if (val < 0) val += MOD;
            }
            F[idx] = val;
        }
    }
    
    // Answer queries
    for (int qq = 0; qq < Q; ++qq) {
        int x, y, z;
        cin >> x >> y >> z;
        if (x > m) x = m;
        if (y > m) y = m;
        if (z > m) z = m;
        int T = m - z;
        if (T < 0) T = 0;
        int total = F[x * sz + y];
        int sub = 0;
        int T1 = T - 1;
        int max_i = min(x, T1);
        for (int i = 0; i <= max_i; ++i) {
            int max_j = T1 - i;
            if (max_j > y) max_j = y;
            sub += rowPref[i * sz + max_j];
            if (sub >= MOD) sub -= MOD;
        }
        int ans = total - sub;
        if (ans < 0) ans += MOD;
        cout << ans << '\n';
    }
    
    return 0;
}
