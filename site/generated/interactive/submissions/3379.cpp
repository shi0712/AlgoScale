#include <bits/stdc++.h>

using namespace std;

struct Seg {
    int l, r;
};

struct Obs {
    uint64_t f;
    int v;
};

class Solver {
public:
    int n, M;
    vector<Seg> segs;
    uint64_t cell_mask[16]{};
    vector<Obs> history;
    uint64_t cur_f = 0;

    vector<uint64_t> cand;
    bool exact_known = false;
    int flip_cnt[64]{};

    vector<int> cell_order;
    vector<vector<int>> cell_new_bits;
    vector<uint64_t> cell_new_mask;

    mt19937_64 rng;

    Solver(int n_) : n(n_), rng(0x9e3779b97f4a7c15ULL ^ (uint64_t)n_ * 1000003ULL) {
        for (int i = 1; i <= n; ++i) {
            for (int j = i; j <= n; ++j) {
                int id = (int)segs.size();
                segs.push_back({i, j});
                for (int c = i; c <= j; ++c) {
                    cell_mask[c] |= (1ULL << id);
                }
            }
        }
        M = (int)segs.size();

        int lo = 1, hi = n;
        while (lo <= hi) {
            cell_order.push_back(lo++);
            if (lo <= hi) cell_order.push_back(hi--);
        }

        uint64_t covered_bits = 0;
        cell_new_bits.resize(n);
        cell_new_mask.assign(n, 0ULL);
        for (int idx = 0; idx < n; ++idx) {
            int c = cell_order[idx];
            uint64_t nb = cell_mask[c] & ~covered_bits;
            cell_new_mask[idx] = nb;
            for (int b = 0; b < M; ++b) {
                if ((nb >> b) & 1ULL) {
                    cell_new_bits[idx].push_back(b);
                }
            }
            covered_bits |= cell_mask[c];
        }
    }

    inline int vis_count(uint64_t diff) const {
        int cnt = 0;
        for (int c = 1; c <= n; ++c) {
            if ((diff & cell_mask[c]) == 0ULL) ++cnt;
        }
        return cnt;
    }

    inline bool consistent_all(uint64_t x) const {
        for (int t = (int)history.size() - 1; t >= 0; --t) {
            if (vis_count(x ^ history[t].f) != history[t].v) return false;
        }
        return true;
    }

    void add_observation(uint64_t f, int v) {
        history.push_back({f, v});
        update_candidates();
    }

    void sweep_low_high_weight(unordered_set<uint64_t>& seen, size_t cap) {
        // Weight 1
        for (int a = 0; a < M && seen.size() < cap; ++a) {
            uint64_t x = 1ULL << a;
            if (!seen.count(x) && consistent_all(x)) seen.insert(x);
        }
        // Weight 2
        for (int a = 0; a < M && seen.size() < cap; ++a) {
            for (int b = a + 1; b < M && seen.size() < cap; ++b) {
                uint64_t x = (1ULL << a) | (1ULL << b);
                if (!seen.count(x) && consistent_all(x)) seen.insert(x);
            }
        }
        // Weight 3
        for (int a = 0; a < M && seen.size() < cap; ++a) {
            uint64_t xa = 1ULL << a;
            for (int b = a + 1; b < M && seen.size() < cap; ++b) {
                uint64_t xab = xa | (1ULL << b);
                for (int c = b + 1; c < M && seen.size() < cap; ++c) {
                    uint64_t x = xab | (1ULL << c);
                    if (!seen.count(x) && consistent_all(x)) seen.insert(x);
                }
            }
        }
        // High weights: M, M-1, M-2, M-3
        uint64_t full = (M == 64) ? ~0ULL : ((1ULL << M) - 1ULL);
        if (full != 0 && !seen.count(full) && consistent_all(full)) seen.insert(full);
        for (int a = 0; a < M && seen.size() < cap; ++a) {
            uint64_t x = full ^ (1ULL << a);
            if (x && !seen.count(x) && consistent_all(x)) seen.insert(x);
        }
        for (int a = 0; a < M && seen.size() < cap; ++a) {
            for (int b = a + 1; b < M && seen.size() < cap; ++b) {
                uint64_t x = full ^ (1ULL << a) ^ (1ULL << b);
                if (x && !seen.count(x) && consistent_all(x)) seen.insert(x);
            }
        }
        for (int a = 0; a < M && seen.size() < cap; ++a) {
            uint64_t xa = full ^ (1ULL << a);
            for (int b = a + 1; b < M && seen.size() < cap; ++b) {
                uint64_t xab = xa ^ (1ULL << b);
                for (int c = b + 1; c < M && seen.size() < cap; ++c) {
                    uint64_t x = xab ^ (1ULL << c);
                    if (x && !seen.count(x) && consistent_all(x)) seen.insert(x);
                }
            }
        }
    }

