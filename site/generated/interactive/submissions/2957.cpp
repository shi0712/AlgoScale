#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
    }

    auto ask1 = [&](int v) -> int {
        cout << "? 1 1 " << v << '\n' << flush;
        int res;
        if (!(cin >> res)) exit(0);
        return res;
    };

    auto flip = [&](int v) -> void {
        cout << "? 2 " << v << '\n' << flush;
    };

    vector<int> final_value(n + 1);

    for (int v = 1; v <= n; ++v) {
        int before = ask1(v);
        flip(v);
        int after = ask1(v);

        int initial_value = (before - after) / 2;
        final_value[v] = -initial_value;
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << final_value[i];
    }
    cout << '\n' << flush;

    return 0;
}
