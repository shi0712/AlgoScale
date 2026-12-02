#include <bits/stdc++.h>
using namespace std;

int n;
int W;
vector<signed char> cache;

int query(int l, int r) {
    if (l >= r) return 0;
    int idx = l * W + r;
    if (cache[idx] != -1) return cache[idx];
    printf("? %d %d\n", l, r);
    fflush(stdout);
    int x;
    if (scanf("%d", &x) != 1) exit(0);
    if (x == -1) exit(0);
    cache[idx] = (signed char)x;
    return x;
}

bool is_greater(int i, int j) {
    if (i == j) return false;
    if (i > j) return !is_greater(j, i);
    int c = query(i, j) ^ query(i + 1, j) ^ query(i, j - 1) ^ query(i + 1, j - 1);
    return c == 1;
}

int main() {
    if (scanf("%d", &n) != 1) return 0;
    W = n + 2;
    cache.assign(W * W, -1);

    vector<int> idx(n + 1);
    iota(idx.begin(), idx.end(), 0);

    function<void(int, int)> msort = [&](int l, int r) {
        if (l >= r) return;
        int m = (l + r) / 2;
        msort(l, m);
        msort(m + 1, r);
        vector<int> temp(r - l + 1);
        int i = l, j = m + 1, k = 0;
        while (i <= m && j <= r) {
            if (is_greater(idx[j], idx[i])) {
                temp[k++] = idx[i++];
            } else {
                temp[k++] = idx[j++];
            }
        }
        while (i <= m) temp[k++] = idx[i++];
        while (j <= r) temp[k++] = idx[j++];
        for (int t = 0; t < k; t++) idx[l + t] = temp[t];
    };

    msort(1, n);

    vector<int> ans(n + 1);
    for (int r = 1; r <= n; r++) {
        ans[idx[r]] = r;
    }

    printf("! ");
    for (int i = 1; i <= n; i++) {
        printf("%d%c", ans[i], i == n ? '\n' : ' ');
    }
    fflush(stdout);
    return 0;
}
