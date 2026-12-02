#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    int k;
    cin >> k;
    if (k == -1) return 0;
    if (k == 1) return 0;

    // Phase A: make all wheels display distinct symbols (k = n)
    while (k < n) {
        for (int i = 1; i <= n; i++) {
            if (k == n) break;
            int k_start = k;
            bool increased = false;

            // Try to move wheel i to an empty site by rotating +1 repeatedly.
            for (int step = 1; step <= n - 1; step++) {
                cout << i << " 1" << endl;
                cin >> k;
                if (k == -1) return 0;
                if (k == 1) return 0;
                if (k > k_start) {
                    increased = true;
                    break;
                }
            }

            if (!increased) {
                // Wheel i was unique; restore it by moving +1 once.
                cout << i << " 1" << endl;
                cin >> k;
                if (k == -1) return 0;
                if (k == 1) return 0;
            }
        }
    }

    // Phase B: all wheels are distinct (k = n). Use wheel 1 to create a unique empty site.
    cout << 1 << " 1" << endl;
    cin >> k;
    if (k == -1) return 0;
    if (k == 1) return 0;

    vector<int> r(n + 1);

    for (int i = 2; i <= n; i++) {
        int k_start = k;
        int max_k = -1;
        vector<int> high_t;

        // Scan wheel i through all n positions.
        for (int t = 1; t <= n - 1; t++) {
            cout << i << " 1" << endl;
            cin >> k;
            if (k == -1) return 0;
            if (k == 1) return 0;

            if (k > max_k) {
                max_k = k;
                high_t.clear();
                high_t.push_back(t);
            } else if (k == max_k) {
                high_t.push_back(t);
            }
        }

        // Include t = 0 if it is also a high site.
        if (k_start == max_k) {
            high_t.push_back(0);
        }

        int r_i;
        bool has_zero = false;
        for (int t : high_t) if (t == 0) has_zero = true;

        if (has_zero) {
            int other = -1;
            for (int t : high_t) if (t != 0) other = t;
            r_i = (n - other) % n;
        } else {
            r_i = (n - high_t[0]) % n;
        }

        r[i] = r_i;

        // Restore wheel i to its original position.
        cout << i << " 1" << endl;
        cin >> k;
        if (k == -1) return 0;
        if (k == 1) return 0;
    }

    // Final moves: bring all wheels to the empty site E (relative position 0).
    cout << 1 << " " << (n - 1) % n << endl;
    cin >> k;
    if (k == -1) return 0;
    if (k == 1) return 0;

    for (int i = 2; i <= n; i++) {
        int rot = (n - r[i]) % n;
        if (rot != 0) {
            cout << i << " " << rot << endl;
            cin >> k;
            if (k == -1) return 0;
            if (k == 1) return 0;
        }
    }

    return 0;
}
