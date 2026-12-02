#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    if (!(cin >> n)) return 0;

    vector<int> B(n);
    for (int j = 0; j < n; ++j) {
        cout << "? 0 " << j << endl;
        cin >> B[j];
    }

    const int MAXV = 16384;
    vector<int> invB(MAXV, -1);
    for (int j = 0; j < n; ++j) {
        invB[B[j]] = j;
    }

    int g = n & -n;
    vector<int> E;
    for (int e = 0; e < g; ++e) {
        bool ok = true;
        for (int j = 0; j < n; ++j) {
            if (((B[j ^ e] ^ B[j]) != e)) {
                ok = false;
                break;
            }
        }
        if (ok) E.push_back(e);
    }

    vector<int> candidates;
    for (int p0 = 0; p0 < n; ++p0) {
        bool full = true;
        for (int i = 0; i < n; ++i) {
            if (invB[p0 ^ i] == -1) {
                full = false;
                break;
            }
        }
        if (full) candidates.push_back(p0);
    }

    if ((int)candidates.size() == (int)E.size()) {
        int p0 = candidates[0];
        cout << "!" << endl;
        cout << E.size() << endl;
        for (int i = 0; i < n; ++i) {
            if (i) cout << ' ';
            cout << invB[p0 ^ i];
        }
        cout << endl;
        return 0;
    }

    for (int i = 1; i < n; ++i) {
        cout << "? " << i << " 0" << endl;
        int A_i;
        cin >> A_i;
        vector<int> new_candidates;
        for (int p0 : candidates) {
            int pred = invB[p0 ^ i] ^ B[0] ^ p0;
            if (pred == A_i) {
                new_candidates.push_back(p0);
            }
        }
        candidates = move(new_candidates);
        if ((int)candidates.size() == (int)E.size()) {
            break;
        }
    }

    int p0 = candidates[0];
    cout << "!" << endl;
    cout << E.size() << endl;
    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << invB[p0 ^ i];
    }
    cout << endl;
    return 0;
}
