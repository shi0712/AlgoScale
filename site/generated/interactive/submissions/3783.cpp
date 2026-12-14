#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto finish = [](int answer) {
        cout << "! " << answer << '\n' << flush;
        exit(0);
    };

    if (n <= 1) {
        finish(1);
    }

    auto queryString = [&](const string& s) -> int {
        cout << "? " << s << '\n' << flush;
        int x;
        if (!(cin >> x) || x < 0) {
            exit(0);
        }
        return x;
    };

    auto querySingle = [&](int v) -> int {
        string s(n, '0');
        s[v] = '1';
        return queryString(s);
    };

    auto queryPair = [&](int u, int v) -> int {
        string s(n, '0');
        s[u] = '1';
        s[v] = '1';
        return queryString(s);
    };

    auto querySet = [&](const vector<char>& inSet) -> int {
        string s(n, '0');
        for (int i = 0; i < n; ++i) {
            if (inSet[i]) s[i] = '1';
        }
        return queryString(s);
    };

    vector<int> deg(n);

    // A singleton query returns the degree of its vertex.
    for (int v = 0; v < n; ++v) {
        deg[v] = querySingle(v);
        if (deg[v] == 0) {
            finish(0);
        }
    }

    // Try high-degree vertices first to discover the distance-2 closure faster.
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int a, int b) {
        if (deg[a] != deg[b]) return deg[a] > deg[b];
        return a < b;
    });

    /*
       For distinct u,v, let d_u and d_v be their degrees and let q be
       |N({u,v}) \ {u,v}|. Then

           d_u + d_v - q = 2 * [uv is an edge] + |N(u) ∩ N(v)|.

       Hence this value is positive iff u and v are adjacent or have a
       common neighbor. The graph formed by such pairs has exactly the
       same connected components as G.
    */

    vector<char> visited(n, false);
    vector<int> bfs;
    bfs.reserve(n);

    int root = order[0];
    visited[root] = true;
    bfs.push_back(root);

    int visitedCount = 1;
    size_t head = 0;
    int lastCutCheckedCount = -1;

    while (head < bfs.size()) {
        int u = bfs[head++];

        bool addedAny = false;
        bool addedGuaranteed = false;

        for (int v : order) {
            if (visited[v]) continue;

            bool guaranteedPositive = (deg[u] + deg[v] > n - 2);
            bool positive;

            if (guaranteedPositive) {
                positive = true;
            } else {
                int q = queryPair(u, v);
                int value = deg[u] + deg[v] - q;
                positive = (value > 0);
            }

            if (!positive) continue;

            visited[v] = true;
            bfs.push_back(v);
            ++visitedCount;
            addedAny = true;

            if (visitedCount == n) {
                finish(1);
            }

            if (guaranteedPositive) {
                addedGuaranteed = true;
            } else {
                // If the newly enlarged set has no outside neighbor,
                // it is a complete connected component.
                int cut = querySet(visited);
                if (cut == 0) {
                    finish(0);
                }
                lastCutCheckedCount = visitedCount;
            }
        }

        if (visitedCount == n) {
            finish(1);
        }

        if (addedAny && addedGuaranteed &&
            lastCutCheckedCount != visitedCount) {
            int cut = querySet(visited);
            if (cut == 0) {
                finish(0);
            }
            lastCutCheckedCount = visitedCount;
        }
    }

    // No distance-2 connection to the remaining vertices exists.
    finish(0);
}
