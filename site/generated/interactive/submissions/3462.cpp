#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto ask = [&](int l, int r) -> int {
        cout << "? " << l << ' ' << r << '\n';
        cout.flush();
        int res;
        if (!(cin >> res) || res == -1) {
            exit(0);
        }
        return res;
    };

    vector<int> rank_val(n + 1, 0);
    vector<int> suf_inv(n + 1, 0);
    rank_val[1] = 1;
    suf_inv[1] = 0;

    vector<int> pos(n + 1, 0);
    vector<int> mark(n + 1, 0);
    vector<int> suf_xor(n + 1, 0);
    int cur_time = 0;

    vector<int> C, next_C;
    C.reserve(n);
    next_C.reserve(n);

    uint64_t bits[32];
    int pop[32];

    for (int k = 2; k <= n; ++k) {
        int ans1 = ask(1, k);
        int target1 = ans1 ^ suf_inv[1];

        C.clear();
        for (int r = 0; r < k; ++r) {
            if (((k - 1 - r) & 1) == target1) {
                C.push_back(r);
            }
        }

        while ((int)C.size() > 1) {
            int m = (int)C.size();
            int W = (m + 63) >> 6;
            for (int w = 0; w < W; ++w) {
                bits[w] = 0;
                pop[w] = 0;
            }

            int idx = 0;
            for (int x = 1; x < k; ++x) {
                while (idx < m && C[idx] < x) ++idx;
                pos[x] = idx;
            }

            int total_pop = 0;
            int best_l = -1;
            int best_diff = m + 1;

            for (int l = k - 1; l >= 1; --l) {
                int t = pos[rank_val[l]];
                int full = t >> 6;
                int rem = t & 63;

                for (int w = 0; w < full; ++w) {
                    bits[w] = ~bits[w];
                    total_pop += 64 - (pop[w] << 1);
                    pop[w] = 64 - pop[w];
                }
                if (rem) {
                    uint64_t mask = (1ULL << rem) - 1;
                    bits[full] ^= mask;
                    int new_p = __builtin_popcountll(bits[full]);
                    total_pop += new_p - pop[full];
                    pop[full] = new_p;
                }

                int diff = abs((total_pop << 1) - m);
                if (diff < best_diff) {
                    best_diff = diff;
                    best_l = l;
                    if (best_diff <= 1) break;
                }
            }

            int ans = ask(best_l, k);
            int target = ans ^ suf_inv[best_l];

            ++cur_time;
            for (int i = best_l; i < k; ++i) {
                mark[rank_val[i]] = cur_time;
            }
            suf_xor[k - 1] = 0;
            for (int x = k - 2; x >= 0; --x) {
                suf_xor[x] = suf_xor[x + 1] ^ (mark[x + 1] == cur_time ? 1 : 0);
            }

            next_C.clear();
            for (int r : C) {
                if (suf_xor[r] == target) {
                    next_C.push_back(r);
                }
            }
            C.swap(next_C);
        }

        int r = C[0];

        suf_inv[k] = 0;
        int parity = 0;
        for (int l = k - 1; l >= 1; --l) {
            if (rank_val[l] > r) parity ^= 1;
            suf_inv[l] ^= parity;
        }

        for (int i = 1; i < k; ++i) {
            if (rank_val[i] > r) ++rank_val[i];
        }
        rank_val[k] = r + 1;
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << rank_val[i];
    }
    cout << '\n';
    cout.flush();

    return 0;
}
