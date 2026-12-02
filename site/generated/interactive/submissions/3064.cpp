#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    int M = 1;
    while (M < n) M <<= 1;

    vector<int> A(n);
    for (int i = 0; i < n; ++i) {
        cout << "? " << i << " 0" << endl;
        if (!(cin >> A[i])) return 0;
    }

    int s = __builtin_ctz(n);
    int H_size = 1 << s;

    vector<int> K;
    for (int k = 0; k < H_size; ++k) {
        bool ok = true;
        for (int x = 0; x < n; ++x) {
            if (A[x ^ k] != (A[x] ^ k)) {
                ok = false;
                break;
            }
        }
        if (ok) K.push_back(k);
    }

    vector<int> C;
    for (int r = 0; r < n; ++r) {
        bool ok = true;
        for (int x = 0; x < n; ++x) {
            if ((A[x] ^ r) >= n) {
                ok = false;
                break;
            }
        }
        if (ok) C.push_back(r);
    }

    vector<int> Ainv(M, -1);
    for (int i = 0; i < n; ++i) {
        Ainv[A[i]] = i;
    }

    int A0 = A[0];
    vector<int> candidates = C;

    for (int j = 0; j < n && (int)candidates.size() > (int)K.size(); ++j) {
        cout << "? 0 " << j << endl;
        int observed;
        if (!(cin >> observed)) return 0;

        vector<int> new_candidates;
        for (int r : candidates) {
            int y = j ^ r;
            int val = A0 ^ r ^ Ainv[y];
            if (val == observed) new_candidates.push_back(r);
        }
        candidates = new_candidates;
    }

    int r = candidates[0];
    vector<int> p(n);
    for (int i = 0; i < n; ++i) {
        p[i] = A[i] ^ r;
    }

    cout << "!" << endl;
    cout << K.size() << endl;
    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << p[i];
    }
    cout << endl;

    return 0;
}
