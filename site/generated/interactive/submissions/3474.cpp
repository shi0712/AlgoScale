#include <bits/stdc++.h>

using namespace std;

struct Bitset1024 {
    array<uint64_t, 16> w{};

    void set(int i) {
        w[i >> 6] |= (1ULL << (i & 63));
    }

    void reset(int i) {
        w[i >> 6] &= ~(1ULL << (i & 63));
    }

    void clear() {
        w.fill(0);
    }

    bool test(int i) const {
        return (w[i >> 6] >> (i & 63)) & 1ULL;
    }

    static int and_count(const Bitset1024& a, const Bitset1024& b) {
        int res = 0;
        for (int i = 0; i < 16; ++i) {
            res += popcount(a.w[i] & b.w[i]);
        }
        return res;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) {
        return 0;
    }

    vector<Bitset1024> needed(n);
    vector<int> deg(n, n - 1);
    vector<bool> alive(n, true);
    vector<bool> in_S(n, false);
    Bitset1024 win_mask;

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (i != j) {
                needed[i].set(j);
            }
        }
    }

    int total_edges = n * (n - 1) / 2;
    vector<int> history;
    history.reserve(n * n);

    while (total_edges > 0) {
        int h_sz = static_cast<int>(history.size());
        int w_len = min(h_sz, k);

        vector<pair<int, int>> pool;
        pool.reserve(n);
        for (int x = 0; x < n; ++x) {
            if (!alive[x] || in_S[x] || deg[x] == 0) {
                continue;
            }
            int g1 = Bitset1024::and_count(needed[x], win_mask);
            pool.emplace_back(g1 * 1025 + deg[x], x);
        }

        int top_k = min(static_cast<int>(pool.size()), 24);
        nth_element(pool.begin(), pool.begin() + (top_k - 1), pool.end(), greater<>());

        int best_x = pool[0].second;
        int64_t best_total = INT64_MIN;

        int drop = (h_sz >= k) ? history[h_sz - k] : -1;

        for (int idx = 0; idx < top_k; ++idx) {
            int x = pool[idx].second;
            int g1 = Bitset1024::and_count(needed[x], win_mask);

            int urg = 0;
            for (int pos = 0; pos < w_len; ++pos) {
                int u = history[h_sz - w_len + pos];
                if (needed[x].test(u)) {
                    int rem_life = k - (w_len - 1 - pos);
                    urg += (k + 1 - rem_life);
                }
            }

            Bitset1024 win2 = win_mask;
            if (drop != -1) {
                win2.reset(drop);
            }
            win2.set(x);

            int64_t best2_val = 0;
            for (int x2 = 0; x2 < n; ++x2) {
                if (!alive[x2] || deg[x2] == 0 || x2 == x) {
                    continue;
                }
                if (in_S[x2] && x2 != drop) {
                    continue;
                }
                int g2 = Bitset1024::and_count(needed[x2], win2);
                if (x2 == drop && needed[x].test(drop)) {
                    --g2;
                }
                int64_t val2 = static_cast<int64_t>(g2) * 10000LL + static_cast<int64_t>(deg[x2]) * 10LL;
                if (val2 > best2_val) {
                    best2_val = val2;
                }
            }

            int64_t total_val = static_cast<int64_t>(g1) * 10000LL
                              + (static_cast<int64_t>(urg) * 500LL) / k
                              + static_cast<int64_t>(deg[x]) * 12LL
                              + (best2_val * 85LL) / 100LL;

            if (total_val > best_total) {
                best_total = total_val;
                best_x = x;
            }
        }

        int x = best_x;
        for (int b = 0; b < 16; ++b) {
            uint64_t common = needed[x].w[b] & win_mask.w[b];
            if (!common) {
                continue;
            }
            needed[x].w[b] ^= common;
            int cnt = popcount(common);
            deg[x] -= cnt;
            total_edges -= cnt;
            while (common) {
                int bit = countr_zero(common);
                int y = (b << 6) | bit;
                needed[y].reset(x);
                --deg[y];
                common &= common - 1;
            }
        }

        if (drop != -1) {
            in_S[drop] = false;
            win_mask.reset(drop);
        }
        history.push_back(x);
        in_S[x] = true;
        win_mask.set(x);

        cout << "? " << (x + 1) << '\n';
        cout.flush();

        string resp;
        if (!(cin >> resp)) {
            return 0;
        }
        if (resp == "Y") {
            alive[x] = false;
            for (int b = 0; b < 16; ++b) {
                uint64_t rem = needed[x].w[b];
                if (!rem) {
                    continue;
                }
                needed[x].w[b] = 0;
                int cnt = popcount(rem);
                total_edges -= cnt;
                while (rem) {
                    int bit = countr_zero(rem);
                    int y = (b << 6) | bit;
                    needed[y].reset(x);
                    --deg[y];
                    rem &= rem - 1;
                }
            }
            deg[x] = 0;
        } else if (resp != "N") {
            return 0;
        }
    }

    int d = 0;
    for (int i = 0; i < n; ++i) {
        if (alive[i]) {
            ++d;
        }
    }

    cout << "! " << d << '\n';
    cout.flush();

    return 0;
}
