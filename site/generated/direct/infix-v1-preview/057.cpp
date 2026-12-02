#include <bits/stdc++.h>
using namespace std;

const int MOD = 998244353;
const int MAXN = 1000000;

vector<long long> fact(MAXN + 1), invfact(MAXN + 1);

long long modpow(long long a, long long e) {
    long long res = 1;
    while (e) {
        if (e & 1) res = res * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return res;
}

void precompute() {
    fact[0] = 1;
    for (int i = 1; i <= MAXN; i++) fact[i] = fact[i-1] * i % MOD;
    invfact[MAXN] = modpow(fact[MAXN], MOD - 2);
    for (int i = MAXN; i >= 1; i--) invfact[i-1] = invfact[i] * i % MOD;
}

inline int C(int x, int m) {
    if (x < m) return 0;
    return fact[x] * invfact[m] % MOD * invfact[x-m] % MOD;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(0);
    precompute();
    int T;
    cin >> T;
    while (T--) {
        int n, k;
        cin >> n >> k;
        vector<int> par(n + 1, 0);
        for (int i = 2; i <= n; i++) cin >> par[i];
        if (k == 1) {
            cout << n % MOD << '\n';
            continue;
        }
        if (k == 2) {
            cout << (long long)n * (n - 1) % MOD << '\n';
            continue;
        }
        int m = k - 1;
        // Build children CSR
        vector<int> outdeg(n + 1, 0);
        for (int i = 2; i <= n; i++) outdeg[par[i]]++;
        vector<int> start(n + 2, 0);
        start[1] = 0;
        for (int i = 2; i <= n; i++) start[i] = start[i-1] + outdeg[i-1];
        start[n+1] = n - 1;
        vector<int> children(n - 1);
        vector<int> cur = start;
        for (int i = 2; i <= n; i++) {
            children[cur[par[i]]++] = i;
        }
        // Compute L (height of subtree)
        vector<int> L(n + 1, 0);
        for (int v = n; v >= 1; v--) {
            for (int idx = start[v]; idx < start[v+1]; idx++) {
                int c = children[idx];
                if (L[c] + 1 > L[v]) L[v] = L[c] + 1;
            }
        }
        // Compute cnt_sub (distance distribution within subtree)
        long long total_cnt_size_ll = 0;
        for (int v = 1; v <= n; v++) total_cnt_size_ll += L[v] + 1;
        int total_cnt_size = (int)total_cnt_size_ll;
        vector<int> cnt_sub(total_cnt_size);
        vector<int> offset_cnt(n + 1);
        int cur_off = 0;
        for (int v = 1; v <= n; v++) {
            offset_cnt[v] = cur_off;
            cur_off += L[v] + 1;
        }
        for (int v = n; v >= 1; v--) {
            cnt_sub[offset_cnt[v]] = 1;
            for (int idx = start[v]; idx < start[v+1]; idx++) {
                int c = children[idx];
                int* sub_c = &cnt_sub[offset_cnt[c]];
                int* sub_v = &cnt_sub[offset_cnt[v] + 1];
                for (int d = 0; d <= L[c]; d++) {
                    sub_v[d] += sub_c[d];
                }
            }
        }
        // Compute up_size for non-leaf nodes
        vector<int> up_size(n + 1, 0);
        up_size[1] = 0;
        for (int v = 1; v <= n; v++) {
            if (L[v] == 0) continue;
            int maxL_v = 0;
            for (int idx = start[v]; idx < start[v+1]; idx++) {
                int c = children[idx];
                if (L[c] > maxL_v) maxL_v = L[c];
            }
            for (int idx = start[v]; idx < start[v+1]; idx++) {
                int c = children[idx];
                if (L[c] == 0) {
                    up_size[c] = 0;
                } else {
                    up_size[c] = max( up_size[v] + 1, max( maxL_v + 3, L[c] + 3 ) );
                }
            }
        }
        // Allocate up_flat
        long long total_up_size_ll = 0;
        for (int v = 2; v <= n; v++) if (L[v] > 0) total_up_size_ll += up_size[v];
        int total_up_size = (int)total_up_size_ll;
        vector<int> up_flat(total_up_size);
        vector<int> up_offset(n + 1, -1);
        int cur_up = 0;
        for (int v = 2; v <= n; v++) {
            if (L[v] > 0) {
                up_offset[v] = cur_up;
                cur_up += up_size[v];
            }
        }
        // Answer for root
        long long ans = 0;
        for (int d = 0; d <= L[1]; d++) {
            ans = (ans + C(cnt_sub[offset_cnt[1] + d], m)) % MOD;
        }
        // Temporary arrays
        vector<int> total_sub, base;
        for (int v = 1; v <= n; v++) {
            if (L[v] == 0) continue;
            int maxL_v = 0;
            for (int idx = start[v]; idx < start[v+1]; idx++) {
                int c = children[idx];
                if (L[c] > maxL_v) maxL_v = L[c];
            }
            total_sub.resize(maxL_v + 1);
            fill(total_sub.begin(), total_sub.end(), 0);
            for (int idx = start[v]; idx < start[v+1]; idx++) {
                int c = children[idx];
                int* sub_c = &cnt_sub[offset_cnt[c]];
                for (int d = 0; d <= L[c]; d++) {
                    total_sub[d] += sub_c[d];
                }
            }
            int B = max( up_size[v] + 1, maxL_v + 3 );
            base.resize(B);
            fill(base.begin(), base.end(), 0);
            for (int d = 1; d < B; d++) {
                int val = (d == 1 ? 1 : 0);
                if (d - 1 < up_size[v]) {
                    val += up_flat[up_offset[v] + d - 1];
                }
                if (d - 2 >= 0 && d - 2 <= maxL_v) {
                    val += total_sub[d - 2];
                }
                base[d] = val;
            }
            int leaf_count = 0;
            for (int idx = start[v]; idx < start[v+1]; idx++) {
                int c = children[idx];
                if (L[c] == 0) {
                    leaf_count++;
                } else {
                    int up_c_size = up_size[c];
                    int* up_c = up_flat.data() + up_offset[c];
                    for (int d = 1; d < up_c_size; d++) {
                        int val = 0;
                        if (d < B) val += base[d];
                        if (d >= 2 && d - 2 <= L[c]) {
                            val -= cnt_sub[offset_cnt[c] + d - 2];
                        }
                        up_c[d] = val;
                    }
                    int max_d = max(L[c], up_c_size - 1);
                    for (int d = 0; d <= max_d; d++) {
                        int cnt = 0;
                        if (d <= L[c]) cnt += cnt_sub[offset_cnt[c] + d];
                        if (d < up_c_size) cnt += up_c[d];
                        ans = (ans + C(cnt, m)) % MOD;
                    }
                }
            }
            if (leaf_count > 0) {
                long long leaf_ans = 0;
                leaf_ans = (leaf_ans + C(1, m)) % MOD;
                leaf_ans = (leaf_ans + C(base[1], m)) % MOD;
                if (B > 2) {
                    int cnt2 = base[2] - 1;
                    leaf_ans = (leaf_ans + C(cnt2, m)) % MOD;
                }
                for (int d = 3; d < B; d++) {
                    leaf_ans = (leaf_ans + C(base[d], m)) % MOD;
                }
                ans = (ans + (long long)leaf_count * leaf_ans) % MOD;
            }
        }
        cout << ans % MOD << '\n';
    }
    return 0;
}
