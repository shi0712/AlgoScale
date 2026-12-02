#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    vector<int> cand(n);
    iota(cand.begin(), cand.end(), 1);

    // state: 0 = no bits yet, 1 = one bit, 2 = two or more bits (we keep last two)
    vector<int> st(n + 1, 0);
    vector<int> p1(n + 1, 0), p2(n + 1, 0);

    while (cand.size() > 2) {
        // Compute weights w0 and constants C0, C1
        vector<int> w0(n + 1, 0);
        int C0 = 0, C1 = 0;
        for (int x : cand) {
            if (st[x] == 0) continue;
            if (p1[x] == 0) {
                if (st[x] == 2 && p2[x] == 0) {
                    w0[x] = -2;
                    C0 += 2;
                } else {
                    w0[x] = -1;
                    C0 += 1;
                }
            } else {
                if (st[x] == 2 && p2[x] == 1) {
                    w0[x] = 2;
                    C1 += 2;
                } else {
                    w0[x] = 1;
                    C1 += 1;
                }
            }
        }

        // Prefix sums of w0
        vector<int> prefW0(n + 1, 0);
        for (int i = 1; i <= n; i++) {
            prefW0[i] = prefW0[i - 1] + w0[i];
        }

        int target2 = C1 - C0;
        set<pair<int, int>> S;
        int best_min = -1, best_i = -1, best_j = -1;

        for (int j = 1; j <= n; j++) {
            int i_prev = j - 1;
            int G_prev = 2 * prefW0[i_prev];
            S.insert({G_prev, i_prev});

            int G_j = 2 * prefW0[j];
            int target_val = G_j - target2;

            auto it = S.lower_bound({target_val, -1});
            if (it != S.end()) {
                int i = it->second;
                int W0 = prefW0[j] - prefW0[i];
                int S0 = C0 + W0;
                int S1 = C1 - W0;
                int min_score = min(S0, S1);
                if (min_score > best_min) {
                    best_min = min_score;
                    best_i = i;
                    best_j = j;
                }
            }
            if (it != S.begin()) {
                --it;
                int i = it->second;
                int W0 = prefW0[j] - prefW0[i];
                int S0 = C0 + W0;
                int S1 = C1 - W0;
                int min_score = min(S0, S1);
                if (min_score > best_min) {
                    best_min = min_score;
                    best_i = i;
                    best_j = j;
                }
            }
        }

        int l = best_i + 1;
        int r = best_j;

        cout << "? " << l << " " << r << endl;
        int y;
        cin >> y;
        if (y == -1) return 0;

        int L = r - l + 1;
        int b = y - (L - 1);

        vector<int> new_cand;
        for (int x : cand) {
            int a = (l <= x && x <= r) ? 1 : 0;
            int new_s = b ^ (1 - a);
            if (st[x] == 0) {
                p1[x] = new_s;
                st[x] = 1;
                new_cand.push_back(x);
            } else if (st[x] == 1) {
                p2[x] = p1[x];
                p1[x] = new_s;
                st[x] = 2;
                new_cand.push_back(x);
            } else {
                if (p2[x] == p1[x] && p1[x] == new_s) {
                    // eliminated
                } else {
                    p2[x] = p1[x];
                    p1[x] = new_s;
                    new_cand.push_back(x);
                }
            }
        }
        cand = move(new_cand);
    }

    // Nominate remaining candidates (at most 2)
    for (int x : cand) {
        cout << "! " << x << endl;
        int resp;
        cin >> resp;
        if (resp == -1) return 0;
        if (resp == 1) break;
    }
    cout << "#" << endl;
    return 0;
}
