#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<vector<int>> layers;
    layers.push_back({1});
    vector<int> parent(n + 1, -1);
    vector<bool> in_layer(n + 1, false);
    in_layer[1] = true;

    int d = 0;
    while (d < (int)layers.size()) {
        vector<int>& L = layers[d];
        int s = L.size();
        if (s == 0) break;

        // Number of bits to represent integers 1..s (s >= 1)
        int m = 32 - __builtin_clz(s); // floor(log2(s)) + 1

        vector<string> responses(m);
        for (int b = 0; b < m; ++b) {
            vector<int> d_arr(n + 1, 0);
            for (int i = 0; i < s; ++i) {
                int code = i + 1; // codes 1..s
                if ((code >> b) & 1) {
                    d_arr[L[i]] = 1;
                }
            }
            cout << "?";
            for (int i = 1; i <= n; ++i) {
                cout << ' ' << d_arr[i];
            }
            cout << endl;
            cout.flush();

            string res;
            if (!(cin >> res)) return 0;
            if (res == "-1" || (int)res.size() != n) return 0;
            responses[b] = res;
        }

        vector<int> next_layer;
        for (int v = 1; v <= n; ++v) {
            if (in_layer[v]) continue;
            int pattern = 0;
            for (int b = 0; b < m; ++b) {
                if (responses[b][v - 1] == '1') {
                    pattern |= (1 << b);
                }
            }
            if (pattern == 0) continue;
            if (pattern < 1 || pattern > s) continue; // should not happen
            int p_idx = pattern - 1;
            int p = L[p_idx];
            parent[v] = p;
            next_layer.push_back(v);
            in_layer[v] = true;
        }
        layers.push_back(next_layer);
        ++d;
    }

    cout << "!" << endl;
    for (int v = 2; v <= n; ++v) {
        if (parent[v] != -1) {
            cout << parent[v] << ' ' << v << endl;
        }
    }
    cout.flush();
    return 0;
}
