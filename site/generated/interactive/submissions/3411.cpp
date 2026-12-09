#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int m;
    if (!(cin >> m)) return 0;

    int q_cnt = 0;
    auto query = [&](int p, int e) -> pair<int, int> {
        cout << "? " << p << " " << e << "\n";
        cout.flush();
        int res;
        if (!(cin >> res) || res == -1) {
            exit(0);
        }
        return {++q_cnt, res};
    };

    vector<int> ans(m + 1, -2);
    vector<int> U(m);
    iota(U.begin(), U.end(), 1);
    mt19937 rng(42);
    shuffle(U.begin(), U.end(), rng);

    vector<vector<int>> R(16), pref(16);
    vector<int> S(16, 0);
    vector<pair<int, int>> rem_U;

    bool bridges_filtered = false;
    int max_pass = 0;
    int stop_t = -1;

    auto filter_bridges = [&](vector<pair<int, int>>& vec) {
        vector<pair<int, int>> kept;
        kept.reserve(vec.size());
        for (auto [e, j] : vec) {
            auto [id, res] = query(0, e);
            if (res == 0) {
                ans[e] = -1;
            } else {
                kept.push_back({e, j});
            }
        }
        vec.swap(kept);
        bridges_filtered = true;
    };

    for (int t = 1; t <= 15; ++t) {
        int cur_state = 0;
        vector<pair<int, int>> next_U;
        next_U.reserve(U.size());

        for (int e : U) {
            auto [id, res] = query(cur_state, e);
            if (res == 1) {
                cur_state = id;
                R[t].push_back(e);
                pref[t].push_back(id);
            } else {
                next_U.push_back({e, (int)R[t].size()});
            }
        }

        if (R[t].empty()) {
            for (auto [e, j] : next_U) {
                ans[e] = -1;
            }
            max_pass = t - 1;
            break;
        }

        S[t] = cur_state;
        max_pass = t;

        if (next_U.empty()) {
            break;
        }

        if (t == 15) {
            if (!bridges_filtered) {
                filter_bridges(next_U);
            }
            for (auto [e, j] : next_U) {
                ans[e] = 0;
            }
            break;
        }

        if (t == 2 && !bridges_filtered) {
            filter_bridges(next_U);
            if (next_U.empty()) break;
        }

        int k = (int)R[t].size();
        if (k == 1) {
            if (!bridges_filtered) {
                filter_bridges(next_U);
            }
            if (!next_U.empty()) {
                stop_t = t;
                rem_U = std::move(next_U);
            }
            break;
        }

        if (bridges_filtered) {
            long long u = (long long)next_U.size();
            long long bs_cost = 0;
            for (auto [e, j] : next_U) {
                int bits = 0;
                while ((1 << bits) < j) ++bits;
                bs_cost += bits;
            }
            int log_k = 0;
            while ((1 << log_k) < k) ++log_k;
            bs_cost += (long long)(t - 1) * k * log_k;

            long long rem_len = (u + k - 1) / k;
            long long P = min((long long)(15 - t), rem_len);
            long long pass_cost = 2LL * u;
            for (long long i = 0; i < P; ++i) {
                pass_cost += max(0LL, u - i * k);
            }

            if (bs_cost < pass_cost) {
                stop_t = t;
                rem_U = std::move(next_U);
                break;
            }
        }

        U.clear();
        U.reserve(next_U.size());
        for (auto [e, j] : next_U) {
            U.push_back(e);
        }
    }

    if (stop_t == -1) {
        for (int t = 1; t <= max_pass; ++t) {
            for (int e : R[t]) {
                if (t == 15) {
                    ans[e] = 0;
                    continue;
                }
                int lo = t, hi = max_pass;
                while (lo < hi) {
                    int mid = (lo + hi + 1) / 2;
                    auto [id, res] = query(S[mid], e);
                    if (res == 0) {
                        lo = mid;
                    } else {
                        hi = mid - 1;
                    }
                }
                ans[e] = (lo >= 15 ? 0 : lo);
            }
        }
    } else {
        int k = (int)R[stop_t].size();
        vector<int> cnt(k, stop_t);
        vector<pair<int, int>> assigned;
        assigned.reserve(rem_U.size());

        for (auto [e, j] : rem_U) {
            int lo = 0, hi = j - 1;
            while (lo < hi) {
                int mid = (lo + hi) / 2;
                auto [id, res] = query(pref[stop_t][mid], e);
                if (res == 0) {
                    hi = mid;
                } else {
                    lo = mid + 1;
                }
            }
            cnt[lo]++;
            assigned.push_back({e, lo});
        }

        for (int i = 0; i < k; ++i) {
            ans[R[stop_t][i]] = (cnt[i] > 14 ? 0 : cnt[i]);
        }
        for (auto [e, owner] : assigned) {
            ans[e] = (cnt[owner] > 14 ? 0 : cnt[owner]);
        }

        for (int s = 1; s < stop_t; ++s) {
            for (int e : R[s]) {
                int lo = s, hi = stop_t;
                while (lo < hi) {
                    int mid = (lo + hi + 1) / 2;
                    auto [id, res] = query(S[mid], e);
                    if (res == 0) {
                        lo = mid;
                    } else {
                        hi = mid - 1;
                    }
                }
                if (lo < stop_t) {
                    ans[e] = lo;
                } else {
                    int l2 = 0, h2 = k - 1;
                    while (l2 < h2) {
                        int mid = (l2 + h2) / 2;
                        auto [id, res] = query(pref[stop_t][mid], e);
                        if (res == 0) {
                            h2 = mid;
                        } else {
                            l2 = mid + 1;
                        }
                    }
                    ans[e] = (cnt[l2] > 14 ? 0 : cnt[l2]);
                }
            }
        }
    }

    cout << "!";
    for (int i = 1; i <= m; ++i) {
        cout << " " << ans[i];
    }
    cout << "\n";
    cout.flush();

    int verdict;
    cin >> verdict;
    return 0;
}
