#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<vector<int>> adj(n + 1);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        if (!(cin >> u >> v)) return 0;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    auto query_sum = [&](const vector<int>& nodes) -> long long {
        cout << "? 1 " << nodes.size();
        for (int u : nodes) cout << ' ' << u;
        cout << '\n' << flush;
        long long res;
        if (!(cin >> res)) exit(0);
        return res;
    };

    auto flip_node = [&](int u) {
        cout << "? 2 " << u << '\n' << flush;
    };

    vector<bool> has_a(n + 1, false);
    vector<int> val_a(n + 1, 0);

    // Phase 1: Find the root using centroid decomposition + weighted neighbor queries
    vector<bool> removed(n + 1, false);
    vector<int> sub(n + 1);

    auto get_centroid = [&](int start) -> int {
        vector<int> comp;
        auto dfs = [&](auto& self, int u, int p) -> void {
            sub[u] = 1;
            comp.push_back(u);
            for (int v : adj[u]) {
                if (v != p && !removed[v]) {
                    self(self, v, u);
                    sub[u] += sub[v];
                }
            }
        };
        dfs(dfs, start, 0);
        int total = (int)comp.size();
        int best = start, best_max = total;
        for (int u : comp) {
            int mx = total - sub[u];
            for (int v : adj[u]) {
                if (!removed[v] && sub[v] < sub[u]) {
                    mx = max(mx, sub[v]);
                }
            }
            if (mx < best_max) {
                best_max = mx;
                best = u;
            }
        }
        return best;
    };

    int root = -1;
    int cur = 1;
    while (root == -1) {
        int c = get_centroid(cur);
        vector<int> cands;
        for (int v : adj[c]) {
            if (!removed[v]) cands.push_back(v);
        }
        bool can_be_c = true;

        while (true) {
            if (cands.empty()) {
                root = c;
                break;
            }
            if (cands.size() == 1 && !can_be_c) {
                removed[c] = true;
                cur = cands[0];
                break;
            }

            int d = (int)cands.size();
            if (1LL * d * (d + 1) / 2 <= n) {
                vector<int> qnodes;
                long long W = 0;
                for (int i = 0; i < d; ++i) {
                    int w = i + 1;
                    W += w;
                    for (int t = 0; t < w; ++t) qnodes.push_back(cands[i]);
                }
                long long s1 = query_sum(qnodes);
                flip_node(c);
                long long s2 = query_sum(qnodes);
                long long diff = s2 - s1;
                if (diff != 0) {
                    has_a[c] = true;
                    val_a[c] = (diff > 0 ? 1 : -1);
                }
                long long missing = W - llabs(diff) / 2;
                if (missing == 0) {
                    root = c;
                    break;
                } else {
                    removed[c] = true;
                    cur = cands[missing - 1];
                    break;
                }
            } else {
                int bestG = 1;
                for (int G = min(d, 50); G >= 1; --G) {
                    int q = d / (G + 1);
                    int rem = d % (G + 1);
                    long long totW = 0;
                    for (int g = 1; g <= G; ++g) {
                        int sz = q + (g < rem ? 1 : 0);
                        totW += 1LL * sz * g;
                    }
                    if (totW <= n) {
                        bestG = G;
                        break;
                    }
                }
                int q = d / (bestG + 1);
                int rem = d % (bestG + 1);
                vector<vector<int>> groups(bestG + 1);
                int ptr = 0;
                for (int g = 0; g <= bestG; ++g) {
                    int sz = q + (g < rem ? 1 : 0);
                    for (int i = 0; i < sz; ++i) groups[g].push_back(cands[ptr++]);
                }
                vector<int> qnodes;
                long long W = 0;
                for (int g = 1; g <= bestG; ++g) {
                    for (int u : groups[g]) {
                        W += g;
                        for (int t = 0; t < g; ++t) qnodes.push_back(u);
                    }
                }
                long long s1 = query_sum(qnodes);
                flip_node(c);
                long long s2 = query_sum(qnodes);
                long long diff = s2 - s1;
                if (diff != 0) {
                    has_a[c] = true;
                    val_a[c] = (diff > 0 ? 1 : -1);
                }
                long long missing = W - llabs(diff) / 2;
                if (missing == 0) {
                    cands = move(groups[0]);
                } else {
                    cands = move(groups[missing]);
                    can_be_c = false;
                }
            }
        }
    }

    // Phase 2: Recover all node values using power-of-2 telescoping batches
    vector<int> parent(n + 1, 0);
    vector<vector<int>> children(n + 1);
    {
        queue<int> q;
        q.push(root);
        parent[root] = 0;
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v : adj[u]) {
                if (v != parent[u]) {
                    parent[v] = u;
                    children[u].push_back(v);
                    q.push(v);
                }
            }
        }
    }

    vector<bool> known(n + 1, false);
    vector<int> f(n + 1, 0);
    known[0] = true;

    auto propagate = [&]() {
        queue<int> q;
        for (int u = 1; u <= n; ++u) {
            if (!known[u] && has_a[u] && known[parent[u]]) {
                q.push(u);
            }
        }
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            if (known[u]) continue;
            f[u] = f[parent[u]] + val_a[u];
            known[u] = true;
            for (int v : children[u]) {
                if (!known[v] && has_a[v]) {
                    q.push(v);
                }
            }
        }
    };

    propagate();

    int m_max = (int)bit_width((unsigned)n);
    int m_safe = (int)bit_width((unsigned)(n + 1)) - 1;

    auto calc_k = [&](vector<int> sizes) -> long long {
        sort(sizes.begin(), sizes.end());
        long long k = 0;
        int pref = 0;
        for (int s : sizes) {
            pref += s;
            k += (1LL << (pref - 1));
        }
        return k;
    };

    vector<int> in_batch(n + 1, 0);
    vector<int> exp_id(n + 1, 0);
    int batch_tag = 0;

    while (true) {
        vector<vector<int>> comps;
        for (int u = 1; u <= n; ++u) {
            if (!known[u] && known[parent[u]]) {
                vector<int> comp;
                queue<int> q;
                q.push(u);
                while (!q.empty()) {
                    int x = q.front();
                    q.pop();
                    comp.push_back(x);
                    for (int v : children[x]) {
                        if (!known[v]) q.push(v);
                    }
                }
                comps.push_back(move(comp));
            }
        }
        if (comps.empty()) break;

        sort(comps.begin(), comps.end(), [](const auto& a, const auto& b) {
            return a.size() > b.size();
        });

        vector<vector<int>> chosen;
        if ((int)comps[0].size() >= m_max) {
            vector<int> sub_comp(comps[0].begin(), comps[0].begin() + m_max);
            chosen.push_back(move(sub_comp));
        } else {
            vector<int> sizes;
            int total_sz = 0;
            for (auto& comp : comps) {
                if (total_sz == m_max) break;
                int take = min((int)comp.size(), m_max - total_sz);
                vector<int> test_sizes = sizes;
                test_sizes.push_back(take);
                if (calc_k(test_sizes) <= n) {
                    sizes.push_back(take);
                    total_sz += take;
                    chosen.emplace_back(comp.begin(), comp.begin() + take);
                } else if (total_sz < m_safe) {
                    int safe_take = min((int)comp.size(), m_safe - total_sz);
                    sizes.push_back(safe_take);
                    total_sz += safe_take;
                    chosen.emplace_back(comp.begin(), comp.begin() + safe_take);
                }
            }
            sort(chosen.begin(), chosen.end(), [](const auto& a, const auto& b) {
                return a.size() < b.size();
            });
        }

        ++batch_tag;
        int cur_exp = 0;
        for (const auto& comp : chosen) {
            for (int i = (int)comp.size() - 1; i >= 0; --i) {
                int u = comp[i];
                in_batch[u] = batch_tag;
                exp_id[u] = cur_exp++;
            }
        }

        vector<int> qnodes;
        long long P = 0;
        for (const auto& comp : chosen) {
            int r_c = comp[0];
            P += (1LL << exp_id[r_c]) * f[parent[r_c]];
            for (int u : comp) {
                int w = (1 << exp_id[u]);
                for (int v : children[u]) {
                    if (in_batch[v] == batch_tag) {
                        w -= (1 << exp_id[v]);
                    }
                }
                for (int t = 0; t < w; ++t) qnodes.push_back(u);
            }
        }

        long long S = query_sum(qnodes);
        long long D = S - P;
        long long X = (D + ((1LL << cur_exp) - 1)) / 2;

        for (const auto& comp : chosen) {
            for (int u : comp) {
                val_a[u] = ((X >> exp_id[u]) & 1) ? 1 : -1;
                has_a[u] = true;
            }
        }

        propagate();
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << val_a[i];
    }
    cout << '\n' << flush;

    return 0;
}
