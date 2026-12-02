#include <bits/stdc++.h>
using namespace std;

int n;

vector<int> ask(const vector<int>& d) {
    cout << "?";
    for (int i = 0; i < n; ++i) cout << ' ' << d[i];
    cout << endl;
    string s;
    if (!(cin >> s)) exit(0);
    vector<int> res(n);
    for (int i = 0; i < n; ++i) res[i] = s[i] - '0';
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    vector<char> assigned(n, 0);
    vector<int> parent(n, -1);

    int root = 0;
    assigned[root] = 1;
    int known = 1;
    vector<int> cur = {root};

    while (known < n) {
        int m = (int)cur.size();

        if (m == 1) {
            int p = cur[0];
            vector<int> d(n, 0);
            d[p] = 1;
            vector<int> resp = ask(d);

            vector<int> nxt;
            for (int v = 0; v < n; ++v) {
                if (!assigned[v] && resp[v]) {
                    assigned[v] = 1;
                    parent[v] = p;
                    ++known;
                    nxt.push_back(v);
                }
            }
            cur.swap(nxt);
        } else {
            int q = 0;
            while ((1 << q) <= m) ++q;

            vector<int> seen(n, 0), mask(n, 0);
            vector<int> nxt;

            for (int bit = 0; bit < q; ++bit) {
                vector<int> d(n, 0);
                for (int idx = 0; idx < m; ++idx) {
                    int code = idx + 1; // nonzero codes 1..m
                    if ((code >> bit) & 1) d[cur[idx]] = 1;
                }
                vector<int> resp = ask(d);

                for (int v = 0; v < n; ++v) {
                    if (!assigned[v] && resp[v]) {
                        seen[v] = 1;
                        mask[v] |= (1 << bit);
                    }
                }
            }

            for (int v = 0; v < n; ++v) {
                if (!assigned[v] && seen[v]) {
                    int code = mask[v];
                    int p = cur[code - 1];
                    assigned[v] = 1;
                    parent[v] = p;
                    ++known;
                    nxt.push_back(v);
                }
            }
            cur.swap(nxt);
        }
    }

    cout << "!" << '\n';
    for (int v = 0; v < n; ++v) {
        if (parent[v] != -1) {
            cout << v + 1 << ' ' << parent[v] + 1 << '\n';
        }
    }
    cout << endl;
    return 0;
}