    bool run_cell_dfs(unordered_set<uint64_t>& seen, size_t exact_cap, int node_cap, bool randomized, int branch_limit) {
        int T = (int)history.size();
        vector<int> vis_so_far(T, 0);
        int nodes = 0;
        bool aborted = false;

        vector<vector<uint32_t>> masks_by_k(11);
        for (int k = 0; k <= 10; ++k) {
            int lim = 1 << k;
            masks_by_k[k].resize(lim);
            iota(masks_by_k[k].begin(), masks_by_k[k].end(), 0U);
            sort(masks_by_k[k].begin(), masks_by_k[k].end(), [](uint32_t a, uint32_t b) {
                int pa = __builtin_popcount(a), pb = __builtin_popcount(b);
                return pa != pb ? pa < pb : a < b;
            });
        }

        auto dfs = [&](auto& self, int idx, uint64_t x) -> void {
            if (aborted) return;
            if (++nodes > node_cap || seen.size() >= exact_cap) {
                aborted = true;
                return;
            }
            if (idx == n) {
                if (x != 0ULL) {
                    seen.insert(x);
                    if (seen.size() >= exact_cap) aborted = true;
                }
                return;
            }

            int c = cell_order[idx];
            int rem_cells = n - idx;
            uint64_t cm = cell_mask[c];
            uint64_t nm = cell_new_mask[idx];
            uint64_t fixed_part = x & (cm & ~nm);
            const auto& nbits = cell_new_bits[idx];
            int k = (int)nbits.size();

            // Check if any step forces visibility or invisibility
            bool can_be_all_invis = true;
            int forced_vis_t = -1;
            for (int t = 0; t < T; ++t) {
                int need = history[t].v - vis_so_far[t];
                if (need < 0 || need > rem_cells) return;
                if (need == rem_cells) {
                    // Must be visible at step t
                    if ((fixed_part ^ (history[t].f & (cm & ~nm))) != 0ULL) return;
                    forced_vis_t = t;
                    can_be_all_invis = false;
                } else if (need == 0) {
                    // Must be invisible at step t
                } else {
                    if (need > rem_cells - 1) can_be_all_invis = false;
                }
            }

            // 1. Assignments where cell c is visible at least once
            vector<uint64_t> vis_assigns;
            vis_assigns.reserve(T);
            for (int t = 0; t < T; ++t) {
                if (forced_vis_t != -1 && t != forced_vis_t) continue;
                int need = history[t].v - vis_so_far[t];
                if (need <= 0) continue;
                if ((fixed_part ^ (history[t].f & (cm & ~nm))) != 0ULL) continue;
                uint64_t assign = history[t].f & nm;
                bool dup = false;
                for (uint64_t prev : vis_assigns) {
                    if (prev == assign) { dup = true; break; }
                }
                if (!dup) vis_assigns.push_back(assign);
            }

            for (uint64_t assign : vis_assigns) {
                uint64_t nx = x | assign;
                bool ok = true;
                for (int t = 0; t < T; ++t) {
                    bool is_v = (((nx ^ history[t].f) & cm) == 0ULL);
                    int nv = vis_so_far[t] + (is_v ? 1 : 0);
                    if (nv > history[t].v || nv + (rem_cells - 1) < history[t].v) {
                        ok = false;
                        break;
                    }
                }
                if (!ok) continue;
                for (int t = 0; t < T; ++t) {
                    if (((nx ^ history[t].f) & cm) == 0ULL) ++vis_so_far[t];
                }
                self(self, idx + 1, nx);
                for (int t = 0; t < T; ++t) {
                    if (((nx ^ history[t].f) & cm) == 0ULL) --vis_so_far[t];
                }
                if (aborted) return;
            }

            // 2. Assignments where cell c is invisible at all steps
            if (can_be_all_invis && forced_vis_t == -1) {
                // Precompute target masks on the k new bits for steps where fixed_part matches
                uint32_t bad_k_mask[64];
                int n_bad = 0;
                for (int t = 0; t < T; ++t) {
                    if ((fixed_part ^ (history[t].f & (cm & ~nm))) == 0ULL) {
                        uint32_t km = 0;
                        for (int j = 0; j < k; ++j) {
                            if ((history[t].f >> nbits[j]) & 1ULL) km |= (1U << j);
                        }
                        bad_k_mask[n_bad++] = km;
                    }
                }

                const auto& order_m = masks_by_k[k];
                int taken = 0;
                int total_m = (int)order_m.size();

                auto try_k_mask = [&](uint32_t km) {
                    for (int bi = 0; bi < n_bad; ++bi) {
                        if (bad_k_mask[bi] == km) return;
                    }
                    uint64_t assign = 0ULL;
                    for (int j = 0; j < k; ++j) {
                        if ((km >> j) & 1U) assign |= (1ULL << nbits[j]);
                    }
                    ++taken;
                    self(self, idx + 1, x | assign);
                };

                if (!randomized) {
                    for (int mi = 0; mi < total_m; ++mi) {
                        try_k_mask(order_m[mi]);
                        if (aborted || (branch_limit > 0 && taken >= branch_limit)) break;
                    }
                } else {
                    // Try low weights first, then random offsets
                    int prefix = min(total_m, 16);
                    for (int mi = 0; mi < prefix; ++mi) {
                        try_k_mask(order_m[mi]);
                        if (aborted || (branch_limit > 0 && taken >= branch_limit)) break;
                    }
                    if (!aborted && (branch_limit <= 0 || taken < branch_limit) && total_m > prefix) {
                        uint32_t start = (uint32_t)(rng() % (uint32_t)total_m);
                        uint32_t step = (total_m > 1) ? ((uint32_t)(rng() % (uint32_t)(total_m - 1)) | 1U) : 1U;
                        for (int iter = 0; iter < total_m; ++iter) {
                            uint32_t km = (start + (uint32_t)iter * step) & (uint32_t)(total_m - 1);
                            try_k_mask(km);
                            if (aborted || (branch_limit > 0 && taken >= branch_limit)) break;
                        }
                    }
                }
            }
        };

        dfs(dfs, 0, 0ULL);
        return !aborted;
    }

