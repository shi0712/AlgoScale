#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        if (!(cin >> u >> v)) return 0;
    }

    auto query_sum = [&](const vector<int>& nodes) -> long long {
        cout << "? 1 " << nodes.size();
        for (int u : nodes) cout << ' ' << u;
        cout << endl;
        long long res;
        if (!(cin >> res)) exit(0);
        return res;
    };

    auto toggle = [&](int u) {
        cout << "? 2 " << u << endl;
    };

    int m = 1;
    while ((1 << (m + 1)) - 1 <= n) ++m;

    vector<int> a(n + 1, 0);
    long long v = query_sum({1});
    long long C = 0;

    if (v == 1 || v == -1) {
        a[1] = static_cast<int>(v);
        C = v;
    } else if (v == 2 || v == -2) {
        toggle(1);
        a[1] = static_cast<int>(-v / 2);
        C = 0;
    } else {
        C = 0;
    }

    for (int start = 2; start <= n; start += m) {
        int b = min(m, n - start + 1);
        vector<int> nodes;
        nodes.reserve((1 << b) - 1);
        for (int j = 0; j < b; ++j) {
            int cnt = 1 << j;
            for (int c = 0; c < cnt; ++c) {
                nodes.push_back(start + j);
            }
        }
        long long S = query_sum(nodes);
        long long X = (S - (C - 1) * ((1LL << b) - 1)) / 2;
        for (int j = 0; j < b; ++j) {
            a[start + j] = ((X >> j) & 1) ? 1 : -1;
        }
    }

    if (v == 0) {
        toggle(1);
        long long v2 = query_sum({1});
        a[1] = static_cast<int>(v2 / 2);
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) cout << ' ' << a[i];
    cout << endl;

    return 0;
}
