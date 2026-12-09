#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    unordered_map<uint64_t, long long> memo;
    memo.reserve(2 * n + 32);

    auto ask = [&](int i, int j, int k) -> long long {
        if (i > j) swap(i, j);
        if (j > k) swap(j, k);
        if (i > j) swap(i, j);
        uint64_t key = (uint64_t(i) << 32) | (uint64_t(j) << 16) | uint64_t(k);
        auto it = memo.find(key);
        if (it != memo.end()) return it->second;

        cout << "? " << i << ' ' << j << ' ' << k << '\n' << flush;
        long long res;
        if (!(cin >> res) || res < 0) {
            exit(0);
        }
        memo[key] = res;
        return res;
    };

    auto finish_impossible = [&]() {
        cout << "! -1\n" << flush;
        exit(0);
    };

    auto finish_array = [&](const vector<int>& ans) {
        cout << '!';
        for (int i = 1; i <= n; ++i) {
            cout << ' ' << ans[i];
        }
        cout << '\n' << flush;
        exit(0);
    };

    auto area16 = [&](int a, int b, int c) -> long long {
        if (a + b <= c || a + c <= b || b + c <= a) return 0;
        long long s1 = a + b + c;
        long long s2 = -a + b + c;
        long long s3 = a - b + c;
        long long s4 = a + b - c;
        return s1 * s2 * s3 * s4;
    };

    auto is_univ = [&](int u, int v) -> bool {
        if (u > v) swap(u, v);
        if (u < 2) return false;
        if (u == 2 && v == 4) return false;
        return true;
    };

    if (n == 3) {
        long long r = ask(1, 2, 3);
        if (r == 3) finish_array({0, 1, 1, 1});
        if (r == 48) finish_array({0, 2, 2, 2});
        if (r == 243) finish_array({0, 3, 3, 3});
        if (r == 768) finish_array({0, 4, 4, 4});
        finish_impossible();
    }

    // Stage 1: Find any triple with non-zero response.
    int t1 = -1, t2 = -1, t3 = -1;
    long long tv = 0;

    for (int i = 1; i + 2 <= n; i += 3) {
        long long r = ask(i, i + 1, i + 2);
        if (r > 0) {
            t1 = i;
            t2 = i + 1;
            t3 = i + 2;
            tv = r;
            break;
        }
    }

    if (tv == 0) {
        if (n == 4) {
            for (int a = 1; a <= 4 && tv == 0; ++a) {
                for (int b = a + 1; b <= 4 && tv == 0; ++b) {
                    for (int c = b + 1; c <= 4 && tv == 0; ++c) {
                        long long r = ask(a, b, c);
                        if (r > 0) {
                            t1 = a;
                            t2 = b;
                            t3 = c;
                            tv = r;
                        }
                    }
                }
            }
            if (tv == 0) finish_impossible();
        } else {
            for (int a = 1; a <= 5 && tv == 0; ++a) {
                for (int b = a + 1; b <= 5 && tv == 0; ++b) {
                    for (int c = b + 1; c <= 5 && tv == 0; ++c) {
                        long long r = ask(a, b, c);
                        if (r > 0) {
                            t1 = a;
                            t2 = b;
                            t3 = c;
                            tv = r;
                        }
                    }
                }
            }
        }
    }

    vector<int> ans(n + 1, 0);
    bool restrict_ge2 = false;

    // Stage 2: If tv == 3, we found three 1s.
    if (tv == 3) {
        ans[t1] = ans[t2] = ans[t3] = 1;
        vector<int> non_ones;
        for (int x = 1; x <= n; ++x) {
            if (ans[x] != 0) continue;
            if ((int)non_ones.size() == 3) break;
            long long r = ask(t1, t2, x);
            if (r == 3) {
                ans[x] = 1;
            } else {
                non_ones.push_back(x);
            }
        }

        if (non_ones.empty()) {
            finish_array(ans);
        } else if (non_ones.size() == 1) {
            finish_impossible();
        } else if (non_ones.size() == 2) {
            int u1 = non_ones[0], u2 = non_ones[1];
            long long r = ask(t1, u1, u2);
            if (r == 0) finish_impossible();
            int val = (r == 15 ? 2 : (r == 35 ? 3 : 4));
            ans[u1] = ans[u2] = val;
            finish_array(ans);
        } else {
            int u1 = non_ones[0], u2 = non_ones[1], u3 = non_ones[2];
            long long r = ask(u1, u2, u3);
            if (r > 0) {
                t1 = u1;
                t2 = u2;
                t3 = u3;
                tv = r;
                restrict_ge2 = true;
            } else {
                // Only {2, 2, 4} in {2, 3, 4}^3 gives 0.
                long long r12 = ask(t1, u1, u2);
                if (r12 == 15) {
                    ans[u1] = 2;
                    ans[u2] = 2;
                    ans[u3] = 4;
                } else {
                    ans[u3] = 2;
                    long long r13 = ask(t1, u1, u3);
                    if (r13 == 15) {
                        ans[u1] = 2;
                        ans[u2] = 4;
                    } else {
                        ans[u1] = 4;
                        ans[u2] = 2;
                    }
                }
                tv = -1; // Already resolved.
            }
        }
    }

    // Stage 3: Resolve (t1, t2, t3) with tv > 3.
    if (tv > 3) {
        int low = restrict_ge2 ? 2 : 1;
        vector<array<int, 3>> cands;
        for (int v1 = low; v1 <= 4; ++v1) {
            for (int v2 = low; v2 <= 4; ++v2) {
                for (int v3 = low; v3 <= 4; ++v3) {
                    if (area16(v1, v2, v3) == tv) {
                        cands.push_back({v1, v2, v3});
                    }
                }
            }
        }

        while (cands.size() > 1) {
            // Check if a universal discriminator is already known among ans[1..n].
            int up = -1, uq = -1;
            for (int i = 1; i <= n && up == -1; ++i) {
                if (ans[i] == 0) continue;
                for (int j = i + 1; j <= n; ++j) {
                    if (ans[j] != 0 && is_univ(ans[i], ans[j])) {
                        up = i;
                        uq = j;
                        break;
                    }
                }
            }
            if (up != -1) {
                long long r1 = ask(up, uq, t1);
                vector<array<int, 3>> nxt;
                for (auto& c : cands) {
                    if (area16(ans[up], ans[uq], c[0]) == r1) nxt.push_back(c);
                }
                cands.swap(nxt);
                if (cands.size() > 1) {
                    long long r2 = ask(up, uq, t2);
                    nxt.clear();
                    for (auto& c : cands) {
                        if (area16(ans[up], ans[uq], c[1]) == r2) nxt.push_back(c);
                    }
                    cands.swap(nxt);
                }
                break;
            }

            int m = -1;
            for (int x = 1; x <= n; ++x) {
                if (ans[x] == 0 && x != t1 && x != t2 && x != t3) {
                    m = x;
                    break;
                }
            }
            if (m == -1) {
                finish_impossible();
            }

            vector<array<int, 4>> cands4;
            for (auto& c : cands) {
                for (int vm = 1; vm <= 4; ++vm) {
                    cands4.push_back({c[0], c[1], c[2], vm});
                }
            }

            auto resolved_step = [&]() -> bool {
                bool same_t = true, same_m = true;
                for (size_t i = 1; i < cands4.size(); ++i) {
                    if (cands4[i][0] != cands4[0][0] ||
                        cands4[i][1] != cands4[0][1] ||
                        cands4[i][2] != cands4[0][2]) {
                        same_t = false;
                    }
                    if (cands4[i][3] != cands4[0][3]) {
                        same_m = false;
                    }
                }
                return same_t || same_m;
            };

            long long r12 = ask(t1, t2, m);
            {
                vector<array<int, 4>> nxt;
                for (auto& c : cands4) {
                    if (area16(c[0], c[1], c[3]) == r12) nxt.push_back(c);
                }
                cands4.swap(nxt);
            }

            if (!resolved_step()) {
                long long r13 = ask(t1, t3, m);
                vector<array<int, 4>> nxt;
                for (auto& c : cands4) {
                    if (area16(c[0], c[2], c[3]) == r13) nxt.push_back(c);
                }
                cands4.swap(nxt);
            }

            if (!resolved_step()) {
                long long r23 = ask(t2, t3, m);
                vector<array<int, 4>> nxt;
                for (auto& c : cands4) {
                    if (area16(c[1], c[2], c[3]) == r23) nxt.push_back(c);
                }
                cands4.swap(nxt);
            }

            bool same_m = true;
            for (size_t i = 1; i < cands4.size(); ++i) {
                if (cands4[i][3] != cands4[0][3]) same_m = false;
            }
            if (same_m) {
                ans[m] = cands4[0][3];
            }

            cands.clear();
            for (auto& c : cands4) {
                array<int, 3> sub = {c[0], c[1], c[2]};
                if (find(cands.begin(), cands.end(), sub) == cands.end()) {
                    cands.push_back(sub);
                }
            }
        }

        ans[t1] = cands[0][0];
        ans[t2] = cands[0][1];
        ans[t3] = cands[0][2];
    }

    // Stage 4: Determine all remaining unknown elements using a universal discriminator.
    int p = -1, q = -1;
    for (int i = 1; i <= n && p == -1; ++i) {
        if (ans[i] == 0) continue;
        for (int j = i + 1; j <= n; ++j) {
            if (ans[j] != 0 && is_univ(ans[i], ans[j])) {
                p = i;
                q = j;
                break;
            }
        }
    }

    for (int x = 1; x <= n; ++x) {
        if (ans[x] != 0) continue;
        long long r = ask(p, q, x);
        for (int w = 1; w <= 4; ++w) {
            if (area16(ans[p], ans[q], w) == r) {
                ans[x] = w;
                break;
            }
        }
    }

    finish_array(ans);
    return 0;
}
