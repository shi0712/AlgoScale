#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    vector<vector<int>> dist(N, vector<int>(N, -1));
    for (int i = 0; i < N; ++i) dist[i][i] = 0;

    auto query = [&](int a, int b) -> int {
        if (dist[a][b] != -1) return dist[a][b];
        cout << "? " << a << ' ' << b << '\n' << flush;
        int res;
        if (!(cin >> res) || res < 0) exit(0);
        dist[a][b] = dist[b][a] = res;
        return res;
    };

    int u = 1;
    int max_d0 = -1;
    for (int i = 1; i < N; ++i) {
        int d = query(0, i);
        if (d > max_d0) {
            max_d0 = d;
            u = i;
        }
    }

    int v = 0;
    int D = -1;
    for (int i = 0; i < N; ++i) {
        if (i == u) continue;
        int d = query(u, i);
        if (d > D || (d == D && dist[0][i] < dist[0][v])) {
            D = d;
            v = i;
        }
    }

    int dp0 = (dist[u][0] + D - dist[0][v]) / 2;
    vector<int> L(N), x(N);
    vector<int> cand_d;
    for (int i = 0; i < N; ++i) {
        L[i] = (dist[u][0] + dist[u][i] - dist[0][i]) / 2;
        x[i] = min(L[i], dp0);
        if (x[i] > 0 && x[i] < D) cand_d.push_back(x[i]);
    }

    sort(cand_d.begin(), cand_d.end());
    cand_d.erase(unique(cand_d.begin(), cand_d.end()), cand_d.end());

    int R = INT_MAX;
    for (int d : cand_d) {
        R = min(R, max(d, D - d));
    }

    vector<int> hubs;
    for (int d : cand_d) {
        if (max(d, D - d) == R) hubs.push_back(d);
    }

    int K = N / 2;

    auto has_majority = [&](const vector<int>& M, int d) -> bool {
        auto same = [&](int a, int b) -> bool {
            return query(a, b) < (dist[u][a] - d) + (dist[u][b] - d);
        };

        struct Epoch {
            int rep;
            int sz;
            vector<int> diffs;
        };

        vector<Epoch> completed;
        int cand = -1;
        int cnt = 0;
        int cur_sz = 0;
        vector<int> cur_diffs;
        int S_prev = 0;
        int m = (int)M.size();
        int idx = 0;

        for (; idx < m; ++idx) {
            int cur = M[idx];
            if (cnt == 0) {
                cand = cur;
                cnt = 1;
                cur_sz = 1;
                cur_diffs.clear();
            } else {
                if (same(cand, cur)) {
                    cnt++;
                    cur_sz++;
                } else {
                    cnt--;
                    cur_diffs.push_back(cur);
                    if (cnt == 0) {
                        completed.push_back({cand, cur_sz, move(cur_diffs)});
                        S_prev += cur_sz;
                        cand = -1;
                        cur_sz = 0;
                        cur_diffs.clear();
                    }
                }
            }
            int t = idx + 1;
            int rem_unprocessed = m - t;
            int max_cand = S_prev + cur_sz + rem_unprocessed;
            if (max_cand <= K) return false;
            if (cnt > 0) {
                int max_other = S_prev + (int)cur_diffs.size() + rem_unprocessed;
                if (max_other <= K) {
                    idx++;
                    break;
                }
            }
        }

        if (cnt == 0) return false;

        int known_yes = cur_sz;
        int rem = S_prev + (m - idx);
        vector<int> deferred;
        deferred.reserve(m);
        for (int k = idx; k < m; ++k) deferred.push_back(M[k]);

        sort(completed.begin(), completed.end(), [](const Epoch& a, const Epoch& b) {
            return a.sz > b.sz;
        });

        int ep = 0;
        int def_ptr = 0;
        while (known_yes <= K && known_yes + rem > K) {
            int avail_def = (int)deferred.size() - def_ptr;
            int need_no = known_yes + rem - K;
            bool open_epoch = false;
            if (ep < (int)completed.size()) {
                if (avail_def < need_no) {
                    open_epoch = true;
                } else if (completed[ep].sz >= 2 && known_yes + completed[ep].sz > K) {
                    open_epoch = true;
                }
            }
            if (open_epoch) {
                auto& e = completed[ep++];
                if (same(cand, e.rep)) {
                    known_yes += e.sz;
                    rem -= e.sz;
                } else {
                    for (int y : e.diffs) deferred.push_back(y);
                }
            } else {
                int y = deferred[def_ptr++];
                if (same(cand, y)) {
                    known_yes++;
                    rem--;
                } else {
                    rem--;
                }
            }
        }
        return known_yes > K;
    };

    bool balanced = false;
    vector<pair<int, vector<int>>> need_check;

    for (int d : hubs) {
        int left_cnt = 0, right_cnt = 0, g0_cnt = 0;
        vector<int> M_rem;
        for (int i = 0; i < N; ++i) {
            if (x[i] < d) {
                left_cnt++;
            } else if (x[i] > d) {
                right_cnt++;
            } else if (L[i] > d) {
                g0_cnt++;
            } else {
                M_rem.push_back(i);
            }
        }
        if (left_cnt <= K && right_cnt <= K && g0_cnt <= K) {
            if ((int)M_rem.size() <= K) {
                balanced = true;
                break;
            } else {
                need_check.push_back({d, move(M_rem)});
            }
        }
    }

    if (!balanced) {
        for (auto& [d, M_rem] : need_check) {
            if (!has_majority(M_rem, d)) {
                balanced = true;
                break;
            }
        }
    }

    cout << "! " << (balanced ? R : -R) << '\n' << flush;
    return 0;
}
