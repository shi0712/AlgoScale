#include <bits/stdc++.h>
using namespace std;

int ask(int i, int j, int k) {
    cout << "? " << i << ' ' << j << ' ' << k << endl;
    int x;
    if (!(cin >> x)) exit(0);
    if (x == -1) exit(0);
    return x;
}

// Given four distinct indices a,b,c,d with exactly one zero among them,
// returns a pair of indices that contains the zero.
pair<int,int> find_zero_4(int a, int b, int c, int d) {
    // D1 = range(a,c,d)  (omits b)
    // D2 = range(a,b,d)  (omits c)
    // D3 = range(a,b,c)  (omits d)
    int A = ask(a, c, d);
    int B = ask(a, b, d);
    int C = ask(a, b, c);

    int M = max({A, B, C});
    int cnt = (A == M) + (B == M) + (C == M);

    if (cnt == 3) {
        // The missing D0 is the unique non-maximum, so a is the zero.
        return {a, b};
    }
    if (cnt == 2) {
        // The zero is either a or the unique non-maximum observed index.
        if (A < M) return {a, b};
        if (B < M) return {a, c};
        return {a, d};
    }
    // cnt == 1: the missing D0 is a maximum, so the zero is one of the
    // two observed non-maximum indices.
    vector<int> v;
    if (A < M) v.push_back(b);
    if (B < M) v.push_back(c);
    if (C < M) v.push_back(d);
    return {v[0], v[1]};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    if (n == -1) return 0;

    vector<pair<int,int>> nodes;

    if (n % 2 == 0) {
        for (int i = 1; i <= n; i += 2) {
            nodes.push_back({i, i + 1});
        }
        while (nodes.size() > 1) {
            auto p1 = nodes.back(); nodes.pop_back();
            auto p2 = nodes.back(); nodes.pop_back();
            nodes.push_back(find_zero_4(p1.first, p1.second, p2.first, p2.second));
        }
        cout << "! " << nodes[0].first << ' ' << nodes[0].second << endl;
    } else {
        for (int i = 1; i <= n - 1; i += 2) {
            nodes.push_back({i, i + 1});
        }
        while (nodes.size() > 1) {
            auto p1 = nodes.back(); nodes.pop_back();
            auto p2 = nodes.back(); nodes.pop_back();
            nodes.push_back(find_zero_4(p1.first, p1.second, p2.first, p2.second));
        }

        auto P = nodes[0];
        int y = -1;
        for (int i = 1; i <= n - 1; ++i) {
            if (i != P.first && i != P.second) {
                y = i;
                break;
            }
        }

        auto final = find_zero_4(P.first, P.second, y, n);
        cout << "! " << final.first << ' ' << final.second << endl;
    }

    return 0;
}
