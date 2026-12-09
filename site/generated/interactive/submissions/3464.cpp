#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<vector<int>> adj(n + 1);
    for (int i = 2; i <= n; ++i) {
        int p;
        if (!(cin >> p)) return 0;
        adj[p].push_back(i);
        adj[i].push_back(p);
    }

    vector<int> S_list(n), TS_list(n);
    vector<char> in_S(n + 1, 1), alive(n + 1, 1);
    vector<int> deg_TS(n + 1, 0);
    for (int i = 1; i <= n; ++i) {
        S_list[i - 1] = i;
        TS_list[i - 1] = i;
        deg_TS[i] = (int)adj[i].size();
    }

    vector<int> dist(n + 1, -1);
    vector<int> parent_arr(n + 1, 0);
    vector<int> sub(n + 1, 0);
    vector<int> q(n + 1);
    vector<int> cnt(n + 1, 0);
    vector<int> tried(n + 1, 0);
    int tried_timer = 0;

    mt19937 rng(712367821);

    auto run_bfs = [&](int start) -> int {
        int head = 0, tail = 0;
        q[tail++] = start;
        dist[start] = 0;
        parent_arr[start] = 0;
        while (head < tail) {
            int u = q[head++];
            int du = dist[u] + 1;
            for (int v : adj[u]) {
                if (alive[v] && dist[v] == -1) {
                    dist[v] = du;
                    parent_arr[v] = u;
                    q[tail++] = v;
                }
            }
        }
        return tail;
    };

    auto clear_dist = [&](int tail) {
        for (int i = 0; i < tail; ++i) dist[q[i]] = -1;
    };

    while ((int)S_list.size() > 1) {
        int S_sz = (int)S_list.size();
        int target = (S_sz + 1) / 2;

        // 1. Find centroid of S in TS
        int tail = run_bfs(TS_list[0]);
        for (int i = 0; i < tail; ++i) {
            int u = q[i];
            sub[u] = in_S[u] ? 1 : 0;
        }
        int centroid = TS_list[0];
        int best_c_max = S_sz + 1;
        for (int i = tail - 1; i >= 0; --i) {
            int u = q[i];
            int p = parent_arr[u];
            if (p != 0) sub[p] += sub[u];
            int c_max = S_sz - sub[u];
            for (int v : adj[u]) {
                if (alive[v] && v != p) {
                    if (sub[v] > c_max) c_max = sub[v];
                }
            }
            if (c_max < best_c_max) {
                best_c_max = c_max;
                centroid = u;
            }
        }
        int far1 = q[tail - 1];
        clear_dist(tail);

        // 2. Find diameter endpoint far2 from far1
        tail = run_bfs(far1);
        int far2 = q[tail - 1];
        clear_dist(tail);

        // 3. Build candidate list
        ++tried_timer;
        vector<int> cands;
        auto add_cand = [&](int u) {
            if (alive[u] && tried[u] != tried_timer) {
                tried[u] = tried_timer;
                cands.push_back(u);
            }
        };

        add_cand(centroid);
        add_cand(far1);
        add_cand(far2);
        for (int v : adj[centroid]) {
            if (alive[v]) add_cand(v);
        }

        vector<int> leaves, others;
        leaves.reserve(TS_list.size());
        others.reserve(TS_list.size());
        for (int u : TS_list) {
            if (tried[u] == tried_timer) continue;
            if (deg_TS[u] <= 1) leaves.push_back(u);
            else others.push_back(u);
        }
        shuffle(leaves.begin(), leaves.end(), rng);
        shuffle(others.begin(), others.end(), rng);

        int ts_sz = (int)TS_list.size();
        int max_bfs = min(ts_sz, max(10, 1500000 / max(1, ts_sz)));

        for (int u : leaves) {
            if ((int)cands.size() >= max_bfs) break;
            add_cand(u);
        }
        for (int u : others) {
            if ((int)cands.size() >= max_bfs) break;
            add_cand(u);
        }

        int best_worst = S_sz + 1;
        int best_u = S_list[0];
        int best_k = 0;

        for (int u : cands) {
            int t = run_bfs(u);
            int max_d = 0;
            for (int i = 0; i < t; ++i) {
                int v = q[i];
                if (in_S[v]) {
                    int d = dist[v];
                    cnt[d]++;
                    if (d > max_d) max_d = d;
                }
            }
            int pref = 0;
            for (int d = 0; d <= max_d; ++d) {
                pref += cnt[d];
                cnt[d] = 0;
                int worst = max(pref, S_sz - pref);
                if (worst < best_worst) {
                    best_worst = worst;
                    best_u = u;
                    best_k = d;
                }
            }
            clear_dist(t);
            if (best_worst == target) break;
        }

        cout << "? " << best_u << ' ' << best_k << '\n';
        cout.flush();

        int res;
        if (!(cin >> res) || res == -1) return 0;

        int t = run_bfs(best_u);
        vector<int> new_S;
        new_S.reserve(S_sz);
        vector<int> peel_q;
        for (int u : S_list) {
            bool keep = (res == 1) ? (dist[u] <= best_k) : (dist[u] > best_k);
            if (keep) {
                new_S.push_back(u);
            } else {
                in_S[u] = 0;
                if (deg_TS[u] <= 1) peel_q.push_back(u);
            }
        }
        clear_dist(t);
        S_list.swap(new_S);

        // Peel non-S leaves from TS
        size_t ph = 0;
        while (ph < peel_q.size()) {
            int u = peel_q[ph++];
            if (!alive[u] || in_S[u] || deg_TS[u] > 1) continue;
            alive[u] = 0;
            for (int v : adj[u]) {
                if (alive[v]) {
                    deg_TS[v]--;
                    if (!in_S[v] && deg_TS[v] <= 1) {
                        peel_q.push_back(v);
                    }
                }
            }
        }

        vector<int> new_TS;
        new_TS.reserve(TS_list.size());
        for (int u : TS_list) {
            if (alive[u]) new_TS.push_back(u);
        }
        TS_list.swap(new_TS);
    }

    cout << "! " << S_list[0] << '\n';
    cout.flush();
    return 0;
}
