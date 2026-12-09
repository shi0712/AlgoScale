#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n <= 1) {
        cout << "! 1" << endl;
        return 0;
    }

    unordered_map<string, int> cache;
    auto query = [&](const string& s) -> int {
        auto it = cache.find(s);
        if (it != cache.end()) return it->second;
        cout << "? " << s << endl;
        int res;
        if (!(cin >> res) || res < 0) exit(0);
        cache[s] = res;
        return res;
    };

    auto finish = [&](int ans) {
        cout << "! " << ans << endl;
        exit(0);
    };

    mt19937 rng(42);
    vector<int> perm(n);
    iota(perm.begin(), perm.end(), 0);
    shuffle(perm.begin(), perm.end(), rng);

    int start_v = perm[0];
    vector<int> order(perm.begin() + 1, perm.end());
    int m = n - 1;

    string C(n, '0');
    C[start_v] = '1';
    int c_size = 1;

    vector<bool> in_C(n, false);
    in_C[start_v] = true;

    int qC = query(C);
    if (qC == 0) finish(0);
    if (qC == n - c_size) finish(1);

    auto make_str = [&](int l, int r, const string& base) -> pair<string, int> {
        string s = base;
        int cnt = 0;
        for (int i = l; i <= r; ++i) {
            int v = order[i];
            if (!in_C[v]) {
                s[v] = '1';
                ++cnt;
            }
        }
        return {s, cnt};
    };

    string zeros(n, '0');

    while (c_size < n) {
        int l = 0, r = m - 1;
        int min_delta = 2;

        while (true) {
            int cnt_all = 0;
            int last_v = -1;
            for (int i = l; i <= r; ++i) {
                if (!in_C[order[i]]) {
                    ++cnt_all;
                    last_v = order[i];
                }
            }
            if (cnt_all == 1) {
                in_C[last_v] = true;
                C[last_v] = '1';
                ++c_size;
                break;
            }

            int mid = (l + r) / 2;
            auto [sL, cntL] = make_str(l, mid, zeros);
            if (cntL == 0) {
                l = mid + 1;
                continue;
            }
            int cntR = cnt_all - cntL;
            if (cntR == 0) {
                r = mid;
                continue;
            }

            int qL = query(sL);
            if (qL == 0) finish(0);

            string sCL = C;
            for (int i = l; i <= mid; ++i) {
                int v = order[i];
                if (!in_C[v]) sCL[v] = '1';
            }
            int qCL = query(sCL);
            if (qCL == 0) finish(0);

            int d1 = qC + qL - qCL;
            if (d1 >= 2) {
                r = mid;
                min_delta = 2;
            } else if (d1 == 1) {
                if (min_delta == 2) {
                    l = mid + 1;
                    min_delta = 1;
                } else {
                    r = mid;
                    min_delta = 1;
                }
            } else {
                l = mid + 1;
            }
        }

        if (c_size == n) finish(1);
        qC = query(C);
        if (qC == 0) finish(0);
        if (qC == n - c_size) finish(1);
    }

    finish(1);
    return 0;
}
