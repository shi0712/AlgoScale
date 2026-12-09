#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int R, C;
    if (!(cin >> R >> C)) return 0;
    vector<string> grid(R);
    for (int i = 0; i < R; ++i) {
        cin >> grid[i];
    }

    // 0: N, 1: E, 2: S, 3: W
    const int dr[4] = {-1, 0, 1, 0};
    const int dc[4] = {0, 1, 0, -1};

    // Assign IDs to open cells and states (cell, dir)
    vector<vector<int>> cell_id(R, vector<int>(C, -1));
    vector<pair<int, int>> cell_pos;
    for (int i = 0; i < R; ++i) {
        for (int j = 0; j < C; ++j) {
            if (grid[i][j] == '.') {
                cell_id[i][j] = (int)cell_pos.size();
                cell_pos.push_back({i, j});
            }
        }
    }

    int num_cells = (int)cell_pos.size();
    int N = num_cells * 4;

    // Connected components of open cells
    vector<int> comp(num_cells, -1);
    vector<int> comp_center_cell; // -1 if centroid is not an open cell in the component
    int num_comps = 0;
    for (int i = 0; i < num_cells; ++i) {
        if (comp[i] != -1) continue;
        int cid = num_comps++;
        queue<int> q;
        q.push(i);
        comp[i] = cid;
        long long sum_r = 0, sum_c = 0;
        int cnt = 0;
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            auto [r, c] = cell_pos[u];
            sum_r += r;
            sum_c += c;
            cnt++;
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr >= 0 && nr < R && nc >= 0 && nc < C && cell_id[nr][nc] != -1) {
                    int v = cell_id[nr][nc];
                    if (comp[v] == -1) {
                        comp[v] = cid;
                        q.push(v);
                    }
                }
            }
        }
        int center = -1;
        if (sum_r % cnt == 0 && sum_c % cnt == 0) {
            int cr = (int)(sum_r / cnt);
            int cc = (int)(sum_c / cnt);
            if (cr >= 0 && cr < R && cc >= 0 && cc < C && cell_id[cr][cc] != -1 && comp[cell_id[cr][cc]] == cid) {
                center = cell_id[cr][cc];
            }
        }
        comp_center_cell.push_back(center);
    }

    // Build transitions and observations
    // Action 0: left, 1: right, 2: step
    vector<int> obs(N);
    vector<array<int, 3>> nxt(N);
    vector<vector<int>> inv[3];
    for (int a = 0; a < 3; ++a) inv[a].resize(N);

    for (int cid = 0; cid < num_cells; ++cid) {
        auto [r, c] = cell_pos[cid];
        for (int d = 0; d < 4; ++d) {
            int u = cid * 4 + d;
            int dist = 0;
            int nr = r + dr[d], nc = c + dc[d];
            while (nr >= 0 && nr < R && nc >= 0 && nc < C && grid[nr][nc] == '.') {
                dist++;
                nr += dr[d];
                nc += dc[d];
            }
            obs[u] = dist;
            nxt[u][0] = cid * 4 + ((d + 3) & 3);
            nxt[u][1] = cid * 4 + ((d + 1) & 3);
            if (dist > 0) {
                int ncid = cell_id[r + dr[d]][c + dc[d]];
                nxt[u][2] = ncid * 4 + d;
            } else {
                nxt[u][2] = u;
            }
            for (int a = 0; a < 3; ++a) {
                inv[a][nxt[u][a]].push_back(u);
            }
        }
    }

    // Hopcroft's algorithm for Moore machine equivalence classes
    vector<vector<int>> blocks;
    vector<int> eq(N, -1), pos(N, -1);
    {
        vector<int> obs_to_block(105, -1);
        for (int u = 0; u < N; ++u) {
            int d = obs[u];
            if (obs_to_block[d] == -1) {
                obs_to_block[d] = (int)blocks.size();
                blocks.emplace_back();
            }
            int b = obs_to_block[d];
            eq[u] = b;
            pos[u] = (int)blocks[b].size();
            blocks[b].push_back(u);
        }
    }

    vector<int> worklist;
    vector<char> in_worklist(N + 5, 0);
    for (int b = 0; b < (int)blocks.size(); ++b) {
        worklist.push_back(b);
        in_worklist[b] = 1;
    }

    vector<vector<int>> split_list(N + 5);
    vector<int> touched;

    while (!worklist.empty()) {
        int B = worklist.back();
        worklist.pop_back();
        in_worklist[B] = 0;

        for (int a = 0; a < 3; ++a) {
            for (int v : blocks[B]) {
                for (int u : inv[a][v]) {
                    int b = eq[u];
                    if (split_list[b].empty()) touched.push_back(b);
                    split_list[b].push_back(u);
                }
            }
            for (int b : touched) {
                if (split_list[b].size() < blocks[b].size()) {
                    int new_b = (int)blocks.size();
                    blocks.emplace_back();
                    for (int u : split_list[b]) {
                        int p = pos[u];
                        int last = blocks[b].back();
                        blocks[b][p] = last;
                        pos[last] = p;
                        blocks[b].pop_back();

                        eq[u] = new_b;
                        pos[u] = (int)blocks[new_b].size();
                        blocks[new_b].push_back(u);
                    }
                    if (in_worklist[b]) {
                        worklist.push_back(new_b);
                        in_worklist[new_b] = 1;
                    } else {
                        if (blocks[new_b].size() <= blocks[b].size()) {
                            worklist.push_back(new_b);
                            in_worklist[new_b] = 1;
                        } else {
                            worklist.push_back(b);
                            in_worklist[b] = 1;
                        }
                    }
                }
                split_list[b].clear();
            }
            touched.clear();
        }
    }

    int num_eq = (int)blocks.size();

    // Helper arrays for fast checks
    vector<int> eq_first_comp(num_eq, -1);
    vector<int> eq_count(num_eq, 0);
    vector<char> eq_multi_comp(num_eq, 0);
    vector<int> used_eq;

    auto is_all_same_cell = [&](const vector<int>& S) -> int {
        int c0 = S[0] >> 2;
        for (int u : S) {
            if ((u >> 2) != c0) return -1;
        }
        return c0;
    };

    auto has_solvable_state = [&](const vector<int>& S) -> bool {
        used_eq.clear();
        for (int u : S) {
            int e = eq[u];
            int c = comp[u >> 2];
            if (eq_count[e] == 0) {
                used_eq.push_back(e);
                eq_first_comp[e] = c;
                eq_multi_comp[e] = 0;
            } else if (eq_first_comp[e] != c) {
                eq_multi_comp[e] = 1;
            }
            eq_count[e]++;
        }
        bool solvable = false;
        for (int e : used_eq) {
            if (!eq_multi_comp[e]) {
                if (eq_count[e] == 1 || comp_center_cell[eq_first_comp[e]] != -1) {
                    solvable = true;
                }
            }
            eq_count[e] = 0;
        }
        return solvable;
    };

    vector<int> cell_mark(num_cells, 0);
    int mark_timer = 0;

    auto eval_leaf = [&](const vector<int>& S) -> pair<double, bool> {
        if (is_all_same_cell(S) != -1) return {0.0, true};
        if (!has_solvable_state(S)) return {0.0, true};
        mark_timer++;
        int distinct_cells = 0;
        for (int u : S) {
            int c = u >> 2;
            if (cell_mark[c] != mark_timer) {
                cell_mark[c] = mark_timer;
                distinct_cells++;
            }
        }
        double score = 1.0 + log2((double)distinct_cells) + 0.25 * log2((double)S.size());
        return {score, false};
    };

    // Lookahead search
    // prev_act: -1 none, 0 left, 1 right, 2 step
    function<pair<double, bool>(const vector<int>&, int, int, int)> search =
        [&](const vector<int>& S, int depth, int prev_act, int turn_streak) -> pair<double, bool> {
        if (is_all_same_cell(S) != -1) return {0.0, true};
        if (!has_solvable_state(S)) return {0.0, true};
        if (depth == 0) {
            return eval_leaf(S);
        }

        int cur_d = obs[S[0]];
        double best_cost = 1e18;
        bool best_prog = false;

        for (int a = 0; a < 3; ++a) {
            if (a == 2 && cur_d == 0) continue;
            // Prune redundant turn sequences
            if (a == 0 && prev_act == 1) continue;
            if (a == 1 && prev_act == 0) continue;
            if (a == 0 && prev_act == 0 && turn_streak >= 2) continue;
            if (a == 1 && prev_act == 1 && turn_streak >= 1) continue; // LL covers 180 deg

            // Partition S by next observation
            vector<pair<int, int>> pairs;
            pairs.reserve(S.size());
            for (int u : S) {
                int v = nxt[u][a];
                pairs.push_back({obs[v], v});
            }
            sort(pairs.begin(), pairs.end());

            int num_buckets = 0;
            for (size_t i = 0; i < pairs.size(); ) {
                size_t j = i;
                while (j < pairs.size() && pairs[j].first == pairs[i].first) j++;
                num_buckets++;
                i = j;
            }

            double expected_cost = 1.0;
            bool any_prog = (num_buckets > 1);
            int next_streak = (a == prev_act && a != 2) ? (turn_streak + 1) : (a != 2 ? 1 : 0);

            for (size_t i = 0; i < pairs.size(); ) {
                size_t j = i;
                vector<int> sub;
                while (j < pairs.size() && pairs[j].first == pairs[i].first) {
                    sub.push_back(pairs[j].second);
                    j++;
                }
                auto [c, p] = search(sub, depth - 1, a, next_streak);
                expected_cost += ((double)sub.size() / (double)S.size()) * c;
                if (p) any_prog = true;
                i = j;
            }

            if (expected_cost < best_cost - 1e-9 || (fabs(expected_cost - best_cost) <= 1e-9 && any_prog && !best_prog)) {
                best_cost = expected_cost;
                best_prog = any_prog;
            }
        }
        return {best_cost, best_prog};
    };

    // BFS to walk a state u to target_cell
    auto bfs_to_cell = [&](int start_u, int target_cell) -> vector<int> {
        vector<int> par(N, -1), par_act(N, -1);
        queue<int> q;
        q.push(start_u);
        par[start_u] = start_u;
        int goal_u = -1;
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            if ((u >> 2) == target_cell) {
                goal_u = u;
                break;
            }
            for (int a = 0; a < 3; ++a) {
                if (a == 2 && obs[u] == 0) continue;
                int v = nxt[u][a];
                if (par[v] == -1) {
                    par[v] = u;
                    par_act[v] = a;
                    q.push(v);
                }
            }
        }
        vector<int> path;
        int cur = goal_u;
        while (cur != start_u) {
            path.push_back(par_act[cur]);
            cur = par[cur];
        }
        reverse(path.begin(), path.end());
        return path;
    };

    // BFS to distinguish two non-equivalent states u0, v0
    auto bfs_distinguish = [&](int u0, int v0) -> vector<int> {
        vector<int> par(N, -1), par_act(N, -1);
        queue<pair<int, int>> q;
        q.push({u0, v0});
        par[u0] = u0;
        int goal_u = -1;
        while (!q.empty()) {
            auto [u, v] = q.front();
            q.pop();
            if (obs[u] != obs[v]) {
                goal_u = u;
                break;
            }
            for (int a = 0; a < 3; ++a) {
                if (a == 2 && obs[u] == 0) continue;
                int nu = nxt[u][a];
                int nv = nxt[v][a];
                if (par[nu] == -1) {
                    par[nu] = u;
                    par_act[nu] = a;
                    q.push({nu, nv});
                }
            }
        }
        vector<int> path;
        int cur = goal_u;
        while (cur != u0) {
            path.push_back(par_act[cur]);
            cur = par[cur];
        }
        reverse(path.begin(), path.end());
        return path;
    };

    vector<int> S(N);
    iota(S.begin(), S.end(), 0);

    deque<int> planned_actions;
    int last_S_size = N + 1;
    const char* act_str[3] = {"left", "right", "step"};

    int d;
    while (cin >> d) {
        if (d < 0) return 0;

        // Filter S by observation d
        vector<int> next_S;
        next_S.reserve(S.size());
        for (int u : S) {
            if (obs[u] == d) next_S.push_back(u);
        }
        S.swap(next_S);

        if (S.empty()) return 0;

        // Check YES
        int ans_cell = is_all_same_cell(S);
        if (ans_cell != -1) {
            auto [r, c] = cell_pos[ans_cell];
            cout << "yes " << (r + 1) << ' ' << (c + 1) << '\n' << flush;
            return 0;
        }

        // Check NO
        if (!has_solvable_state(S)) {
            cout << "no\n" << flush;
            return 0;
        }

        // If S shrank, clear any fallback plan so we can re-evaluate
        if ((int)S.size() < last_S_size) {
            planned_actions.clear();
        }
        last_S_size = (int)S.size();

        int chosen_act = -1;

        if (!planned_actions.empty()) {
            chosen_act = planned_actions.front();
            planned_actions.pop_front();
        } else {
            // Check if all states in S are in the same equivalence class
            bool all_same_eq = true;
            int e0 = eq[S[0]];
            for (int u : S) {
                if (eq[u] != e0) {
                    all_same_eq = false;
                    break;
                }
            }

            if (all_same_eq) {
                // Walk all states to the component's centroid
                int target = comp_center_cell[comp[S[0] >> 2]];
                auto path = bfs_to_cell(S[0], target);
                for (int a : path) planned_actions.push_back(a);
                chosen_act = planned_actions.front();
                planned_actions.pop_front();
            } else {
                // Choose lookahead depth based on |S|
                int depth = 1;
                if (S.size() <= 50) depth = 4;
                else if (S.size() <= 300) depth = 3;
                else if (S.size() <= 2000) depth = 2;
                else depth = 1;

                double best_cost = 1e18;
                bool best_prog = false;

                for (int a = 0; a < 3; ++a) {
                    if (a == 2 && d == 0) continue;

                    vector<pair<int, int>> pairs;
                    pairs.reserve(S.size());
                    for (int u : S) {
                        int v = nxt[u][a];
                        pairs.push_back({obs[v], v});
                    }
                    sort(pairs.begin(), pairs.end());

                    int num_buckets = 0;
                    for (size_t i = 0; i < pairs.size(); ) {
                        size_t j = i;
                        while (j < pairs.size() && pairs[j].first == pairs[i].first) j++;
                        num_buckets++;
                        i = j;
                    }

                    double expected_cost = 1.0;
                    bool any_prog = (num_buckets > 1);
                    int next_streak = (a != 2 ? 1 : 0);

                    for (size_t i = 0; i < pairs.size(); ) {
                        size_t j = i;
                        vector<int> sub;
                        while (j < pairs.size() && pairs[j].first == pairs[i].first) {
                            sub.push_back(pairs[j].second);
                            j++;
                        }
                        auto [c, p] = search(sub, depth - 1, a, next_streak);
                        expected_cost += ((double)sub.size() / (double)S.size()) * c;
                        if (p) any_prog = true;
                        i = j;
                    }

                    if (expected_cost < best_cost - 1e-9 || (fabs(expected_cost - best_cost) <= 1e-9 && any_prog && !best_prog)) {
                        best_cost = expected_cost;
                        best_prog = any_prog;
                        chosen_act = a;
                    }
                }

                if (!best_prog) {
                    // Fallback: BFS to distinguish two non-equivalent states in S
                    int u0 = S[0], v0 = -1;
                    for (int u : S) {
                        if (eq[u] != eq[u0]) {
                            v0 = u;
                            break;
                        }
                    }
                    auto path = bfs_distinguish(u0, v0);
                    for (int a : path) planned_actions.push_back(a);
                    chosen_act = planned_actions.front();
                    planned_actions.pop_front();
                }
            }
        }

        cout << act_str[chosen_act] << '\n' << flush;

        // Advance all states in S by chosen_act
        for (int& u : S) {
            u = nxt[u][chosen_act];
        }
    }

    return 0;
}