    void mutate_pool(unordered_set<uint64_t>& seen, size_t target_size, int max_trials) {
        if (seen.empty() || seen.size() >= target_size) return;
        vector<uint64_t> pool(seen.begin(), seen.end());
        for (int trial = 0; trial < max_trials && seen.size() < target_size; ++trial) {
            uint64_t x = pool[rng() % pool.size()];
            int mode = (int)(rng() % 4);
            uint64_t nx = x;
            if (mode == 0) {
                int b = (int)(rng() % M);
                nx ^= (1ULL << b);
            } else if (mode == 1) {
                int b1 = (int)(rng() % M);
                int b2 = (int)(rng() % M);
                nx ^= (1ULL << b1) ^ (1ULL << b2);
            } else if (mode == 2) {
                int b1 = (int)(rng() % M);
                int b2 = (int)(rng() % M);
                int b3 = (int)(rng() % M);
                nx ^= (1ULL << b1) ^ (1ULL << b2) ^ (1ULL << b3);
            } else {
                // Shift an active segment endpoint
                int b = (int)(rng() % M);
                int l = segs[b].l, r = segs[b].r;
                int dir = (int)(rng() % 4);
                int nl = l, nr = r;
                if (dir == 0 && l > 1) --nl;
                else if (dir == 1 && l < r) ++nl;
                else if (dir == 2 && r < n) ++nr;
                else if (dir == 3 && r > l) --nr;
                int nb = -1;
                for (int id = 0; id < M; ++id) {
                    if (segs[id].l == nl && segs[id].r == nr) { nb = id; break; }
                }
                if (nb != -1 && nb != b) {
                    nx ^= (1ULL << b) ^ (1ULL << nb);
                } else {
                    nx ^= (1ULL << b);
                }
            }
            if (nx != 0ULL && !seen.count(nx) && consistent_all(nx)) {
                seen.insert(nx);
                pool.push_back(nx);
            }
        }
    }

