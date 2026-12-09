#include <bits/stdc++.h>

using namespace std;

int query(const vector<int>& seq) {
    cout << "? " << seq.size();
    for (int x : seq) {
        cout << ' ' << x;
    }
    cout << '\n';
    cout.flush();
    int res;
    if (!(cin >> res) || res < 0) {
        exit(0);
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) {
        return 0;
    }

    vector<int> A = {0};
    vector<int> B;
    vector<int> unk;
    unk.reserve(n - 1);
    for (int i = n - 1; i >= 1; --i) {
        unk.push_back(i);
    }

    auto pop_unk = [&]() -> int {
        int x = unk.back();
        unk.pop_back();
        return x;
    };

    auto need_more_phase1 = [&]() -> bool {
        long long s = max(A.size(), B.size());
        long long rem = unk.size();
        return 10LL * s * s < 17LL * rem;
    };

    // Initial bootstrap until at least 3 mushrooms are classified (or unk exhausted)
    while (!unk.empty() && A.size() + B.size() < 3) {
        int x = pop_unk();
        int res = query({0, x});
        if (res == 0) {
            A.push_back(x);
        } else {
            B.push_back(x);
        }
    }

    // Grow majority to at least 3 if needed
    if (unk.size() >= 2 && max(A.size(), B.size()) < 3 && need_more_phase1()) {
        bool isA = (A.size() >= 2);
        auto& M = isA ? A : B;
        auto& O = isA ? B : A;
        int x0 = pop_unk();
        int x1 = pop_unk();
        int res = query({x0, M[0], x1, M[1]});
        if (res % 2 == 0) M.push_back(x0);
        else O.push_back(x0);
        if (res / 2 == 0) M.push_back(x1);
        else O.push_back(x1);
    }

    // Phase 1: rapidly build large known sets A and B
    while (need_more_phase1()) {
        if ((A.size() >= 5 && B.size() >= 3) || (B.size() >= 5 && A.size() >= 3)) {
            if (unk.size() < 7) {
                break;
            }
            bool isA = (A.size() >= 5);
            auto& M = isA ? A : B;
            auto& O = isA ? B : A;

            array<int, 7> x;
            for (int i = 0; i < 7; ++i) {
                x[i] = pop_unk();
            }

            int r1 = query({x[0], M[0], x[2], M[1], x[3], M[2], x[4], M[3], x[6], M[4], O[0], x[5], O[1], x[1]});
            int r2 = query({x[4], M[0], x[0], M[1], x[3], M[2], O[0], x[1], O[1], x[2], O[2], x[5]});

            vector<int> matches;
            for (int mask = 0; mask < 128; ++mask) {
                int u0 = (mask >> 0) & 1;
                int u1 = (mask >> 1) & 1;
                int u2 = (mask >> 2) & 1;
                int u3 = (mask >> 3) & 1;
                int u4 = (mask >> 4) & 1;
                int u5 = (mask >> 5) & 1;
                int u6 = (mask >> 6) & 1;
                int er1 = 4 + u0 - u1 + 2 * u2 + 2 * u3 + 2 * u4 - 2 * u5 + 2 * u6;
                int er2 = 6 + 2 * u0 - 2 * u1 - 2 * u2 + 2 * u3 + u4 - u5;
                if (er1 == r1 && er2 == r2) {
                    matches.push_back(mask);
                }
            }

            int chosen_mask = matches[0];
            if (matches.size() == 2) {
                // In both collision pairs, x[0] and x[1] have opposite species
                if (!unk.empty()) {
                    int w = pop_unk();
                    int r3 = query({x[0], x[1], M[0], w, M[1]});
                    int rem = r3 - 1;
                    int u1 = rem % 2;
                    int uw = rem / 2;
                    chosen_mask = (((matches[0] >> 1) & 1) == u1) ? matches[0] : matches[1];
                    if (uw == 0) M.push_back(w);
                    else O.push_back(w);
                } else {
                    int r3 = query({x[0], x[1], M[0]});
                    int u1 = r3 - 1;
                    chosen_mask = (((matches[0] >> 1) & 1) == u1) ? matches[0] : matches[1];
                }
            }

            for (int i = 0; i < 7; ++i) {
                if (((chosen_mask >> i) & 1) == 0) M.push_back(x[i]);
                else O.push_back(x[i]);
            }
        } else {
            if (unk.size() < 3) {
                break;
            }
            bool isA = (A.size() >= B.size());
            auto& M = isA ? A : B;
            auto& O = isA ? B : A;

            int x0 = pop_unk();
            int x1 = pop_unk();
            int x2 = pop_unk();
            int res = query({x0, M[0], x1, M[1], x2, M[2]});
            int u0 = res % 2;
            int s12 = res / 2;

            if (u0 == 0) M.push_back(x0);
            else O.push_back(x0);

            if (s12 == 0) {
                M.push_back(x1);
                M.push_back(x2);
            } else if (s12 == 2) {
                O.push_back(x1);
                O.push_back(x2);
            } else {
                int pu = x1, pv = x2;
                while (true) {
                    bool can_unlock_7_in_2 = (A.size() >= 5 && B.size() >= 3) || (B.size() >= 5 && A.size() >= 3);
                    if (need_more_phase1() && unk.size() >= 2 && !can_unlock_7_in_2) {
                        int w1 = pop_unk();
                        int w2 = pop_unk();
                        int r = query({pu, pv, M[0], w1, M[1], w2, M[2]}) - 1;
                        int uv = r % 2;
                        int uu = 1 - uv;
                        int sw = r / 2;

                        if (uu == 0) M.push_back(pu);
                        else O.push_back(pu);
                        if (uv == 0) M.push_back(pv);
                        else O.push_back(pv);

                        if (sw == 0) {
                            M.push_back(w1);
                            M.push_back(w2);
                            break;
                        } else if (sw == 2) {
                            O.push_back(w1);
                            O.push_back(w2);
                            break;
                        } else {
                            pu = w1;
                            pv = w2;
                        }
                    } else {
                        if (!unk.empty()) {
                            int w1 = pop_unk();
                            int r = query({pu, pv, M[0], w1, M[1]}) - 1;
                            int uv = r % 2;
                            int uu = 1 - uv;
                            int uw = r / 2;

                            if (uu == 0) M.push_back(pu);
                            else O.push_back(pu);
                            if (uv == 0) M.push_back(pv);
                            else O.push_back(pv);
                            if (uw == 0) M.push_back(w1);
                            else O.push_back(w1);
                        } else {
                            int uv = query({pu, pv, M[0]}) - 1;
                            int uu = 1 - uv;

                            if (uu == 0) M.push_back(pu);
                            else O.push_back(pu);
                            if (uv == 0) M.push_back(pv);
                            else O.push_back(pv);
                        }
                        break;
                    }
                }
            }
        }
    }

    // Phase 2: count remaining species A mushrooms in bulk while continuing to grow max(|A|, |B|)
    int ans = static_cast<int>(A.size());
    while (!unk.empty()) {
        bool isA = (A.size() >= B.size());
        auto& M = isA ? A : B;
        auto& O = isA ? B : A;

        int c = min(static_cast<int>(M.size()), static_cast<int>(unk.size()));
        vector<int> q;
        q.reserve(2 * c);
        int first_x = -1;
        for (int i = 0; i < c; ++i) {
            int x = pop_unk();
            if (i == 0) {
                first_x = x;
            }
            q.push_back(x);
            q.push_back(M[i]);
        }

        int res = query(q);
        int diff0 = res % 2;
        int diff_rest = res / 2;

        if (diff0 == 0) {
            M.push_back(first_x);
        } else {
            O.push_back(first_x);
        }

        if (isA) {
            ans += (1 - diff0) + ((c - 1) - diff_rest);
        } else {
            ans += diff0 + diff_rest;
        }
    }

    cout << "! " << ans << '\n';
    cout.flush();
    return 0;
}
