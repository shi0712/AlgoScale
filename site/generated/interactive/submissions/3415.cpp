#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto query = [&](int p) -> int {
        cout << "? " << p << '\n' << flush;
        int res;
        if (!(cin >> res) || res == -1) {
            exit(0);
        }
        return res;
    };

    vector<int> C = {1};
    vector<bool> inC(n + 1, false);
    inC[1] = true;
    int delta = 0; // C[0] is at v + delta (mod n), C[1..k-1] are at v

    auto test_pair = [&](int u) -> bool {
        for (int t = 1; t <= n - 1; ++t) {
            query(C[0]);
            if (query(u) == 0) return false;
        }
        return true;
    };

    // Phase 1: Find an initial equal pair C of size 2
    query(C[0]);
    bool found = false;
    for (int u = 2; u <= n; ++u) {
        if (query(u) == 1) {
            if (test_pair(u)) {
                C.push_back(u);
                inC[u] = true;
                found = true;
                break;
            }
        }
    }

    if (!found) {
        int u = 2;
        while (true) {
            if (query(u) == 1) {
                if (test_pair(u)) {
                    C.push_back(u);
                    inC[u] = true;
                    break;
                }
            }
        }
    }

    // Phase 2: Grow C from size 2 up to n
    bool try_sweep = true;
    while ((int)C.size() < n) {
        int k = (int)C.size();
        int m = n - k;
        vector<int> U;
        U.reserve(m);
        for (int u = 1; u <= n; ++u) {
            if (!inC[u]) U.push_back(u);
        }

        if (try_sweep) {
            try_sweep = false;
            if (delta == 0) {
                query(C[0]);
                delta = 1;
            }

            vector<int> S;
            for (int u : U) {
                if (query(u) == 1) S.push_back(u);
            }
            int offset = 1;

            if (!S.empty()) {
                int s = 1;
                while (!S.empty()) {
                    int r = m - (int)S.size();
                    int req = (r == 0) ? min(m, 2) : min(m, 2 * r + 2);
                    if (s >= req) break;
                    ++s;
                    if (s == 2) {
                        query(C[0]);
                        query(C[0]);
                        offset += 2;
                        vector<int> nS;
                        for (int i = (int)S.size() - 1; i >= 0; --i) {
                            query(S[i]);
                            if (query(S[i]) == 1) nS.push_back(S[i]);
                        }
                        reverse(nS.begin(), nS.end());
                        S = move(nS);
                    } else {
                        query(C[0]);
                        offset += 1;
                        vector<int> nS;
                        if (s % 2 == 1) {
                            for (int i = 0; i < (int)S.size(); ++i) {
                                if (query(S[i]) == 1) nS.push_back(S[i]);
                            }
                        } else {
                            for (int i = (int)S.size() - 1; i >= 0; --i) {
                                if (query(S[i]) == 1) nS.push_back(S[i]);
                            }
                            reverse(nS.begin(), nS.end());
                        }
                        S = move(nS);
                    }
                }
            }

            if (!S.empty()) {
                int off_mod = offset % n;
                int rem = (n - off_mod) % n;
                long long cost_move_C = 1LL * (k - 1) * off_mod;
                long long cost_move_S = 1LL * (1 + (int)S.size()) * rem;
                if (cost_move_C <= cost_move_S) {
                    for (int i = 1; i < k; ++i) {
                        for (int j = 0; j < off_mod; ++j) query(C[i]);
                    }
                } else {
                    for (int j = 0; j < rem; ++j) query(C[0]);
                    for (int u : S) {
                        for (int j = 0; j < rem; ++j) query(u);
                    }
                }
                for (int u : S) {
                    C.push_back(u);
                    inC[u] = true;
                }
                delta = 0;
                continue;
            } else {
                int back_to_1 = (n - (offset % n) + 1) % n;
                for (int j = 0; j < back_to_1; ++j) query(C[0]);
                delta = 1;
            }
        }

        // Merge one remaining dial u into C
        int u = U[0];
        int moves = 0;
        while (true) {
            int res = query(u);
            ++moves;
            if (res == 0) continue;

            int T = n - k;
            bool ok = true;
            int done_t = 0;
            for (int t = 1; t <= T; ++t) {
                if (!(t == 1 && delta == 1)) {
                    query(C[0]);
                }
                done_t = t;
                if (query(u) == 0) {
                    ok = false;
                    break;
                }
            }

            if (ok) {
                int rem = (n - (T % n)) % n;
                long long cost_move_C = 1LL * (k - 1) * T;
                long long cost_move_pair = 2LL * rem;
                if (cost_move_C <= cost_move_pair) {
                    for (int i = 1; i < k; ++i) {
                        for (int j = 0; j < T; ++j) query(C[i]);
                    }
                } else {
                    for (int j = 0; j < rem; ++j) {
                        query(C[0]);
                        query(u);
                    }
                }
                C.push_back(u);
                inC[u] = true;
                delta = 0;
                if (moves == 1) try_sweep = true;
                break;
            } else {
                int back_to_1 = (n - done_t + 1) % n;
                for (int j = 0; j < back_to_1; ++j) query(C[0]);
                delta = 1;
            }
        }
    }

    cout << "!\n" << flush;
    return 0;
}
