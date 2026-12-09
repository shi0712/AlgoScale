#include <bits/stdc++.h>
using namespace std;

struct Solver {
    int n;
    vector<int> spf;
    vector<long long> Phi_pairs;
    vector<int> L;
    vector<char> elim;
    vector<char> is_fresh;
    vector<vector<pair<int, int>>> adj;
    vector<int> mult_cnt;
    vector<double> lr;
    vector<int> order;
    int fresh_ptr = 0;
    int alive_cnt = 0;
    int alive_fresh = 0;
    double sum_LR = 0.0;
    long long global_D = 1;

    [[noreturn]] void answer(int x, int y) {
        cout << "! " << x << ' ' << y << '\n' << flush;
        int res;
        cin >> res;
        exit(0);
    }

    [[noreturn]] void finish_from_alive() {
        int x = -1, y = -1;
        for (int i = 1; i <= n; i++) {
            if (!elim[i]) {
                if (x == -1) x = i;
                else {
                    y = i;
                    break;
                }
            }
        }
        if (y == -1) y = x;
        answer(x, y);
    }

    bool has_edge(int u, int v) const {
        if (adj[u].size() > adj[v].size()) swap(u, v);
        for (const auto& [w, g] : adj[u]) {
            if (w == v) return true;
        }
        return false;
    }

    void eliminate(int u) {
        if (elim[u]) return;
        elim[u] = 1;
        alive_cnt--;
        if (is_fresh[u]) {
            is_fresh[u] = 0;
            alive_fresh--;
        }
        sum_LR -= lr[u];
        if (sum_LR < 0.0) sum_LR = 0.0;
        lr[u] = 0.0;
    }

    double compute_lr(int u) const {
        int k = (int)adj[u].size();
        if (k == 0) return 1.0;
        if (k == 1) {
            int g = adj[u][0].second;
            int m = (n - 1) / g;
            return (double)(n - 2) / (2.0 * (double)Phi_pairs[m]);
        }
        int m = (n - 1) / L[u];
        double val = (double)(n - 1) / (double)m;
        for (int i = 0; i < k; i++) {
            val *= (1.6449340668482264 * (double)adj[u][i].second) / (double)max(1, n - 1 - i);
        }
        return val;
    }

    void update_lr(int u) {
        if (elim[u]) return;
        double nv = compute_lr(u);
        sum_LR += (nv - lr[u]);
        if (sum_LR < 0.0) sum_LR = 0.0;
        lr[u] = nv;
    }

    void update_mult(int old_val, int new_val, vector<int>& triggered) {
        int divs[128], dcnt = 1;
        divs[0] = 1;
        int tmp = new_val;
        while (tmp > 1) {
            int p = spf[tmp], cnt = 0;
            while (tmp % p == 0) {
                tmp /= p;
                cnt++;
            }
            int cur = dcnt, pk = 1;
            for (int c = 0; c < cnt; c++) {
                pk *= p;
                for (int i = 0; i < cur; i++) divs[dcnt++] = divs[i] * pk;
            }
        }
        for (int i = 1; i < dcnt; i++) {
            int d = divs[i];
            if (old_val % d != 0) {
                mult_cnt[d]++;
                if (mult_cnt[d] == 1 + (n - 1) / d) {
                    triggered.push_back(d);
                }
            }
        }
    }

    void trigger_pigeonhole(int d) {
        if (global_D % d == 0) return;
        long long g = std::gcd(global_D, (long long)d);
        global_D = (global_D / g) * d;
        for (int i = 1; i <= n; i++) {
            if (!elim[i] && (L[i] % global_D != 0)) {
                eliminate(i);
            }
        }
    }