    void update_candidates() {
        const Obs& last = history.back();
        if (history.size() == 1 && n <= 6) {
            cand.clear();
            uint64_t lim = 1ULL << M;
            for (uint64_t x = 1; x < lim; ++x) {
                if (vis_count(x) == last.v) {
                    cand.push_back(x);
                }
            }
            exact_known = true;
            return;
        }

        if (exact_known) {
            size_t w = 0;
            for (size_t i = 0; i < cand.size(); ++i) {
                if (vis_count(cand[i] ^ last.f) == last.v) {
                    cand[w++] = cand[i];
                }
            }
            cand.resize(w);
            return;
        }

        unordered_set<uint64_t> seen;
        seen.reserve(32768);
        for (uint64_t x : cand) {
            if (vis_count(x ^ last.f) == last.v) {
                seen.insert(x);
            }
        }

        const size_t EXACT_CAP = 32768;
        const size_t TARGET_POOL = 8192;

        // Try exact enumeration with bounded nodes
        bool finished = run_cell_dfs(seen, EXACT_CAP, 250000, false, 0);
        if (finished && seen.size() < EXACT_CAP) {
            exact_known = true;
            cand.assign(seen.begin(), seen.end());
            return;
        }

        // Ensure sparse & dense states are always covered
        sweep_low_high_weight(seen, EXACT_CAP);

        // If still under TARGET_POOL, run randomized DFS + local mutations
        if (seen.size() < TARGET_POOL) {
            run_cell_dfs(seen, TARGET_POOL, 80000, true, 48);
        }
        if (seen.size() < TARGET_POOL) {
            mutate_pool(seen, TARGET_POOL, 35000);
        }
        if (seen.empty()) {
            // Emergency wider search
            run_cell_dfs(seen, TARGET_POOL, 1500000, true, 96);
            mutate_pool(seen, TARGET_POOL, 100000);
        }

        cand.assign(seen.begin(), seen.end());
    }

    double heuristic_ctg(const vector<uint64_t>& sub, uint64_t f_state) const {
        size_t S = sub.size();
        if (S == 0) return 0.0;
        if (S == 1) return (double)__builtin_popcountll(sub[0] ^ f_state);

        int cnt[64]{};
        double sum_w = 0.0;
        for (uint64_t x : sub) {
            uint64_t r = x ^ f_state;
            sum_w += (double)__builtin_popcountll(r);
            uint64_t tmp = r;
            while (tmp) {
                int b = __builtin_ctzll(tmp);
                ++cnt[b];
                tmp &= tmp - 1;
            }
        }
        double avg_w = sum_w / (double)S;
        double invS = 1.0 / (double)S;
        double h_bits = 0.0;
        for (int b = 0; b < M; ++b) {
            int c = cnt[b];
            if (c > 0 && c < (int)S) {
                double p = c * invS;
                h_bits += -p * log2(p) - (1.0 - p) * log2(1.0 - p);
            }
        }
        return avg_w + 0.85 * log2((double)S) + 0.04 * h_bits;
    }

    double eval_move_1ply(const vector<uint64_t>& sub, uint64_t f_state, int e) const {
        size_t S = sub.size();
        uint64_t nf = f_state ^ (1ULL << e);
        vector<vector<uint64_t>> bkt(n + 1);
        for (uint64_t x : sub) {
            int u = vis_count(x ^ nf);
            bkt[u].push_back(x);
        }
        double total = 1.0;
        double invS = 1.0 / (double)S;
        for (int u = 0; u < n; ++u) {
            if (!bkt[u].empty()) {
                total += (bkt[u].size() * invS) * heuristic_ctg(bkt[u], nf);
            }
        }
        return total;
    }

