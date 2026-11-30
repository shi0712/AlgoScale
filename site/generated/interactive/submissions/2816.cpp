#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n, k;
    if (!(cin >> n)) return 0;
    cin >> k;

    // Phase 1: make all symbols distinct (k = n)
    for (int i = 2; i <= n && k < n; ++i) {
        while (true) {
            cout << i << " 1\n";
            cout.flush();
            int nk;
            cin >> nk;
            if (nk > k) {
                k = nk;
                break;
            }
            k = nk;
        }
    }

    // Phase 2: make all symbols equal (k = 1)
    while (k > 1) {
        for (int i = 2; i <= n; ++i) {
            while (true) {
                cout << i << " -1\n";
                cout.flush();
                int nk;
                cin >> nk;
                if (nk == 1) return 0;
                if (nk < k) {
                    k = nk;
                    break;
                }
                k = nk;
            }
        }
    }
    return 0;
}
