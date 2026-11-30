#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    for (int i = 0; i < n - 1; i++) {
        int u, v;
        cin >> u >> v;
    }

    auto ask_sum = [&](const vector<int>& nodes) -> long long {
        cout << "? 1 " << nodes.size();
        for (int u : nodes) cout << ' ' << u;
        cout << "\n" << flush;
        long long res;
        if (!(cin >> res)) exit(0);
        if (res == -1) exit(0);
        return res;
    };

    auto ask_toggle = [&](int u) {
        cout << "? 2 " << u << "\n" << flush;
    };

    long long x = ask_sum({1});

    if (x % 2 != 0) {  // root is 1
        int v1 = static_cast<int>(x);
        vector<int> ans(n + 1);
        ans[1] = v1;
        for (int i = 2; i <= n; i++) {
            long long y = ask_sum({i});
            ans[i] = static_cast<int>(y - v1);
        }
        cout << "!";
        for (int i = 1; i <= n; i++) cout << ' ' << ans[i];
        cout << "\n" << flush;
        return 0;
    } else {  // root is not 1
        ask_toggle(1);
        long long x2 = ask_sum({1});
        long long v1_init = (x - x2) / 2;
        long long c1 = -v1_init;
        long long c_r = x2 - c1;  // current value of the root

        vector<long long> f(n + 1);
        f[1] = x2;
        for (int i = 2; i <= n; i++) {
            f[i] = ask_sum({i});
        }

        vector<int> C;
        for (int i = 2; i <= n; i++) {
            if (f[i] == c_r) C.push_back(i);
        }

        vector<int> ans(n + 1, 0);
        ans[1] = static_cast<int>(c1);
        for (int i = 2; i <= n; i++) {
            if (f[i] != c_r) {
                ans[i] = static_cast<int>(f[i] - x2);
            }
        }

        int r = -1;
        vector<int> toggled;
        for (int i : C) {
            ask_toggle(i);
            toggled.push_back(i);
            long long new_x2 = ask_sum({1});
            if (new_x2 != x2) {
                r = i;
                x2 = new_x2;
                break;
            }
        }

        for (int i : C) {
            if (i == r) {
                ans[i] = static_cast<int>(-c_r);
            } else {
                bool is_toggled = false;
                for (int t : toggled) if (t == i) { is_toggled = true; break; }
                if (is_toggled) {
                    ans[i] = static_cast<int>(c1);
                } else {
                    ans[i] = static_cast<int>(-c1);
                }
            }
        }

        cout << "!";
        for (int i = 1; i <= n; i++) cout << ' ' << ans[i];
        cout << "\n" << flush;
        return 0;
    }
}
