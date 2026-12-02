#include <bits/stdc++.h>
using namespace std;

int ask(int i, int j, int k) {
    cout << "? " << i + 1 << " " << j + 1 << " " << k + 1 << endl;
    int res;
    cin >> res;
    if (res == -1) exit(0);
    return res;
}

// Given 4 distinct indices, performs 4 queries and returns a list of
// indices (0, 1, or 2 of them) that are guaranteed to contain the minimum
// among these 4 elements.
vector<int> find_min_4(int a, int b, int c, int d) {
    int idx[4] = {a, b, c, d};
    int M[4];
    M[0] = ask(idx[1], idx[2], idx[3]);
    M[1] = ask(idx[2], idx[3], idx[0]);
    M[2] = ask(idx[3], idx[0], idx[1]);
    M[3] = ask(idx[0], idx[1], idx[2]);

    vector<int> res;
    for (int m = 0; m < 4; ++m) {
        int others[3];
        int k = 0;
        for (int i = 0; i < 4; ++i)
            if (i != m) others[k++] = i;
        int x = others[0], y = others[1], z = others[2];
        int X = M[x], Y = M[y], Z = M[z];
        int Rm = M[m];

        int vals[3] = {X, Y, Z};
        sort(vals, vals + 3);
        if (vals[1] != vals[2]) continue; // two largest must be equal

        int C = vals[2];
        int B = vals[0];
        int A = C - Rm;
        if (A <= 0) continue;
        if (A > B) continue;

        int v[3] = {A, B, C};
        sort(v, v + 3);
        bool ok = false;
        do {
            int vx = v[0], vy = v[1], vz = v[2];
            if (max(vy, vz) == X && max(vz, vx) == Y && max(vx, vy) == Z) {
                int mx = max(vx, max(vy, vz));
                int mn = min(vx, min(vy, vz));
                if (mx - mn == Rm) {
                    ok = true;
                    break;
                }
            }
        } while (next_permutation(v, v + 3));

        if (ok) res.push_back(idx[m]);
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    vector<int> cand(n);
    iota(cand.begin(), cand.end(), 0);

    while (cand.size() > 2) {
        vector<int> next_cand;
        int i = 0;
        while (i + 4 <= (int)cand.size()) {
            vector<int> sub = find_min_4(cand[i], cand[i + 1], cand[i + 2], cand[i + 3]);
            for (int idx : sub) next_cand.push_back(idx);
            i += 4;
        }
        while (i < (int)cand.size()) {
            next_cand.push_back(cand[i]);
            i++;
        }
        cand = next_cand;

        // If we have exactly 3 candidates, add an arbitrary filler and reduce.
        if (cand.size() == 3) {
            int filler = -1;
            for (int j = 0; j < n; ++j) {
                if (j != cand[0] && j != cand[1] && j != cand[2]) {
                    filler = j;
                    break;
                }
            }
            vector<int> sub = find_min_4(cand[0], cand[1], cand[2], filler);
            cand = sub;
        }
    }

    if (cand.size() == 1) {
        cout << "! " << cand[0] + 1 << " " << cand[0] + 1 << endl;
    } else if (cand.size() == 2) {
        cout << "! " << cand[0] + 1 << " " << cand[1] + 1 << endl;
    } else {
        cout << "! 1 1" << endl;
    }

    return 0;
}
