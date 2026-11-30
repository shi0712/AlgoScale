#include <bits/stdc++.h>
using namespace std;

long long query(int i, int j, int k) {
    cout << "? " << i << " " << j << " " << k << endl;
    cout.flush();
    long long ans;
    if (!(cin >> ans)) exit(0); // judge closed stream
    if (ans == -1) exit(0);
    return ans;
}

// Process four distinct indices and return a pair that contains the minimum of the four.
// If the global zero is among them, the returned pair is guaranteed to contain it.
pair<int,int> process4(int i1, int i2, int i3, int i4) {
    vector<int> idx = {i1, i2, i3, i4};
    vector<long long> q(4);
    q[0] = query(i2, i3, i4); // exclude i1
    q[1] = query(i1, i3, i4); // exclude i2
    q[2] = query(i1, i2, i4); // exclude i3
    q[3] = query(i1, i2, i3); // exclude i4

    long long Vmax = *max_element(q.begin(), q.end());
    vector<int> S;      // indices present in all max‑range triples
    vector<int> T_max;  // indices excluded from max‑range triples

    for (int k = 0; k < 4; ++k) {
        if (q[k] == Vmax)
            T_max.push_back(idx[k]);
        else
            S.push_back(idx[k]);
    }

    if (S.size() >= 2) {
        return {S[0], S[1]};
    } else if (S.size() == 1) {
        int x = S[0];
        int y = T_max[0]; // T_max is non‑empty because Vmax is attained
        return {x, y};
    } else {
        // All four queries equal (e.g., all four values identical). Zero cannot be here.
        return {idx[0], idx[1]};
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> cand;
    cand.reserve(n);
    for (int i = 1; i <= n; ++i) cand.push_back(i);
    vector<int> elim;

    while (cand.size() > 2) {
        if (cand.size() >= 4) {
            int a = cand[0], b = cand[1], c = cand[2], d = cand[3];
            cand.erase(cand.begin(), cand.begin() + 4);
            auto p = process4(a, b, c, d);
            cand.push_back(p.first);
            cand.push_back(p.second);
            vector<int> group = {a, b, c, d};
            for (int x : group) {
                if (x != p.first && x != p.second)
                    elim.push_back(x);
            }
        } else { // cand.size() == 3
            // There is at least one eliminated index because n ≥ 4.
            if (elim.empty()) return 0; // should not happen
            int e = elim.back();
            elim.pop_back();
            int a = cand[0], b = cand[1], c = cand[2];
            cand.clear();
            auto p = process4(a, b, c, e);
            cand.push_back(p.first);
            cand.push_back(p.second);
            vector<int> group = {a, b, c, e};
            for (int x : group) {
                if (x != p.first && x != p.second)
                    elim.push_back(x);
            }
        }
    }

    cout << "! " << cand[0] << " " << cand[1] << endl;
    cout.flush();
    return 0;
}
