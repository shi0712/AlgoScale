#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    // State encoding:
    // 0 = start
    // 1 = last answer honest, run length 1
    // 2 = last answer honest, run length 2
    // 3 = last answer dishonest, run length 1
    // 4 = last answer dishonest, run length 2
    int trans[32][2];
    for (int m = 0; m < 32; ++m) {
        for (int e = 0; e < 2; ++e) {
            int nm = 0;
            for (int r = 0; r < 5; ++r) {
                if (!(m & (1 << r))) continue;
                int nr = -1;
                if (r == 0) {
                    nr = (e == 0 ? 1 : 3);
                } else if (r == 1) {
                    nr = (e == 0 ? 2 : 3);
                } else if (r == 2) {
                    if (e == 0) continue;
                    nr = 3;
                } else if (r == 3) {
                    nr = (e == 1 ? 4 : 1);
                } else if (r == 4) {
                    if (e == 1) continue;
                    nr = 1;
                }
                nm |= (1 << nr);
            }
            trans[m][e] = nm;
        }
    }

    // For uniform weights, A = number of states valid for e=1,
    // B = number of states valid for e=0.
    int A[32], B[32];
    for (int m = 0; m < 32; ++m) {
        A[m] = __builtin_popcount(m & 15); // bits 0,1,2,3
        B[m] = __builtin_popcount(m & 27); // bits 0,1,3,4
    }

    vector<int> mask(n, 1);
    auto hash_state = [&]() -> uint64_t {
        uint64_t h = 0;
        for (int i = 0; i < n; ++i) {
            h = h * 1000003ULL + (uint64_t)mask[i];
        }
        return h;
    };

    unordered_set<uint64_t> history;
    const int K = 5;
    const int INF = 1e9;

    vector<int> Aarr(n), Barr(n), prefA(n + 1), prefB(n + 1);
    vector<pair<int, int>> all(n);
    vector<int> next_mask(n);

    while (true) {
        int cand_count = 0;
        for (int i = 0; i < n; ++i) {
            if (mask[i]) ++cand_count;
        }
        if (cand_count <= 2) break;

        history.insert(hash_state());

        for (int i = 0; i < n; ++i) {
            Aarr[i] = A[mask[i]];
            Barr[i] = B[mask[i]];
        }
        prefA[0] = prefB[0] = 0;
        for (int i = 0; i < n; ++i) {
            prefA[i + 1] = prefA[i] + Aarr[i];
            prefB[i + 1] = prefB[i] + Barr[i];
        }
        int totalA = prefA[n];
        int totalB = prefB[n];

        for (int q = 1; q <= n; ++q) {
            int w0 = prefA[q] + (totalB - prefB[q]);
            int w1 = prefB[q] + (totalA - prefA[q]);
            int score = max(w0, w1);
            all[q - 1] = {score, q};
        }

        nth_element(all.begin(), all.begin() + K, all.end());
        sort(all.begin(), all.begin() + K);

        int best_q = -1;
        int best_max_penalty = INF;
        int best_max_cand = INF;

        for (int idx = 0; idx < K; ++idx) {
            int q = all[idx].second;
            int max_penalty = 0;
            int max_cand = 0;

            for (int ans = 0; ans < 2; ++ans) {
                for (int i = 0; i < n; ++i) {
                    int e = ans ^ (i < q ? 1 : 0);
                    next_mask[i] = trans[mask[i]][e];
                }

                uint64_t h = 0;
                int cnt = 0;
                for (int i = 0; i < n; ++i) {
                    h = h * 1000003ULL + (uint64_t)next_mask[i];
                    if (next_mask[i]) ++cnt;
                }

                int penalty = history.count(h) ? INF : cnt;
                if (penalty > max_penalty) max_penalty = penalty;
                if (cnt > max_cand) max_cand = cnt;
            }

            if (max_penalty < best_max_penalty ||
                (max_penalty == best_max_penalty && max_cand < best_max_cand)) {
                best_max_penalty = max_penalty;
                best_max_cand = max_cand;
                best_q = q;
            }
        }

        if (best_q == -1) best_q = all[0].second;

        cout << "? 1 " << best_q << endl;
        int cnt;
        if (!(cin >> cnt)) return 0;

        // bit = 1 iff the reply was the smaller count (q-1).
        int bit = (cnt == best_q - 1) ? 1 : 0;

        for (int i = 0; i < n; ++i) {
            int e = bit ^ (i < best_q ? 1 : 0);
            mask[i] = trans[mask[i]][e];
        }
    }

    vector<int> cand;
    for (int i = 0; i < n; ++i) {
        if (mask[i]) cand.push_back(i + 1);
    }
    if (cand.size() > 2) cand.resize(2);

    for (int i = 0; i < (int)cand.size(); ++i) {
        cout << "! " << cand[i] << endl;
        int res;
        if (!(cin >> res)) return 0;
        if (res == 1) {
            cout << "#" << endl;
            return 0;
        }
    }

    cout << "#" << endl;
    return 0;
}
