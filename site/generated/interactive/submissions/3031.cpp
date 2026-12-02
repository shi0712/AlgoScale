#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> C(n);
    iota(C.begin(), C.end(), 1);
    vector<int> pos(n + 1);
    iota(pos.begin() + 1, pos.end(), 0);

    int A = 1;

    auto rebuild_pos = [&]() {
        for (int i = 0; i < (int)C.size(); ++i) pos[C[i]] = i;
    };

    auto remove_index = [&](int c) {
        int idx = pos[c];
        int last = C.back();
        C[idx] = last;
        pos[last] = idx;
        C.pop_back();
    };

    auto query = [&](int i, int j) {
        cout << "? " << i << " " << j << '\n' << flush;
        int g;
        cin >> g;
        return g;
    };

    while (C.size() > 2) {
        int c = C[0];
        int j = C[1];
        int k = C[2];

        int g1 = query(c, j);
        int g2 = query(c, k);

        if (g1 == A && g2 == A) {
            remove_index(c);
            continue;
        }

        vector<int> others;
        vector<int> vals;
        others.reserve(C.size() - 1);
        vals.reserve(C.size() - 1);

        for (int i : C) {
            if (i == c) continue;
            int val;
            if (i == j) val = g1;
            else if (i == k) val = g2;
            else val = query(c, i);
            others.push_back(i);
            vals.push_back(val);
        }

        int M = *max_element(vals.begin(), vals.end());

        vector<int> newC;
        newC.push_back(c);
        for (int t = 0; t < (int)others.size(); ++t) {
            if (vals[t] == M) newC.push_back(others[t]);
        }

        if (newC.size() <= 2) {
            C = newC;
            break;
        } else {
            vector<int> nextC;
            for (int i : newC) {
                if (i != c) nextC.push_back(i);
            }
            C = move(nextC);
            A = M;
            rebuild_pos();
        }
    }

    if (C.size() == 1) {
        cout << "! " << C[0] << " " << C[0] << '\n' << flush;
    } else if (C.size() == 2) {
        cout << "! " << C[0] << " " << C[1] << '\n' << flush;
    } else {
        cout << "! " << C[0] << " " << C[0] << '\n' << flush;
    }

    int resp;
    if (cin >> resp) {
        // 1 = correct, -1 = exit; either way we are done.
    }
    return 0;
}