    int do_query(int u, int v) {
        if (is_fresh[u]) {
            is_fresh[u] = 0;
            alive_fresh--;
        }
        if (is_fresh[v]) {
            is_fresh[v] = 0;
            alive_fresh--;
        }

        cout << "? " << u << ' ' << v << '\n' << flush;
        int g;
        if (!(cin >> g) || g <= 0) exit(0);

        if (2LL * g >= n) answer(u, v);

        bool dup_u = false, dup_v = false;
        for (const auto& [w, gw] : adj[u]) {
            if (gw == g) {
                dup_u = true;
                break;
            }
        }
        for (const auto& [w, gw] : adj[v]) {
            if (gw == g) {
                dup_v = true;
                break;
            }
        }

        adj[u].push_back({v, g});
        adj[v].push_back({u, g});

        int old_Lu = L[u], old_Lv = L[v];
        long long new_Lu = (long long)(old_Lu / std::gcd(old_Lu, g)) * g;
        if (new_Lu >= n) answer(u, u);
        long long new_Lv = (long long)(old_Lv / std::gcd(old_Lv, g)) * g;
        if (new_Lv >= n) answer(v, v);

        L[u] = (int)new_Lu;
        L[v] = (int)new_Lv;

        if (dup_u) eliminate(u);
        if (dup_v) eliminate(v);

        if (L[u] > old_Lu) {
            for (const auto& [w, gw] : adj[u]) {
                if (L[u] > gw) eliminate(w);
            }
        } else if (L[u] > g) {
            eliminate(v);
        }

        if (L[v] > old_Lv) {
            for (const auto& [w, gw] : adj[v]) {
                if (L[v] > gw) eliminate(w);
            }
        } else if (L[v] > g) {
            eliminate(u);
        }

        vector<int> triggered;
        if (L[u] > old_Lu) update_mult(old_Lu, L[u], triggered);
        if (L[v] > old_Lv) update_mult(old_Lv, L[v], triggered);
        for (int d : triggered) trigger_pigeonhole(d);

        if (!elim[u]) update_lr(u);
        if (!elim[v]) update_lr(v);

        if (alive_cnt <= 2) finish_from_alive();
        return g;
    }

    int pop_fresh() {
        while (fresh_ptr < n) {
            int u = order[fresh_ptr++];
            if (is_fresh[u] && !elim[u]) {
                is_fresh[u] = 0;
                alive_fresh--;
                return u;
            }
        }
        return -1;
    }

    int pick_partner(int s, const vector<int>* pass_list, int pass_idx, vector<char>* pass_used) {
        if (alive_fresh > 0) {
            int w = pop_fresh();
            if (w != -1) return w;
        }
        if (pass_list != nullptr && pass_used != nullptr) {
            int sz = (int)pass_list->size();
            for (int j = pass_idx; j < sz; j++) {
                int w = (*pass_list)[j];
                if (!(*pass_used)[w] && !elim[w] && w != s && !has_edge(s, w)) {
                    (*pass_used)[w] = 1;
                    return w;
                }
            }
        }
        for (int w : order) {
            if (!elim[w] && w != s && !has_edge(s, w)) return w;
        }
        for (int w : order) {
            if (w != s && !has_edge(s, w)) return w;
        }
        return -1;
    }

    double estimate_rem(bool in_round1, int l_val, const vector<int>* pass_list, int pass_idx) const {
        if (in_round1) {
            return (double)alive_fresh / 2.0 + 0.304 * (double)n / (double)max(1, l_val);
        }
        int rem_in_pass = (pass_list != nullptr) ? max(0, (int)pass_list->size() - pass_idx) : 0;
        rem_in_pass = min(rem_in_pass, alive_cnt);
        return max((double)rem_in_pass / 2.0, (double)alive_cnt / 4.0);
    }

    void investigate(int u0, int v0, bool in_round1, const vector<int>* pass_list, int pass_idx, vector<char>* pass_used) {
        vector<int> suspects;
        auto add_suspect = [&](int x) {
            if (x == -1 || elim[x]) return;
            for (int y : suspects) {
                if (y == x) return;
            }
            suspects.push_back(x);
        };

        auto probe_one = [&](int s) -> int {
            int w = pick_partner(s, pass_list, pass_idx, pass_used);
            if (w == -1) return -1;
            do_query(s, w);
            return w;
        };

        if (!elim[u0]) {
            int w = probe_one(u0);
            add_suspect(u0);
            add_suspect(w);
        }
        if (!elim[v0]) {
            int w = probe_one(v0);
            add_suspect(v0);
            add_suspect(w);
        }

        int extra = 0;
        while (extra < 30) {
            int best_s = -1;
            double best_lr = -1.0;
            for (int x : suspects) {
                if (!elim[x] && lr[x] > best_lr) {
                    best_lr = lr[x];
                    best_s = x;
                }
            }
            if (best_s == -1) break;

            double rem = estimate_rem(in_round1, L[best_s], pass_list, pass_idx);
            double cost = (alive_fresh > 0 || (pass_list != nullptr && pass_idx < (int)pass_list->size())) ? 0.55 : 1.05;
            double denom = max(sum_LR, lr[best_s]);
            double prob = lr[best_s] / denom;
            if (prob * rem <= cost) break;

            int w = probe_one(best_s);
            if (w == -1) break;
            extra++;
            add_suspect(w);
        }
    }

