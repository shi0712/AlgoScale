#include <bits/stdc++.h>
using namespace std;

int n;
vector<int> T;

vector<int> cycle(int i) {
    vector<int> rep(n + 1);
    for (int k = 1; k <= n; ++k) {
        cout << "? " << i << endl;
        cout.flush();
        int r;
        cin >> r;
        if (r == -1) exit(0);
        rep[k] = r;
    }
    return rep;
}

vector<pair<int,int>> match(const vector<int>& rep, const vector<int>& T) {
    vector<pair<int,int>> res;
    // candidate d = 0
    {
        vector<int> U = T;
        U[0] = 1;
        bool ok = true;
        for (int k = 1; k <= n; ++k) {
            int pred = U[(0 + k) % n] ? 1 : 0;
            if (pred != rep[k]) { ok = false; break; }
        }
        if (ok) res.push_back({0, 0});
    }
    // candidates d > 0
    for (int d = 1; d < n; ++d) {
        if (!T[d]) continue;
        for (int unique = 0; unique <= 1; ++unique) {
            vector<int> U = T;
            U[0] = 1;
            if (unique) U[d] = 0;
            bool ok = true;
            for (int k = 1; k <= n; ++k) {
                int pred = U[(d + k) % n] ? 1 : 0;
                if (pred != rep[k]) { ok = false; break; }
            }
            if (ok) res.push_back({d, unique});
        }
    }
    return res;
}

void shift_T() {
    vector<int> newT(n, 0);
    for (int v = 0; v < n; ++v)
        newT[v] = T[(v + 1) % n];
    T = newT;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    T.assign(n, 0);

    // Learn the set T of relative values of dials 2..n with respect to dial 1.
    vector<int> rep1 = cycle(1);
    for (int k = 1; k <= n; ++k)
        if (rep1[k] == 1) T[k % n] = 1;

    vector<int> d(n + 1, 0);
    d[1] = 0;

    for (int i = 2; i <= n; ++i) {
        vector<int> rep = cycle(i);
        auto matches = match(rep, T);
        int d_i = -1;

        if (matches.size() == 1) {
            d_i = matches[0].first;
        } else {
            int off1 = 0;
            int shifts = 0;
            while (true) {
                if (matches.size() == 1) {
                    d_i = (matches[0].first + off1) % n;
                    break;
                }
                if (shifts >= n) {
                    d_i = (matches[0].first + off1) % n;
                    break;
                }
                // Resolve ambiguity: increment dial 1 by 1.
                cout << "? 1" << endl;
                cout.flush();
                int r;
                cin >> r;
                if (r == -1) return 0;
                off1 = (off1 + 1) % n;
                shift_T();

                rep = cycle(i);
                matches = match(rep, T);
                ++shifts;
            }
            // Restore dial 1 to its original value.
            int restore = (n - off1) % n;
            for (int s = 0; s < restore; ++s) {
                cout << "? 1" << endl;
                cout.flush();
                int r;
                cin >> r;
                if (r == -1) return 0;
                off1 = (off1 + 1) % n;
                shift_T();
            }
        }
        d[i] = d_i;
    }

    // Choose the target value minimizing total cyclic distance.
    int best_t = 0;
    long long best_cost = LLONG_MAX;
    for (int t = 0; t < n; ++t) {
        long long cost = 0;
        for (int i = 1; i <= n; ++i)
            cost += (t - d[i] + n) % n;
        if (cost < best_cost) {
            best_cost = cost;
            best_t = t;
        }
    }

    // Perform the optimal increments.
    for (int i = 1; i <= n; ++i) {
        int x = (best_t - d[i] + n) % n;
        for (int j = 0; j < x; ++j) {
            cout << "? " << i << endl;
            cout.flush();
            int r;
            cin >> r;
            if (r == -1) return 0;
        }
    }

    cout << "!" << endl;
    cout.flush();
    return 0;
}
