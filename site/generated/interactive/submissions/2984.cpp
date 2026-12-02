#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N, M;
    cin >> N >> M;
    int s;
    if (M % 2 == 0) s = M + 1;
    else s = M + 2;
    int k = N / s;
    int rem = N % s;
    int t = 0;
    while (rem + s * t <= 2 * M) {
        t++;
    }
    int num_s = k - t;
    if (num_s < 0) num_s = 0;
    int last_size = rem + s * t;
    vector<vector<int>> comps;
    int cur = 1;
    for (int i = 0; i < num_s; i++) {
        vector<int> comp;
        for (int j = 0; j < s; j++) {
            comp.push_back(cur++);
        }
        comps.push_back(comp);
    }
    if (last_size > 0) {
        vector<int> comp;
        for (int j = 0; j < last_size; j++) {
            comp.push_back(cur++);
        }
        comps.push_back(comp);
    }
    vector<int> bit(N + 1, -1);
    vector<int> a_i(comps.size(), 0);
    for (int i = 0; i < (int)comps.size(); i++) {
        int root = comps[i][0];
        bit[root] = 0;
        for (int j = 1; j < (int)comps[i].size(); j++) {
            int other = comps[i][j];
            cout << "? " << root << " " << other << endl;
            int resp;
            cin >> resp;
            bit[other] = resp;
            if (resp == 1) a_i[i]++;
        }
    }
    int c = comps.size();
    vector<int> choice(c, -1);
    function<bool(int, int)> dfs = [&](int idx, int remaining) -> bool {
        if (idx == c) {
            return remaining == 0;
        }
        int sz = comps[idx].size();
        int opt0 = a_i[idx];
        int opt1 = sz - a_i[idx];
        if (opt0 <= remaining) {
            if (dfs(idx + 1, remaining - opt0)) {
                choice[idx] = 0;
                return true;
            }
        }
        if (opt1 <= remaining) {
            if (dfs(idx + 1, remaining - opt1)) {
                choice[idx] = 1;
                return true;
            }
        }
        return false;
    };
    dfs(0, M);
    vector<int> ans;
    for (int i = 0; i < c; i++) {
        if (choice[i] == 0) {
            for (int coin : comps[i]) {
                if (bit[coin] == 1) ans.push_back(coin);
            }
        } else {
            for (int coin : comps[i]) {
                if (bit[coin] == 0) ans.push_back(coin);
            }
        }
    }
    cout << "!";
    for (int x : ans) cout << " " << x;
    cout << endl;
    return 0;
}