    void solve() {
        if (!(cin >> n)) return;
        if (n == 2) answer(1, 2);

        spf.assign(n + 1, 0);
        vector<int> phi(n + 1, 0), primes;
        phi[1] = 1;
        for (int i = 2; i <= n; i++) {
            if (spf[i] == 0) {
                spf[i] = i;
                phi[i] = i - 1;
                primes.push_back(i);
            }
            for (int p : primes) {
                if (p > spf[i] || 1LL * i * p > n) break;
                spf[i * p] = p;
                if (i % p == 0) phi[i * p] = phi[i] * p;
                else phi[i * p] = phi[i] * (p - 1);
            }
        }
        Phi_pairs.assign(n + 1, 0);
        for (int i = 2; i <= n; i++) Phi_pairs[i] = Phi_pairs[i - 1] + phi[i];

        L.assign(n + 1, 1);
        elim.assign(n + 1, 0);
        is_fresh.assign(n + 1, 1);
        adj.assign(n + 1, {});
        mult_cnt.assign(n + 1, 0);
        lr.assign(n + 1, 1.0);
        lr[0] = 0.0;
        is_fresh[0] = 0;

        alive_cnt = n;
        alive_fresh = n;
        sum_LR = (double)n;

        order.resize(n);
        iota(order.begin(), order.end(), 1);
        uint64_t seed = (uint64_t)chrono::steady_clock::now().time_since_epoch().count();
        seed ^= (uint64_t)(uintptr_t)&seed;
        seed ^= 0x9e3779b97f4a7c15ULL;
        mt19937_64 rng(seed);
        shuffle(order.begin(), order.end(), rng);

        // Round 1: disjoint random matching with Bayes-optimal immediate investigation
        while (alive_fresh >= 2) {
            int u = pop_fresh();
            int v = pop_fresh();
            if (u == -1 || v == -1) break;
            int g = do_query(u, v);
            if (g >= 2 && (!elim[u] || !elim[v])) {
                double pair_lr = (elim[u] ? 0.0 : lr[u]) + (elim[v] ? 0.0 : lr[v]);
                double denom = max(sum_LR, pair_lr);
                double prob_pair = pair_lr / denom;
                double rem = (double)alive_fresh / 2.0 + 0.304 * (double)n / (double)g;
                double cost = (alive_fresh >= 2) ? 0.85 : 1.55;
                if (prob_pair * rem > cost) {
                    investigate(u, v, true, nullptr, 0, nullptr);
                }
            }
        }

        // Round 2+: ranked cross-pairing of remaining alive candidates
        while (alive_cnt > 2) {
            vector<int> alive;
            alive.reserve(alive_cnt);
            sum_LR = 0.0;
            for (int u : order) {
                if (!elim[u]) {
                    lr[u] = compute_lr(u);
                    sum_LR += lr[u];
                    alive.push_back(u);
                }
            }
            if ((int)alive.size() <= 2) finish_from_alive();

            stable_sort(alive.begin(), alive.end(), [&](int a, int b) {
                return lr[a] > lr[b];
            });

            vector<char> used(n + 1, 0);
            int sz = (int)alive.size();
            for (int i = 0; i < sz; i++) {
                int u = alive[i];
                if (elim[u] || used[u]) continue;
                int v = -1;
                for (int j = i + 1; j < sz; j++) {
                    int cand = alive[j];
                    if (!elim[cand] && !used[cand] && !has_edge(u, cand)) {
                        v = cand;
                        break;
                    }
                }
                if (v == -1) continue;
                used[u] = used[v] = 1;
                do_query(u, v);
                if (!elim[u] || !elim[v]) {
                    double pair_lr = (elim[u] ? 0.0 : lr[u]) + (elim[v] ? 0.0 : lr[v]);
                    double denom = max(sum_LR, pair_lr);
                    double prob_pair = pair_lr / denom;
                    double rem = estimate_rem(false, max(L[u], L[v]), &alive, i + 1);
                    double cost = (sz - i - 2 >= 2) ? 0.85 : 1.55;
                    if (prob_pair * rem > cost) {
                        investigate(u, v, false, &alive, i + 1, &used);
                    }
                }
            }
        }

        finish_from_alive();
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    Solver solver;
    solver.solve();
    return 0;
}
