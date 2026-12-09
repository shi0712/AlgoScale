#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n) || n <= 0) {
        return 0;
    }

    if (n == 2) {
        cout << "! 1 2\n";
        cout.flush();
        return 0;
    }

    auto ask = [&](const vector<int>& q) -> int {
        cout << "? " << q.size();
        for (int x : q) {
            cout << ' ' << x;
        }
        cout << '\n';
        cout.flush();
        int res;
        if (!(cin >> res) || res == -1) {
            exit(0);
        }
        return res;
    };

    vector<int> r_mod(n + 1, 0);
    int m = 1;

    // Regime 1: 2 * m < n
    while (2 * m < n) {
        int mod2 = 2 * m;
        vector<vector<int>> B(m);
        for (int i = 1; i <= n; ++i) {
            B[r_mod[i]].push_back(i);
        }

        vector<int> c0(m, 0), c1(m, 0);
        for (int v = 1; v <= n; ++v) {
            int rem_m = v % m;
            if (v % mod2 == rem_m) {
                c0[rem_m]++;
            } else {
                c1[rem_m]++;
            }
        }

        // Weighted DSU over F_2: node 0 is fixed to value 0
        vector<int> parent(n + 2), diff(n + 2, 0);
        iota(parent.begin(), parent.end(), 0);

        auto ensure_dsu = [&](int id) {
            while ((int)parent.size() <= id) {
                int cur = (int)parent.size();
                parent.push_back(cur);
                diff.push_back(0);
            }
        };

        auto find_root = [&](auto& self, int x) -> pair<int, int> {
            if (parent[x] == x) return {x, 0};
            auto [rt, px] = self(self, parent[x]);
            parent[x] = rt;
            diff[x] ^= px;
            return {rt, diff[x]};
        };

        auto merge = [&](int x, int y, int w) -> bool {
            auto [rx, px] = find_root(find_root, x);
            auto [ry, py] = find_root(find_root, y);
            if (rx == ry) return false;
            if (ry == 0) {
                swap(rx, ry);
                swap(px, py);
            }
            parent[ry] = rx;
            diff[ry] = px ^ py ^ w;
            return true;
        };

        auto propagate = [&]() {
            bool changed = true;
            while (changed) {
                changed = false;
                for (int r = 0; r < m; ++r) {
                    int sz = (int)B[r].size();
                    int non_zero = 0;
                    int z = -1;
                    int main_c = -1;
                    bool same_other = true;
                    for (int u : B[r]) {
                        int ru = find_root(find_root, u).first;
                        if (ru != 0) {
                            non_zero++;
                            if (main_c == -1) {
                                main_c = ru;
                            } else if (main_c != ru) {
                                same_other = false;
                            }
                        }
                    }

                    if (non_zero == 0) {
                        continue;
                    } else if (non_zero == 1) {
                        int sum0 = 0;
                        for (int u : B[r]) {
                            auto [ru, pu] = find_root(find_root, u);
                            if (ru == 0) sum0 += pu;
                            else z = u;
                        }
                        int bit_z = c1[r] - sum0;
                        if (merge(z, 0, bit_z)) changed = true;
                    } else if (non_zero == sz && same_other) {
                        if (c0[r] != c1[r]) {
                            int sum0 = 0;
                            for (int u : B[r]) {
                                sum0 += find_root(find_root, u).second;
                            }
                            int val_c = (sum0 == c1[r]) ? 0 : 1;
                            if (merge(main_c, 0, val_c)) changed = true;
                        }
                    } else if (non_zero == sz) {
                        // Check if sz - 1 elements share one non-zero root c and 1 element z has another
                        map<int, int> cnt_root;
                        for (int u : B[r]) {
                            cnt_root[find_root(find_root, u).first]++;
                        }
                        int c_maj = -1;
                        for (auto [rt, cnt] : cnt_root) {
                            if (cnt == sz - 1) c_maj = rt;
                        }
                        if (c_maj != -1) {
                            int sum0 = 0;
                            for (int u : B[r]) {
                                auto [ru, pu] = find_root(find_root, u);
                                if (ru == c_maj) sum0 += pu;
                                else z = u;
                            }
                            if (c0[r] != c1[r]) {
                                int val_c = (sum0 == c1[r] || sum0 == c1[r] - 1) ? 0 : 1;
                                if (merge(c_maj, 0, val_c)) changed = true;
                            } else {
                                int rel = c1[r] - sum0;
                                if (merge(z, c_maj, rel)) changed = true;
                            }
                        }
                    }
                }
            }
        };

        if (m == 1) {
            merge(1, 0, 0);
            for (int i = 2; i <= n; ++i) {
                propagate();
                if (find_root(find_root, i).first != 0) {
                    int ans = ask({1, i});
                    merge(1, i, 1 ^ ans);
                }
            }
            propagate();
        } else {
            auto subset_sum_mod = [&](const vector<int>& items, int need, int target) -> vector<int> {
                int L = (int)items.size();
                if (need < 0 || need > L) return {};
                bitset<256> mask;
                for (int j = 0; j < m; ++j) mask.set(j);
                vector<vector<bitset<256>>> dp(L + 1, vector<bitset<256>>(need + 1));
                dp[0][0].set(0);
                for (int i = 0; i < L; ++i) {
                    int r = r_mod[items[i]] % m;
                    int lim = min(i, need);
                    for (int c = 0; c <= lim; ++c) {
                        dp[i + 1][c] |= dp[i][c];
                        if (c + 1 <= need) {
                            bitset<256> shifted = (r == 0)
                                ? dp[i][c]
                                : (((dp[i][c] << r) | (dp[i][c] >> (m - r))) & mask);
                            dp[i + 1][c + 1] |= shifted;
                        }
                    }
                }
                if (!dp[L][need].test(target)) return {};
                vector<int> chosen;
                int c = need, rem = target;
                for (int i = L - 1; i >= 0; --i) {
                    int r = r_mod[items[i]] % m;
                    int prev_rem = (rem - r + m) % m;
                    if (c >= 1 && dp[i][c - 1].test(prev_rem)) {
                        chosen.push_back(items[i]);
                        --c;
                        rem = prev_rem;
                    }
                }
                return chosen;
            };

            vector<int> Base;
            for (int r_try = 0; r_try < m; ++r_try) {
                if ((int)B[r_try].size() < 3) continue;
                int sz = (int)B[r_try].size();
                int res1 = B[r_try][sz - 1];
                int res2 = B[r_try][sz - 2];
                vector<int> avail;
                for (int i = 1; i <= n; ++i) {
                    if (i != res1 && i != res2) avail.push_back(i);
                }
                int target = (m - r_try) % m;
                Base = subset_sum_mod(avail, 2 * m - 1, target);
                if (!Base.empty()) break;
            }

            vector<bool> in_base(n + 1, false);
            for (int u : Base) in_base[u] = true;

            int V = n + 1;
            int next_vnode = n + 2;

            while (true) {
                propagate();
                bool all_known = true;
                for (int i = 1; i <= n; ++i) {
                    if (find_root(find_root, i).first != 0) {
                        all_known = false;
                        break;
                    }
                }
                if (all_known) break;

                int rv = find_root(find_root, V).first;
                int sum_r = 0;
                for (int u : Base) sum_r = (sum_r + r_mod[u]) % m;
                int r_star = (m - sum_r) % m;

                int chosen_x = -1;
                for (int x : B[r_star]) {
                    if (!in_base[x] && find_root(find_root, x).first != rv) {
                        chosen_x = x;
                        break;
                    }
                }

                if (chosen_x != -1) {
                    vector<int> q = Base;
                    q.push_back(chosen_x);
                    int ans = ask(q);
                    int total_r = sum_r + r_mod[chosen_x];
                    int c_s = (total_r / m) & 1;
                    int rhs = ans ^ c_s;
                    merge(V, chosen_x, rhs);
                    continue;
                }

                int y_outside_v = -1;
                for (int i = 1; i <= n; ++i) {
                    if (find_root(find_root, i).first != rv) {
                        y_outside_v = i;
                        break;
                    }
                }

                if (y_outside_v == -1) {
                    vector<int> v0(n + 1), v1(n + 1);
                    for (int i = 1; i <= n; ++i) {
                        int d = find_root(find_root, i).second;
                        v0[i] = r_mod[i] + d * m;
                        if (v0[i] == 0) v0[i] = mod2;
                        v1[i] = r_mod[i] + (1 ^ d) * m;
                        if (v1[i] == 0) v1[i] = mod2;
                    }
                    int qa = -1, qb = -1, qc = -1;
                    for (int a = 1; a <= n && qa == -1; ++a) {
                        for (int b = a + 1; b <= n && qa == -1; ++b) {
                            for (int c = b + 1; c <= n; ++c) {
                                if ((v0[a] + v0[b] + v0[c]) % 3 != (v1[a] + v1[b] + v1[c]) % 3) {
                                    qa = a;
                                    qb = b;
                                    qc = c;
                                    break;
                                }
                            }
                        }
                    }
                    int ans = ask({qa, qb, qc});
                    int pred0 = ((v0[qa] + v0[qb] + v0[qc]) % 3 == 0) ? 1 : 0;
                    int val_rv = (ans == pred0) ? 0 : 1;
                    merge(V, 0, val_rv);
                    continue;
                }

                int y_in_base = -1;
                for (int u : Base) {
                    if (find_root(find_root, u).first != rv) {
                        y_in_base = u;
                        break;
                    }
                }
                int x_in_v = -1;
                for (int x : B[r_star]) {
                    if (!in_base[x]) {
                        x_in_v = x;
                        break;
                    }
                }

                if (y_in_base != -1 && x_in_v != -1) {
                    int p_vx = find_root(find_root, V).second ^ find_root(find_root, x_in_v).second;
                    int V_new = next_vnode++;
                    ensure_dsu(V_new);
                    merge(V_new, y_in_base, p_vx);
                    in_base[y_in_base] = false;
                    in_base[x_in_v] = true;
                    for (int& u : Base) {
                        if (u == y_in_base) {
                            u = x_in_v;
                            break;
                        }
                    }
                    V = V_new;
                    continue;
                }

                int chosen_w = -1;
                for (int w : Base) {
                    int r_new = (r_star + r_mod[w] - r_mod[y_outside_v] + m) % m;
                    for (int z : B[r_new]) {
                        if (z != y_outside_v && (!in_base[z] || z == w)) {
                            chosen_w = w;
                            break;
                        }
                    }
                    if (chosen_w != -1) break;
                }

                if (chosen_w != -1) {
                    int p_vw = find_root(find_root, V).second ^ find_root(find_root, chosen_w).second;
                    int V_new = next_vnode++;
                    ensure_dsu(V_new);
                    merge(V_new, y_outside_v, p_vw);
                    in_base[chosen_w] = false;
                    in_base[y_outside_v] = true;
                    for (int& u : Base) {
                        if (u == chosen_w) {
                            u = y_outside_v;
                            break;
                        }
                    }
                    V = V_new;
                    continue;
                }

                // General DP fallback using comp(V) U {y_outside_v}
                vector<int> pool;
                for (int i = 1; i <= n; ++i) {
                    if (find_root(find_root, i).first == rv) pool.push_back(i);
                }
                int z0 = pool[0];
                int r_new = r_mod[z0];
                vector<int> avail;
                for (int i = 1; i < (int)pool.size(); ++i) avail.push_back(pool[i]);
                int target = (m - ((r_new + r_mod[y_outside_v]) % m)) % m;
                vector<int> sub = subset_sum_mod(avail, 2 * m - 2, target);
                int xor_sub = 0;
                for (int u : sub) xor_sub ^= find_root(find_root, u).second;
                int V_new = next_vnode++;
                ensure_dsu(V_new);
                merge(V_new, y_outside_v, xor_sub);
                for (int u : Base) in_base[u] = false;
                Base = sub;
                Base.push_back(y_outside_v);
                for (int u : Base) in_base[u] = true;
                V = V_new;
            }
        }

        for (int i = 1; i <= n; ++i) {
            int bit = find_root(find_root, i).second;
            r_mod[i] += bit * m;
        }
        m *= 2;
    }

    // Regime 2: m < n <= 2 * m
    vector<vector<int>> B(m);
    for (int i = 1; i <= n; ++i) {
        B[r_mod[i]].push_back(i);
    }

    vector<int> val(n + 1, 0);
    vector<int> known;

    for (int r = 0; r < m; ++r) {
        if ((int)B[r].size() == 1) {
            int u = B[r][0];
            val[u] = (r == 0 ? m : r);
            known.push_back(u);
        }
    }

    if (n == 2 * m) {
        // B[1] = {1, 1 + m}, B[0] = {m, 2m}
        int u1 = B[1][0], w1 = B[1][1];
        vector<int> q1;
        for (int i = 1; i <= n; ++i) {
            if (i != u1) q1.push_back(i);
        }
        int ans1 = ask(q1);
        if (ans1 == 1) {
            val[u1] = 1;
            val[w1] = 1 + m;
        } else {
            val[u1] = 1 + m;
            val[w1] = 1;
        }
        known.push_back(u1);
        known.push_back(w1);

        int u0 = B[0][0], w0 = B[0][1];
        vector<int> q0;
        for (int i = 1; i <= n; ++i) {
            if (i != u0) q0.push_back(i);
        }
        int ans0 = ask(q0);
        if (ans0 == 1) {
            val[u0] = 2 * m;
            val[w0] = m;
        } else {
            val[u0] = m;
            val[w0] = 2 * m;
        }
        known.push_back(u0);
        known.push_back(w0);
    }

    for (int r = 1; r <= n - m; ++r) {
        if ((int)B[r].size() != 2) continue;
        int u = B[r][0], w = B[r][1];
        if (val[u] != 0) continue;
        int v0 = r, v1 = r + m;
        int qa = -1, qb = -1;
        for (int i = 0; i < (int)known.size() && qa == -1; ++i) {
            for (int j = i + 1; j < (int)known.size(); ++j) {
                int a = known[i], b = known[j];
                int s = (val[a] + val[b]) % 3;
                int need = (3 - s) % 3;
                if (need == v0 % 3 || need == v1 % 3) {
                    qa = a;
                    qb = b;
                    break;
                }
            }
        }
        int ans = ask({qa, qb, u});
        int pred0 = ((val[qa] + val[qb] + v0) % 3 == 0) ? 1 : 0;
        if (ans == pred0) {
            val[u] = v0;
            val[w] = v1;
        } else {
            val[u] = v1;
            val[w] = v0;
        }
        known.push_back(u);
        known.push_back(w);
    }

    if (val[1] > n / 2) {
        for (int i = 1; i <= n; ++i) {
            val[i] = n + 1 - val[i];
        }
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << val[i];
    }
    cout << '\n';
    cout.flush();

    return 0;
}
