#include <bits/stdc++.h>
using namespace std;

const int MAXN = 30005;
int n;
vector<int> children[MAXN];
int depthArr[MAXN];
int max_depth = 0;

void dfs_depth(int u, int dep) {
    depthArr[u] = dep;
    max_depth = max(max_depth, dep);
    for (int v : children[u]) {
        dfs_depth(v, dep + 1);
    }
}

int d;
int L[MAXN], R[MAXN];
int idx = 0;
vector<int> vertexAt;

void dfs_LR(int u) {
    L[u] = INT_MAX;
    R[u] = INT_MIN;
    if (depthArr[u] == d) {
        idx++;
        L[u] = R[u] = idx;
        vertexAt.push_back(u);
    }
    for (int v : children[u]) {
        dfs_LR(v);
        L[u] = min(L[u], L[v]);
        R[u] = max(R[u], R[v]);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cin >> n;
    for (int i = 2; i <= n; i++) {
        int p;
        cin >> p;
        children[p].push_back(i);
    }
    dfs_depth(1, 0);
    int lo = 0, hi = max_depth;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        cout << "? 1 " << mid << endl;
        int ans;
        cin >> ans;
        if (ans == -1) return 0;
        if (ans == 1) hi = mid;
        else lo = mid + 1;
    }
    d = lo;
    if (d == 0) {
        cout << "! 1" << endl;
        return 0;
    }
    vertexAt.push_back(0);
    dfs_LR(1);
    int m = idx;
    vector<bool> inCand(m + 1, true);
    vector<int> pref(idx + 1, 0);
    while (m > 1) {
        pref[0] = 0;
        for (int i = 1; i <= idx; i++) {
            pref[i] = pref[i-1] + (inCand[i] ? 1 : 0);
        }
        int best_a = -1;
        int best_max = m + 1;
        for (int u = 1; u <= n; u++) {
            if (L[u] > R[u]) continue;
            int c = pref[R[u]] - pref[L[u]-1];
            if (c == 0 || c == m) continue;
            int cur = max(c, m - c);
            if (cur < best_max) {
                best_max = cur;
                best_a = u;
                if (cur == (m + 1) / 2) break;
            }
        }
        int u = best_a;
        int k = d - depthArr[u];
        cout << "? " << u << " " << k << endl;
        int ans;
        cin >> ans;
        if (ans == -1) return 0;
        if (ans == 1) {
            for (int i = 1; i <= idx; i++) {
                if (inCand[i] && !(L[u] <= i && i <= R[u])) {
                    inCand[i] = false;
                    m--;
                }
            }
        } else {
            for (int i = L[u]; i <= R[u]; i++) {
                if (inCand[i]) {
                    inCand[i] = false;
                    m--;
                }
            }
        }
    }
    for (int i = 1; i <= idx; i++) {
        if (inCand[i]) {
            cout << "! " << vertexAt[i] << endl;
            return 0;
        }
    }
    return 0;
}
