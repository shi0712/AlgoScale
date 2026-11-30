#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    int v;
    cin >> v;

    vector<pair<int, int>> barriers;
    for (int i = 1; i <= n; ++i) {
        for (int j = i; j <= n; ++j) {
            barriers.emplace_back(i, j);
        }
    }
    sort(barriers.begin(), barriers.end(), [](const pair<int, int>& a, const pair<int, int>& b) {
        int lenA = a.second - a.first;
        int lenB = b.second - b.first;
        if (lenA != lenB) return lenA < lenB;
        return a.first < b.first;
    });

    while (v < n) {
        for (auto [i, j] : barriers) {
            cout << i << ' ' << j << endl;
            cout.flush();

            int new_v;
            if (!(cin >> new_v)) return 0;
            if (new_v == -1) return 0;

            if (new_v < v) {
                // flip back
                cout << i << ' ' << j << endl;
                cout.flush();
                if (!(cin >> new_v)) return 0;
                if (new_v == -1) return 0;
                v = new_v;
            } else {
                v = new_v;
                if (v == n) return 0;
            }
        }
    }
    return 0;
}
