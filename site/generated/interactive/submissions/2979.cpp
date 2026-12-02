#include <bits/stdc++.h>
using namespace std;

struct DSU {
    vector<int> p, r;
    DSU(int n) {
        p.resize(n + 1);
        r.assign(n + 1, 0);
        for (int i = 1; i <= n; ++i) p[i] = i;
    }
    int find(int x) {
        return p[x] == x ? x : p[x] = find(p[x]);
    }
    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (r[a] < r[b]) swap(a, b);
        p[b] = a;
        if (r[a] == r[b]) ++r[a];
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "! 1" << endl;
        return 0;
    }

    vector<int> deg(n + 1);
    string s(n, '0');

    // Query degrees
    for (int v = 1; v <= n; ++v) {
        s.assign(n, '0');
        s[v - 1] = '1';
        cout << "? " << s << endl;
        int ans;
        cin >> ans;
        if (ans == -1) return 0;
        deg[v] = ans;
    }

    DSU dsu(n);

    // Query all pairs
    for (int u = 1; u <= n; ++u) {
        for (int v = u + 1; v <= n; ++v) {
            s.assign(n, '0');
            s[u - 1] = '1';
            s[v - 1] = '1';
            cout << "? " << s << endl;
            int ans;
            cin >> ans;
            if (ans == -1) return 0;

            // If u and v are in the same component, then either they are adjacent
            // or they share a neighbour, so ans < deg[u] + deg[v].
            // If they are in different components, ans == deg[u] + deg[v].
            if (ans < deg[u] + deg[v]) {
                dsu.unite(u, v);
            }
        }
    }

    int components = 0;
    for (int i = 1; i <= n; ++i) {
        if (dsu.find(i) == i) ++components;
    }

    if (components == 1) {
        cout << "! 1" << endl;
    } else {
        cout << "! 0" << endl;
    }

    return 0;
}
