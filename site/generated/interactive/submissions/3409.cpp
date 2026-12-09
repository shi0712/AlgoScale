#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    if (n <= 1) {
        cout << "!\n";
        cout.flush();
        return 0;
    }

    int m = n - 1;

    auto ask = [&](int v, const string& b) -> int {
        cout << "? " << v << " " << b << "\n";
        cout.flush();
        int ans;
        if (!(cin >> ans) || ans < 0) {
            exit(0);
        }
        return ans;
    };

    // Precompute Lindstrom coin-weighing dimensions
    vector<int> R = {1}, C = {1};
    while (C.back() < m) {
        int r = R.back(), c = C.back();
        R.push_back(2 * r + 1);
        C.push_back(2 * c + r);
    }

    auto build_cw = [&](auto& self, int k) -> vector<vector<int>> {
        if (k == 0) return {{1}};
        auto sub = self(self, k - 1);
        int r = R[k - 1], c = C[k - 1];
        vector<vector<int>> M(2 * r + 1, vector<int>(2 * c + r, 0));
        for (int i = 0; i < r; ++i) {
            for (int j = 0; j < c; ++j) {
                M[2 * i][j] = sub[i][j];
                M[2 * i][c + j] = sub[i][j];
                M[2 * i + 1][j] = sub[i][j];
                M[2 * i + 1][c + j] = 1 - sub[i][j];
            }
            M[2 * i][2 * c + i] = 1;
        }
        for (int j = 0; j < c; ++j) {
            M[2 * r][c + j] = 1;
        }
        return M;
    };

    auto decode_cw = [&](auto& self, int k, const vector<int>& sums) -> vector<int> {
        if (k == 0) return {sums[0]};
        int r = R[k - 1], c = C[k - 1];
        int sY = sums[2 * r];
        vector<int> sX(r), sY_vec(r), Z(r);
        for (int i = 0; i < r; ++i) {
            int q1 = sums[2 * i];
            int q2 = sums[2 * i + 1];
            int val = q1 + q2 - sY;
            Z[i] = val & 1;
            sX[i] = val >> 1;
            sY_vec[i] = q1 - sX[i] - Z[i];
        }
        auto X = self(self, k - 1, sX);
        auto Y = self(self, k - 1, sY_vec);
        vector<int> res;
        res.reserve(2 * c + r);
        res.insert(res.end(), X.begin(), X.end());
        res.insert(res.end(), Y.begin(), Y.end());
        res.insert(res.end(), Z.begin(), Z.end());
        return res;
    };

    // Recover 0/1 indicator vector over `elems` given a subset-sum oracle
    auto recover_binary_vector = [&](const vector<int>& elems, const auto& subset_sum_oracle) -> vector<int> {
        int total = (int)elems.size();
        vector<int> result;
        result.reserve(total);
        int offset = 0;
        while (offset < total) {
            int rem = total - offset;
            int k = (int)C.size() - 1;
            while (k > 0 && C[k] > rem) --k;
            int len = C[k];
            auto M = build_cw(build_cw, k);
            vector<int> sums(R[k], 0);
            for (int i = 0; i < R[k]; ++i) {
                vector<int> sub;
                for (int j = 0; j < len; ++j) {
                    if (M[i][j]) sub.push_back(elems[offset + j]);
                }
                sums[i] = sub.empty() ? 0 : subset_sum_oracle(sub);
            }
            auto dec = decode_cw(decode_cw, k, sums);
            result.insert(result.end(), dec.begin(), dec.end());
            offset += len;
        }
        return result;
    };

    // Phase 1: Recover orientation vector x relative to root r = 1
    // x[i] = 1 iff dist(s_i, 1) < dist(f_i, 1)
    string zeros(m, '0');
    int q1_zero = ask(1, zeros);

    vector<int> all_edges(m);
    iota(all_edges.begin(), all_edges.end(), 0);

    vector<int> x_vec = recover_binary_vector(all_edges, [&](const vector<int>& sub) -> int {
        string b = zeros;
        for (int idx : sub) b[idx] = '1';
        int ans = ask(1, b);
        return (q1_zero + (int)sub.size() - ans) / 2;
    });

    string x_str(m, '0');
    for (int i = 0; i < m; ++i) {
        if (x_vec[i]) x_str[i] = '1';
    }

    auto query_intersection = [&](int v, int dv, const vector<int>& sub) -> int {
        if (sub.empty()) return 0;
        string b = x_str;
        for (int idx : sub) {
            b[idx] = (b[idx] == '0' ? '1' : '0');
        }
        int ans = ask(v, b);
        return (dv + (int)sub.size() - ans) / 2;
    };

    // Phase 2.1: Query depths of all vertices from root 1
    vector<int> depth(n + 1, 0);
    int max_depth = 0;
    for (int v = 2; v <= n; ++v) {
        depth[v] = ask(v, x_str);
        max_depth = max(max_depth, depth[v]);
    }

    vector<vector<int>> L(max_depth + 1);
    for (int v = 1; v <= n; ++v) {
        L[depth[v]].push_back(v);
    }

    vector<int> par(n + 1, 0);
    vector<int> edge_to_par(n + 1, -1);
    vector<vector<int>> children(n + 1);
    vector<int> U = all_edges;

    // Helper for solving long singleton chains via centroid divide-and-conquer
    auto solve_chain = [&](auto& self, const vector<int>& chain_verts, int top_par, const vector<int>& chain_edges) -> void {
        int k = (int)chain_verts.size();
        if (k == 1) {
            int v = chain_verts[0];
            int e = chain_edges[0];
            par[v] = top_par;
            edge_to_par[v] = e;
            children[top_par].push_back(v);
            return;
        }
        int mid = k / 2;
        int v_mid = chain_verts[mid - 1];
        vector<int> in_left_vec = recover_binary_vector(chain_edges, [&](const vector<int>& sub) -> int {
            return query_intersection(v_mid, depth[v_mid], sub);
        });
        vector<int> left_edges, right_edges;
        for (int i = 0; i < k; ++i) {
            if (in_left_vec[i]) left_edges.push_back(chain_edges[i]);
            else right_edges.push_back(chain_edges[i]);
        }
        vector<int> left_verts(chain_verts.begin(), chain_verts.begin() + mid);
        vector<int> right_verts(chain_verts.begin() + mid, chain_verts.end());
        self(self, left_verts, top_par, left_edges);
        self(self, right_verts, v_mid, right_edges);
    };

    mt19937 rng(42);

    // Phase 2.2: Reconstruct tree level by level
    for (int d = 1; d <= max_depth; ) {
        int k = 0;
        while (d + k <= max_depth && (int)L[d + k].size() == 1) {
            ++k;
        }
        if (k >= 25) {
            int z = L[d + k - 1][0];
            vector<int> in_z = recover_binary_vector(U, [&](const vector<int>& sub) -> int {
                return query_intersection(z, depth[z], sub);
            });
            vector<int> chain_edges, next_U;
            for (int i = 0; i < (int)U.size(); ++i) {
                if (in_z[i]) chain_edges.push_back(U[i]);
                else next_U.push_back(U[i]);
            }
            vector<int> chain_verts(k);
            for (int j = 0; j < k; ++j) chain_verts[j] = L[d + j][0];
            solve_chain(solve_chain, chain_verts, L[d - 1][0], chain_edges);
            U = move(next_U);
            d += k;
            continue;
        }

        const auto& prev_level = L[d - 1];
        int A = (int)prev_level.size();
        vector<int> prev_pos(n + 1, -1);
        for (int a = 0; a < A; ++a) prev_pos[prev_level[a]] = a;

        // Precompute BFS order of known tree up to depth d - 1
        vector<int> bfs_nodes;
        for (int dd = 0; dd <= d - 1; ++dd) {
            for (int u : L[dd]) bfs_nodes.push_back(u);
        }

        for (int v : L[d]) {
            int B = (int)U.size();
            vector<pair<int, int>> C_pairs;
            C_pairs.reserve((size_t)A * B);
            for (int a = 0; a < A; ++a) {
                for (int b = 0; b < B; ++b) {
                    C_pairs.emplace_back(a, b);
                }
            }

            vector<int> wt_A(A, 0), wt_B(B, 0), sub_wt(n + 1, 0), g_val(n + 1, 0);
            vector<int> best_g(n + 1, 0), best_in_S(B, 0);

            while (C_pairs.size() > 1) {
                fill(wt_A.begin(), wt_A.end(), 0);
                fill(wt_B.begin(), wt_B.end(), 0);
                for (const auto& [a, b] : C_pairs) {
                    wt_A[a]++;
                    wt_B[b]++;
                }

                // Propagate weights bottom-up on known tree up to depth d - 1
                for (int u : bfs_nodes) sub_wt[u] = 0;
                for (int a = 0; a < A; ++a) sub_wt[prev_level[a]] = wt_A[a];
                for (int idx = (int)bfs_nodes.size() - 1; idx >= 1; --idx) {
                    int u = bfs_nodes[idx];
                    sub_wt[par[u]] += sub_wt[u];
                }

                vector<int> active_b;
                for (int b = 0; b < B; ++b) {
                    if (wt_B[b] > 0) active_b.push_back(b);
                }
                sort(active_b.begin(), active_b.end(), [&](int i, int j) {
                    return wt_B[i] > wt_B[j];
                });

                int num_trials = (C_pairs.size() > 2000 ? 8 : 20);
                double best_entropy = -1.0;
                int best_max_bucket = (int)C_pairs.size() + 1;
                vector<int> bucket_counts(d + 2, 0);

                for (int trial = 0; trial < num_trials; ++trial) {
                    // Generate candidate g labeling on known tree
                    g_val[1] = 0;
                    for (int u : bfs_nodes) {
                        if (sub_wt[u] == 0) {
                            for (int ch : children[u]) g_val[ch] = g_val[u];
                            continue;
                        }
                        vector<int> act_ch;
                        for (int ch : children[u]) {
                            if (sub_wt[ch] > 0) act_ch.push_back(ch);
                            else g_val[ch] = g_val[u];
                        }
                        if (act_ch.size() == 1) {
                            int step = (trial % 2 == 0) ? (rng() & 1) : ((depth[u] % 2 == 0) ? 1 : 0);
                            g_val[act_ch[0]] = g_val[u] + step;
                        } else if (act_ch.size() > 1) {
                            shuffle(act_ch.begin(), act_ch.end(), rng);
                            sort(act_ch.begin(), act_ch.end(), [&](int x, int y) {
                                return sub_wt[x] > sub_wt[y];
                            });
                            int w0 = 0, w1 = 0;
                            for (int ch : act_ch) {
                                if (w0 <= w1) {
                                    g_val[ch] = g_val[u];
                                    w0 += sub_wt[ch];
                                } else {
                                    g_val[ch] = g_val[u] + 1;
                                    w1 += sub_wt[ch];
                                }
                            }
                        }
                    }

                    // Generate candidate in_S on U
                    vector<int> cand_in_S(B, 0);
                    if (trial == num_trials - 1 && active_b.size() <= 1) {
                        // All zeros fallback
                    } else {
                        int s0 = 0, s1 = 0;
                        vector<int> order = active_b;
                        if (trial > 0 && order.size() > 2) {
                            // Slight random perturbation after trial 0
                            for (size_t i = 0; i + 1 < order.size(); ++i) {
                                if (rng() % 3 == 0) swap(order[i], order[i + 1]);
                            }
                        }
                        for (int b : order) {
                            if (s0 <= s1) {
                                cand_in_S[b] = 0;
                                s0 += wt_B[b];
                            } else {
                                cand_in_S[b] = 1;
                                s1 += wt_B[b];
                            }
                        }
                    }

                    fill(bucket_counts.begin(), bucket_counts.end(), 0);
                    for (const auto& [a, b] : C_pairs) {
                        int out = g_val[prev_level[a]] + cand_in_S[b];
                        bucket_counts[out]++;
                    }

                    int max_b = 0;
                    double ent = 0.0;
                    double inv_N = 1.0 / (double)C_pairs.size();
                    for (int cnt : bucket_counts) {
                        if (cnt > 0) {
                            max_b = max(max_b, cnt);
                            double p = cnt * inv_N;
                            ent -= p * log2(p);
                        }
                    }

                    if (max_b < (int)C_pairs.size()) {
                        if (ent > best_entropy + 1e-9 || (abs(ent - best_entropy) <= 1e-9 && max_b < best_max_bucket)) {
                            best_entropy = ent;
                            best_max_bucket = max_b;
                            best_g = g_val;
                            best_in_S = cand_in_S;
                        }
                    }
                }

                // Build query edge subset S from best_g and best_in_S
                vector<int> S;
                for (int dd = 1; dd <= d - 1; ++dd) {
                    for (int u : L[dd]) {
                        if (best_g[u] - best_g[par[u]] == 1) {
                            S.push_back(edge_to_par[u]);
                        }
                    }
                }
                for (int b = 0; b < B; ++b) {
                    if (best_in_S[b]) S.push_back(U[b]);
                }

                int actual_out = query_intersection(v, d, S);
                vector<pair<int, int>> next_C;
                for (const auto& [a, b] : C_pairs) {
                    if (best_g[prev_level[a]] + best_in_S[b] == actual_out) {
                        next_C.emplace_back(a, b);
                    }
                }
                C_pairs = move(next_C);
            }

            auto [best_a, best_b] = C_pairs[0];
            int w = prev_level[best_a];
            int e = U[best_b];
            par[v] = w;
            edge_to_par[v] = e;
            children[w].push_back(v);
            U.erase(U.begin() + best_b);
        }

        ++d;
    }

    // Reconstruct directed endpoints (s_i, f_i) for all edges 0 .. m-1
    vector<int> s_ans(m), f_ans(m);
    for (int v = 2; v <= n; ++v) {
        int e = edge_to_par[v];
        int p = par[v];
        if (x_vec[e] == 1) {
            s_ans[e] = p;
            f_ans[e] = v;
        } else {
            s_ans[e] = v;
            f_ans[e] = p;
        }
    }

    cout << "!";
    for (int i = 0; i < m; ++i) {
        cout << " " << s_ans[i] << " " << f_ans[i];
    }
    cout << "\n";
    cout.flush();

    return 0;
}