    int bellman_best_move(const vector<uint64_t>& root_sub, uint64_t root_f) {
        unordered_map<uint64_t, double> memo;
        memo.reserve(16384);
        int dp_nodes = 0;
        const int MAX_DP_NODES = 30000;
        bool aborted = false;

        auto hash_state = [](const vector<uint64_t>& v, uint64_t f_st) -> uint64_t {
            uint64_t h = f_st * 0x9e3779b97f4a7c15ULL + (uint64_t)v.size();
            for (uint64_t x : v) {
                uint64_t z = x + 0x9e3779b97f4a7c15ULL;
                z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
                z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
                h ^= z ^ (z >> 31);
            }
            return h;
        };

        auto solve_dp = [&](auto& self, const vector<uint64_t>& sub, uint64_t f_st, int* best_e_out) -> double {
            size_t S = sub.size();
            if (S == 0) return 0.0;
            if (S == 1) {
                if (best_e_out) {
                    uint64_t r = sub[0] ^ f_st;
                    *best_e_out = (r != 0ULL) ? __builtin_ctzll(r) : 0;
                }
                return (double)__builtin_popcountll(sub[0] ^ f_st);
            }

            uint64_t key = 0;
            if (!best_e_out) {
                key = hash_state(sub, f_st);
                auto it = memo.find(key);
                if (it != memo.end()) return it->second;
            }

            if (++dp_nodes > MAX_DP_NODES) {
                aborted = true;
                return heuristic_ctg(sub, f_st);
            }

            int cnt1[64]{};
            for (uint64_t x : sub) {
                uint64_t r = x ^ f_st;
                while (r) {
                    int b = __builtin_ctzll(r);
                    ++cnt1[b];
                    r &= r - 1;
                }
            }

            // Check forced active moves
            vector<int> actions;
            for (int e = 0; e < M; ++e) {
                if (cnt1[e] == (int)S) actions.push_back(e);
            }
            if (actions.empty()) {
                for (int e = 0; e < M; ++e) {
                    if (cnt1[e] > 0) actions.push_back(e);
                }
            }
            if (actions.empty()) {
                for (int e = 0; e < M; ++e) actions.push_back(e);
            }

            double best_val = 1e18;
            int best_e = actions[0];
            double invS = 1.0 / (double)S;

            for (int e : actions) {
                uint64_t nf = f_st ^ (1ULL << e);
                vector<vector<uint64_t>> bkt(n + 1);
                for (uint64_t x : sub) {
                    bkt[vis_count(x ^ nf)].push_back(x);
                }
                double val = 1.0;
                for (int u = 0; u < n; ++u) {
                    if (!bkt[u].empty()) {
                        val += (bkt[u].size() * invS) * self(self, bkt[u], nf, nullptr);
                        if (aborted) break;
                    }
                }
                if (aborted) break;
                if (val < best_val - 1e-11) {
                    best_val = val;
                    best_e = e;
                }
            }

            if (!aborted && !best_e_out) {
                memo[key] = best_val;
            }
            if (best_e_out) *best_e_out = best_e;
            return best_val;
        };

        int chosen = -1;
        solve_dp(solve_dp, root_sub, root_f, &chosen);
        return aborted ? -1 : chosen;
    }

