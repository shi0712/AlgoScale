#include <bits/stdc++.h>
using namespace std;

struct Query {
    string x;
    int r;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    mt19937 rng(42);
    string ans_pos(N, '0');
    vector<int> ans_door(N, 0);
    vector<int> unknown(N);
    iota(unknown.begin(), unknown.end(), 0);
    vector<bool> is_known(N, false);

    vector<Query> valid_queries;
    vector<int> state(N, 0);

    for (int k = 0; k < N; ++k) {
        vector<int> cand0 = unknown;
        vector<int> cand1 = unknown;

        auto apply_query = [&](const string& x, int r) {
            bool is_open = (r == -1 || r > k);
            char keep0 = is_open ? '0' : '1';
            char keep1 = is_open ? '1' : '0';
            vector<int> nc0, nc1;
            nc0.reserve(cand0.size());
            nc1.reserve(cand1.size());
            for (int s : cand0) {
                if (x[s] == keep0) nc0.push_back(s);
            }
            for (int s : cand1) {
                if (x[s] == keep1) nc1.push_back(s);
            }
            cand0.swap(nc0);
            cand1.swap(nc1);
        };

        vector<Query> next_valid;
        for (auto& q : valid_queries) {
            if (cand0.size() + cand1.size() > 1) {
                apply_query(q.x, q.r);
            }
            if (q.r == -1 || q.r > k) {
                next_valid.push_back(move(q));
            }
        }

        while (cand0.size() + cand1.size() > 1) {
            for (int s : unknown) state[s] = 0;
            for (int s : cand0) state[s] |= 1;
            for (int s : cand1) state[s] |= 2;

            string x(N, '0');
            for (int s = 0; s < N; ++s) {
                if (is_known[s]) {
                    x[s] = ans_pos[s];
                }
            }

            vector<int> S1;
            for (int s : unknown) {
                if (state[s] == 0 || state[s] == 3) {
                    x[s] = '0' + (rng() & 1);
                } else {
                    S1.push_back(s);
                }
            }

            shuffle(S1.begin(), S1.end(), rng);
            int open_cnt = (static_cast<int>(S1.size()) + 1) / 2;
            for (int i = 0; i < static_cast<int>(S1.size()); ++i) {
                int s = S1[i];
                int c_s = (state[s] == 1 ? 0 : 1);
                if (i < open_cnt) {
                    x[s] = '0' + c_s;
                } else {
                    x[s] = '0' + (1 - c_s);
                }
            }

            cout << "? " << x << '\n' << flush;
            int r;
            if (!(cin >> r)) return 0;
            if (r < -1 || r >= N) return 0;

            apply_query(x, r);
            if (r == -1 || r > k) {
                next_valid.push_back({move(x), r});
            }
        }

        int sk = -1;
        char gk = '0';
        if (!cand0.empty()) {
            sk = cand0[0];
            gk = '0';
        } else {
            sk = cand1[0];
            gk = '1';
        }

        ans_pos[sk] = gk;
        ans_door[sk] = k;
        is_known[sk] = true;
        unknown.erase(find(unknown.begin(), unknown.end(), sk));
        valid_queries.swap(next_valid);
    }

    cout << "! " << ans_pos;
    for (int i = 0; i < N; ++i) {
        cout << ' ' << ans_door[i];
    }
    cout << '\n' << flush;

    return 0;
}
