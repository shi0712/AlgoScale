#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<pair<int, int>> edges;

    for (int i = 1; i <= n; ++i) {
        vector<int> d(n + 1, 0);
        d[i] = 1;

        cout << "?";
        for (int j = 1; j <= n; ++j) {
            cout << " " << d[j];
        }
        cout << endl;

        string res;
        cin >> res;

        for (int j = 1; j <= n; ++j) {
            if (i < j && res[j - 1] == '1') {
                edges.push_back({i, j});
            }
        }
    }

    cout << "!" << endl;
    for (auto &e : edges) {
        cout << e.first << " " << e.second << endl;
    }

    return 0;
}