    int choose_move() {
        if (cand.empty()) {
            // Fallback: pick least-flipped barrier covering fewest known-visible cells
            int best_e = 0;
            int best_fc = 1e9;
            for (int e = 0; e < M; ++e) {
                if (flip_cnt[e] < best_fc) {
                    best_fc = flip_cnt[e];
                    best_e = e;
                }
            }
            return best_e;
        }

        size_t S = cand.size();
        if (S == 1) {
            uint64_t r = cand[0] ^ cur_f;
            if (r != 0ULL) return __builtin_ctzll(r);
        }

        int cnt1[64]{};
        for (uint64_t x : cand) {
            uint64_t r = x ^ cur_f;
            while (r) {
                int b = __builtin_ctzll(r);
                ++cnt1[b];
                r &= r - 1;
            }
        }

        // Forced active move check when exact
        if (exact_known) {
            int best_forced = -1;
            double best_ent = -1.0;
            for (int e = 0; e < M; ++e) {
                if (cnt1[e] == (int)S) {
                    uint64_t nf = cur_f ^ (1ULL << e);
                    int hist_u[16]{};
                    for (uint64_t x : cand) ++hist_u[vis_count(x ^ nf)];
                    double ent = 0.0;
                    for (int u = 0; u <= n; ++u) {
                        if (hist_u[u] > 0) {
                            double p = (double)hist_u[u] / (double)S;
                            ent -= p * log2(p);
                        }
                    }
                    if (ent > best_ent + 1e-12) {
                        best_ent = ent;
                        best_forced = e;
                    }
                }
            }
            if (best_forced != -1) return best_forced;
        }

        // Exact Bellman DP for small exact belief states
        if (exact_known && S <= 240) {
            int dp_move = bellman_best_move(cand, cur_f);
            if (dp_move != -1) return dp_move;
        }

        // 1-ply ranking + 2-ply lookahead on top candidates
        vector<pair<double, int>> ranked;
        ranked.reserve(M);
        for (int e = 0; e < M; ++e) {
            if (exact_known && cnt1[e] == 0) continue;
            if (!exact_known && cnt1[e] == 0 && flip_cnt[e] >= 2) continue;
            double sc = eval_move_1ply(cand, cur_f, e);
            ranked.push_back({sc, e});
        }
        if (ranked.empty()) {
            for (int e = 0; e < M; ++e) {
                ranked.push_back({eval_move_1ply(cand, cur_f, e), e});
            }
        }
        sort(ranked.begin(), ranked.end());

        int top_k = min((int)ranked.size(), 8);
        double best_2ply = 1e18;
        int best_e = ranked[0].second;
        double invS = 1.0 / (double)S;

        for (int idx = 0; idx < top_k; ++idx) {
            int e = ranked[idx].second;
            uint64_t nf = cur_f ^ (1ULL << e);
            vector<vector<uint64_t>> bkt(n + 1);
            for (uint64_t x : cand) {
                bkt[vis_count(x ^ nf)].push_back(x);
            }

            double val2 = 1.0;
            for (int u = 0; u < n; ++u) {
                size_t bu = bkt[u].size();
                if (bu == 0) continue;
                if (bu == 1) {
                    val2 += (bu * invS) * (double)__builtin_popcountll(bkt[u][0] ^ nf);
                } else {
                    int c1_u[64]{};
                    for (uint64_t x : bkt[u]) {
                        uint64_t r = x ^ nf;
                        while (r) {
                            int b = __builtin_ctzll(r);
                            ++c1_u[b];
                            r &= r - 1;
                        }
                    }
                    double best_sub = 1e18;
                    bool any_forced = false;
                    for (int e2 = 0; e2 < M; ++e2) {
                        if (c1_u[e2] == (int)bu) {
                            any_forced = true;
                            double s2 = eval_move_1ply(bkt[u], nf, e2);
                            if (s2 < best_sub) best_sub = s2;
                        }
                    }
                    if (!any_forced) {
                        for (int e2 = 0; e2 < M; ++e2) {
                            if (c1_u[e2] > 0) {
                                double s2 = eval_move_1ply(bkt[u], nf, e2);
                                if (s2 < best_sub) best_sub = s2;
                            }
                        }
                    }
                    if (best_sub > 1e17) {
                        best_sub = heuristic_ctg(bkt[u], nf);
                    }
                    val2 += (bu * invS) * best_sub;
                }
            }

            if (val2 < best_2ply - 1e-11) {
                best_2ply = val2;
                best_e = e;
            }
        }

        return best_e;
    }

    void solve() {
        for (int turn = 0; turn < 500; ++turn) {
            int e = choose_move();
            cur_f ^= (1ULL << e);
            ++flip_cnt[e];
            cout << segs[e].l << ' ' << segs[e].r << '\n' << flush;

            int v;
            if (!(cin >> v) || v < 0) return;
            if (v == n) return;
            add_observation(cur_f, v);
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, v0;
    if (!(cin >> n)) return 0;
    if (!(cin >> v0)) return 0;
    if (v0 < 0 || v0 >= n) return 0;

    Solver solver(n);
    solver.add_observation(0ULL, v0);
    solver.solve();
    return 0;
}
