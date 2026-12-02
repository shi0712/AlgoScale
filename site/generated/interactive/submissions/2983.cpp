#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

const ll NEG_INF = -1000000000000000LL;

int n;
vector<ll> b;
vector<int> pos;
vector<ll> val;
vector<vector<ll>> cache;

ll queryF(int l, int r) {
    if (l > r) return 0;
    if (l == r) return val[l];
    if (cache[l][r] != -1) return cache[l][r];
    printf("? %d %d\n", pos[l], pos[r]);
    fflush(stdout);
    ll res;
    scanf("%lld", &res);
    cache[l][r] = res;
    return res;
}

void solve(int L, int R) {
    if (L > R) return;
    ll S = queryF(L, R);
    int low = L, high = R, s = L;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (queryF(mid, R) == S) {
            s = mid;
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    low = s, high = R;
    int t = R;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (queryF(s, mid) == S) {
            t = mid;
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }
    ll prev_H = queryF(s, s);
    for (int i = s + 1; i <= t; ++i) {
        ll H = queryF(s, i);
        ll gap_sum = H - prev_H - val[i];
        int start_pos = pos[i - 1] + 1;
        if (start_pos < pos[i]) {
            b[start_pos] = gap_sum;
        }
        prev_H = H;
    }
    if (s > L) {
        int start_pos = pos[s - 1] + 1;
        if (start_pos < pos[s]) {
            b[start_pos] = NEG_INF;
        }
    }
    if (t < R) {
        int start_pos = pos[t] + 1;
        if (start_pos < pos[t + 1]) {
            b[start_pos] = NEG_INF;
        }
    }
    solve(L, s - 1);
    solve(t + 1, R);
}

int main() {
    scanf("%d", &n);
    b.assign(n + 1, 0);
    for (int i = 1; i <= n; ++i) {
        printf("? %d %d\n", i, i);
        fflush(stdout);
        ll res;
        scanf("%lld", &res);
        if (res > 0) {
            pos.push_back(i);
            val.push_back(res);
        }
    }
    int m = pos.size();
    if (m == 0) {
        for (int i = 1; i <= n; ++i) {
            printf("%lld%c", 0LL, i == n ? '\n' : ' ');
        }
        fflush(stdout);
        return 0;
    }
    for (int i = 0; i < m; ++i) {
        b[pos[i]] = val[i];
    }
    pos.insert(pos.begin(), 0);
    val.insert(val.begin(), 0);
    cache.assign(m + 2, vector<ll>(m + 2, -1));
    solve(1, m);
    for (int i = 1; i <= n; ++i) {
        printf("%lld%c", b[i], i == n ? '\n' : ' ');
    }
    fflush(stdout);
    return 0;
}
