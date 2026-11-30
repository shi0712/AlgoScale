#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    long long max_val = 0;
    for (int i = 1; i <= n; ++i) {
        cout << "? " << i << " " << i << "\n";
        cout.flush();
        long long val;
        cin >> val;
        if (val == -1) return 0; // judge signals error/termination
        max_val = max(max_val, val);
    }

    cout << "! " << max_val << "\n";
    cout.flush();
    return 0;
}
