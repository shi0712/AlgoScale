#include <bits/stdc++.h>
using namespace std;

struct Candidate {
    bool alive = true;
    int d1 = -1, d2 = -1; // last two d values (-1 means undefined)
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<Candidate> cand(n + 1);
    int alive_cnt = n;

    auto evaluate_query = [&](int l, int r, const vector<int>& alive_list) -> pair<int, int> {
        int cnt0 = 0, cnt1 = 0;
        for (int x : alive_list) {
            int t = (x >= l && x <= r) ? 0 : 1;
            // b = 0
            int d_new0 = 0 ^ t;
            int d1 = cand[x].d1, d2 = cand[x].d2;
            if (!(d1 != -1 && d2 != -1 && d1 == d2 && d2 == d_new0)) cnt0++;
            // b = 1
            int d_new1 = 1 ^ t;
            if (!(d1 != -1 && d2 != -1 && d1 == d2 && d2 == d_new1)) cnt1++;
        }
        return {cnt0, cnt1};
    };

    while (alive_cnt > 2) {
        vector<int> alive_list;
        alive_list.reserve(alive_cnt);
        for (int i = 1; i <= n; ++i)
            if (cand[i].alive) alive_list.push_back(i);

        int sz = alive_list.size();
        if (sz <= 2) break;

        // Generate candidate queries
        vector<pair<int, int>> candidates;
        auto add_cand = [&](int l, int r) {
            if (l > r) return;
            l = max(l, 1);
            r = min(r, n);
            candidates.emplace_back(l, r);
        };

        // Helper to add prefix, suffix, single for a given index in alive_list
        auto add_from_idx = [&](int idx) {
            int x = alive_list[idx];
            add_cand(1, x);      // prefix
            add_cand(x, n);      // suffix
            add_cand(x, x);      // single
        };

        // quartiles and median
        add_from_idx(sz / 2);
        add_from_idx(sz / 4);
        add_from_idx(3 * sz / 4);
        if (sz > 5) {
            add_from_idx(1);
            add_from_idx(sz - 2);
        }

        // remove duplicates
        sort(candidates.begin(), candidates.end());
        candidates.erase(unique(candidates.begin(), candidates.end()), candidates.end());

        // Evaluate candidates
        int best_l = -1, best_r = -1;
        int best_worst = INT_MAX;

        for (auto [l, r] : candidates) {
            auto [cnt0, cnt1] = evaluate_query(l, r, alive_list);
            int worst = max(cnt0, cnt1);
            if (worst < best_worst) {
                best_worst = worst;
                best_l = l;
                best_r = r;
            }
        }

        // Fallback (should not happen)
        if (best_l == -1) {
            int m = alive_list[sz / 2];
            best_l = 1; best_r = m;
        }

        // Send query
        cout << "? " << best_l << " " << best_r << endl;
        cout.flush();

        int resp;
        cin >> resp;
        if (resp == -1) return 0;

        int len = best_r - best_l + 1;
        int b = (resp == len) ? 1 : 0;

        // Update candidates
        vector<int> new_alive;
        new_alive.reserve(alive_cnt);
        for (int x : alive_list) {
            int t = (x >= best_l && x <= best_r) ? 0 : 1;
            int d_new = b ^ t;
            int d1 = cand[x].d1, d2 = cand[x].d2;
            if (d1 != -1 && d2 != -1 && d1 == d2 && d2 == d_new) {
                cand[x].alive = false;
                --alive_cnt;
            } else {
                new_alive.push_back(x);
                if (d1 == -1) {
                    cand[x].d1 = d_new;
                } else if (d2 == -1) {
                    cand[x].d2 = d_new;
                } else {
                    cand[x].d1 = cand[x].d2;
                    cand[x].d2 = d_new;
                }
            }
        }
    }

    // Output guesses
    for (int i = 1; i <= n; ++i) {
        if (cand[i].alive) {
            cout << "! " << i << endl;
            cout.flush();
            int res; cin >> res; // read 1/0, ignore
        }
    }
    cout << "#" << endl;
    cout.flush();
    return 0;
}
