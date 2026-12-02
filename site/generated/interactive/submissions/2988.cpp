#include <bits/stdc++.h>
using namespace std;

int n;
vector<vector<char>> cache;

int ask(int l, int r) {
    printf("? %d %d\n", l, r);
    fflush(stdout);
    int ans;
    if (scanf("%d", &ans) != 1) {
        exit(0);
    }
    if (ans == -1) {
        exit(0);
    }
    return ans;
}

int getA(int l, int r) {
    if (l >= r) return 0;
    if (cache[l][r] != -1) return cache[l][r];
    int ans = ask(l + 1, r + 1);
    cache[l][r] = ans;
    return ans;
}

int query_x(int i, int j) {
    int res = 0;
    res ^= getA(i, j);
    res ^= getA(i + 1, j);
    res ^= getA(i, j - 1);
    res ^= getA(i + 1, j - 1);
    return res;
}

bool greater_val(int i, int j) {
    if (i == j) return false;
    if (i < j) {
        return query_x(i, j) == 1;
    } else {
        return query_x(j, i) == 0;
    }
}

int main() {
    if (scanf("%d", &n) != 1) return 0;
    if (n == 1) {
        printf("! 1\n");
        fflush(stdout);
        return 0;
    }
    cache.assign(n, vector<char>(n, -1));
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int i, int j) {
        if (i == j) return false;
        return !greater_val(i, j);
    });
    vector<int> ans(n);
    for (int val = 1; val <= n; val++) {
        ans[order[val - 1]] = val;
    }
    printf("! ");
    for (int i = 0; i < n; i++) {
        if (i) printf(" ");
        printf("%d", ans[i]);
    }
    printf("\n");
    fflush(stdout);
    return 0;
}
