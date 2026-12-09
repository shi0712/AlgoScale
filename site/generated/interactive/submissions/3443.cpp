#include <bits/stdc++.h>
using namespace std;

using i64 = long long;
using u64 = unsigned long long;
using i128 = __int128_t;
using u128 = __uint128_t;

struct Triple {
    i64 i, j, k;
};

inline i64 tri(i64 x) {
    return x >= 2 ? x * (x - 1) / 2 : 0;
}

inline i64 eval_query(i64 l, i64 r, const Triple& c) {
    i64 a1 = min(r, c.j - 1) - max(l, c.i) + 1;
    i64 a2 = min(r, c.k) - max(l, c.j) + 1;
    return tri(a1) + tri(a2);
}

i64 ask(i64 l, i64 r) {
    cout << "? " << l << ' ' << r << '\n';
    cout.flush();
    i64 res;
    if (!(cin >> res) || res < 0) {
        exit(0);
    }
    return res;
}

void answer(const Triple& c) {
    cout << "! " << c.i << ' ' << c.j << ' ' << c.k << '\n';
    cout.flush();
    exit(0);
}

u64 isqrt_u64(u64 n) {
    if (n == 0) return 0;
    u64 x = (u64)sqrtl((long double)n);
    if (x == 0) x = 1;
    x = (u64)(((u128)x + n / x) >> 1);
    x = (u64)(((u128)x + n / x) >> 1);
    while ((u128)(x + 1) * (x + 1) <= n) ++x;
    while ((u128)x * x > n) --x;
    return x;
}

i64 inv_tri(i64 x) {
    if (x <= 0) return -1;
    u64 disc = 1ULL + 8ULL * (u64)x;
    u64 s = isqrt_u64(disc);
    if ((u128)s * s != disc || (s & 1) == 0) return -1;
    i64 d = (i64)((s + 1) >> 1);
    return (d >= 2 && tri(d) == x) ? d : -1;
}

u64 mul_mod(u64 a, u64 b, u64 m) {
    return (u64)((u128)a * b % m);
}

u64 pow_mod(u64 a, u64 e, u64 m) {
    u64 r = 1 % m;
    a %= m;
    while (e > 0) {
        if (e & 1) r = mul_mod(r, a, m);
        a = mul_mod(a, a, m);
        e >>= 1;
    }
    return r;
}

bool is_prime(u64 n) {
    if (n < 2) return false;
    for (u64 p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        if (n % p == 0) return n == p;
    }
    u64 d = n - 1;
    int s = 0;
    while ((d & 1) == 0) {
        d >>= 1;
        ++s;
    }
    for (u64 a : {2ULL, 325ULL, 9375ULL, 28178ULL, 450775ULL, 9780504ULL, 1795265022ULL}) {
        if (a % n == 0) continue;
        u64 x = pow_mod(a, d, n);
        if (x == 1 || x == n - 1) continue;
        bool composite = true;
        for (int r = 1; r < s; ++r) {
            x = mul_mod(x, x, n);
            if (x == n - 1) {
                composite = false;
                break;
            }
        }
        if (composite) return false;
    }
    return true;
}

u64 pollard_rho(u64 n) {
    if ((n & 1) == 0) return 2;
    static mt19937_64 rng(0x9e3779b97f4a7c15ULL);
    while (true) {
        u64 c = rng() % (n - 1) + 1;
        u64 y = rng() % (n - 1) + 1;
        auto f = [&](u64 x) { return (mul_mod(x, x, n) + c) % n; };
        u64 m = 128, g = 1, r = 1, q = 1;
        u64 x = 0, ys = 0;
        while (g == 1) {
            x = y;
            for (u64 i = 0; i < r; ++i) y = f(y);
            u64 k = 0;
            while (k < r && g == 1) {
                ys = y;
                u64 lim = min(m, r - k);
                for (u64 i = 0; i < lim; ++i) {
                    y = f(y);
                    u64 diff = x > y ? x - y : y - x;
                    q = mul_mod(q, diff, n);
                }
                g = std::gcd(q, n);
                k += lim;
            }
            r <<= 1;
        }
        if (g == n) {
            do {
                ys = f(ys);
                u64 diff = x > ys ? x - ys : ys - x;
                g = std::gcd(diff, n);
            } while (g == 1);
        }
        if (g != n) return g;
    }
}

void factorize(u64 n, vector<u64>& fac) {
    if (n == 1) return;
    if (is_prime(n)) {
        fac.push_back(n);
        return;
    }
    u64 d = pollard_rho(n);
    factorize(d, fac);
    factorize(n / d, fac);
}

pair<i64, i64> sum_of_squares_prime(u64 p) {
    u64 r = 0;
    for (u64 a = 2;; ++a) {
        if (pow_mod(a, (p - 1) / 2, p) == p - 1) {
            r = pow_mod(a, (p - 1) / 4, p);
            break;
        }
    }
    if (r > p / 2) r = p - r;
    u64 a = p, b = r;
    while ((u128)b * b > p) {
        u64 t = a % b;
        a = b;
        b = t;
    }
    u64 u = b;
    u64 v = isqrt_u64(p - u * u);
    return {(i64)u, (i64)v};
}

vector<pair<i64, i64>> find_length_pairs(i64 T, i64 n) {
    u64 M = 8ULL * (u64)T + 2ULL;
    u64 rem = M;
    vector<u64> fac;
    for (u64 p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL,
                  41ULL, 43ULL, 47ULL, 53ULL, 59ULL, 61ULL, 67ULL, 71ULL, 73ULL, 79ULL, 83ULL, 89ULL, 97ULL}) {
        while (rem % p == 0) {
            fac.push_back(p);
            rem /= p;
        }
    }
    if (rem > 1) factorize(rem, fac);
    sort(fac.begin(), fac.end());

    u64 scale = 1;
    vector<pair<u64, int>> primes1;
    for (size_t i = 0; i < fac.size();) {
        size_t j = i;
        while (j < fac.size() && fac[j] == fac[i]) ++j;
        u64 p = fac[i];
        int e = (int)(j - i);
        if (p == 2) {
            if (e != 1) exit(0);
        } else if (p % 4 == 3) {
            if (e & 1) exit(0);
            for (int k = 0; k < e / 2; ++k) scale *= p;
        } else {
            primes1.push_back({p, e});
        }
        i = j;
    }

    vector<pair<i64, i64>> cur = {{(i64)scale, (i64)scale}};
    for (auto [p, e] : primes1) {
        auto [u, v] = sum_of_squares_prime(p);
        vector<pair<i64, i64>> pos(e + 1);
        pos[0] = {1, 0};
        for (int k = 1; k <= e; ++k) {
            i64 rx = (i64)((i128)pos[k - 1].first * u - (i128)pos[k - 1].second * v);
            i64 ry = (i64)((i128)pos[k - 1].first * v + (i128)pos[k - 1].second * u);
            pos[k] = {rx, ry};
        }
        vector<pair<i64, i64>> w(e + 1);
        for (int a = 0; a <= e; ++a) {
            i64 px = pos[a].first, py = pos[a].second;
            i64 qx = pos[e - a].first, qy = -pos[e - a].second;
            i64 wx = (i64)((i128)px * qx - (i128)py * qy);
            i64 wy = (i64)((i128)px * qy + (i128)py * qx);
            w[a] = {wx, wy};
        }
        vector<pair<i64, i64>> nxt;
        nxt.reserve(cur.size() * (size_t)(e + 1));
        for (auto [x, y] : cur) {
            for (auto [wx, wy] : w) {
                i64 nx = llabs((i64)((i128)x * wx - (i128)y * wy));
                i64 ny = llabs((i64)((i128)x * wy + (i128)y * wx));
                if (nx > ny) swap(nx, ny);
                nxt.push_back({nx, ny});
            }
        }
        sort(nxt.begin(), nxt.end());
        nxt.erase(unique(nxt.begin(), nxt.end()), nxt.end());
        cur.swap(nxt);
    }

    vector<pair<i64, i64>> res;
    for (auto [x, y] : cur) {
        if (x >= 3 && y >= 3 && (x & 1) && (y & 1)) {
            i64 L1 = (x + 1) / 2;
            i64 L2 = (y + 1) / 2;
            if (L1 + L2 <= n && tri(L1) + tri(L2) == T) {
                res.push_back({L1, L2});
                if (L1 != L2) res.push_back({L2, L1});
            }
        }
    }
    return res;
}

void solve_candidates(vector<Triple> C, i64 n, i64 hit_m, i64 L, i64 R, bool small_n) {
    vector<i64> vals;
    while (C.size() > 1) {
        vector<pair<i64, i64>> queries;
        auto add_q = [&](i64 l, i64 r) {
            if (1 <= l && l < r && r <= n) queries.push_back({l, r});
        };

        if (small_n) {
            for (i64 l = 1; l <= n; ++l) {
                for (i64 r = l + 1; r <= n; ++r) {
                    queries.push_back({l, r});
                }
            }
        } else {
            if (hit_m != -1) {
                add_q(hit_m + 1, R);
                add_q(L, hit_m - 1);
                add_q(hit_m, R);
                add_q(L, hit_m);
            }
            add_q(C[0].i + 1, R);
            add_q(L, C[0].k - 1);
            add_q(C.back().i + 1, R);
            add_q(L, C.back().k - 1);

            i64 min_i = C[0].i, max_i = C[0].i;
            i64 min_j = C[0].j, max_j = C[0].j;
            i64 min_k = C[0].k, max_k = C[0].k;
            for (const auto& c : C) {
                min_i = min(min_i, c.i);
                max_i = max(max_i, c.i);
                min_j = min(min_j, c.j);
                max_j = max(max_j, c.j);
                min_k = min(min_k, c.k);
                max_k = max(max_k, c.k);
            }
            add_q(min_i + 1, R);
            add_q(max_i, R);
            add_q(L, max_k - 1);
            add_q(L, min_k);
            add_q(L, min_i + 1);
            add_q(L, max_i);
            add_q(min_j, R);
            add_q(L, max_j - 1);

            // Guaranteed distinguishing query between C[0] and C[1]
            if (C[0].i != C[1].i) {
                add_q(1, min(C[0].i, C[1].i) + 1);
            } else if (C[0].j != C[1].j) {
                add_q(1, min(C[0].j, C[1].j));
            } else {
                add_q(1, n);
            }

            if (C.size() <= 60) {
                vector<i64> pts = {1, n, L, R, L + (R - L) / 2};
                auto push_pt = [&](i64 x) {
                    if (1 <= x && x <= n) pts.push_back(x);
                };
                for (const auto& c : C) {
                    push_pt(c.i - 1); push_pt(c.i); push_pt(c.i + 1);
                    push_pt(c.j - 1); push_pt(c.j); push_pt(c.j + 1);
                    push_pt(c.k - 1); push_pt(c.k); push_pt(c.k + 1);
                }
                sort(pts.begin(), pts.end());
                pts.erase(unique(pts.begin(), pts.end()), pts.end());
                for (i64 x : pts) {
                    add_q(L, x);
                    add_q(x, R);
                }
                if (C.size() <= 15) {
                    vector<i64> cpts = {L, R};
                    auto push_c = [&](i64 x) {
                        if (1 <= x && x <= n) cpts.push_back(x);
                    };
                    for (const auto& c : C) {
                        push_c(c.i); push_c(c.i + 1);
                        push_c(c.j - 1); push_c(c.j);
                        push_c(c.k - 1); push_c(c.k);
                    }
                    sort(cpts.begin(), cpts.end());
                    cpts.erase(unique(cpts.begin(), cpts.end()), cpts.end());
                    for (size_t a = 0; a < cpts.size(); ++a) {
                        for (size_t b = a + 1; b < cpts.size(); ++b) {
                            add_q(cpts[a], cpts[b]);
                        }
                    }
                }
            }
        }

        i64 best_l = -1, best_r = -1;
        size_t best_max = C.size() + 1;
        u64 best_sq = UINT64_MAX;
        vals.resize(C.size());

        for (auto [l, r] : queries) {
            for (size_t idx = 0; idx < C.size(); ++idx) {
                vals[idx] = eval_query(l, r, C[idx]);
            }
            sort(vals.begin(), vals.end());
            size_t cur_max = 0;
            u64 cur_sq = 0;
            for (size_t idx = 0; idx < vals.size();) {
                size_t nxt = idx + 1;
                while (nxt < vals.size() && vals[nxt] == vals[idx]) ++nxt;
                size_t sz = nxt - idx;
                if (sz > cur_max) cur_max = sz;
                cur_sq += (u64)sz * sz;
                idx = nxt;
            }
            if (cur_max < best_max || (cur_max == best_max && cur_sq < best_sq)) {
                best_max = cur_max;
                best_sq = cur_sq;
                best_l = l;
                best_r = r;
                if (best_max == 1) break;
            }
        }

        i64 v = ask(best_l, best_r);
        vector<Triple> nxt_C;
        for (const auto& c : C) {
            if (eval_query(best_l, best_r, c) == v) {
                nxt_C.push_back(c);
            }
        }
        C.swap(nxt_C);
        hit_m = -1;
        if (C.empty()) exit(0);
    }
    answer(C[0]);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    i64 n;
    if (!(cin >> n)) return 0;

    if (n == 4) {
        answer({1, 3, 4});
    }

    if (n <= 18) {
        vector<Triple> C;
        for (i64 i = 1; i <= n; ++i) {
            for (i64 j = i + 2; j <= n; ++j) {
                for (i64 k = j + 1; k <= n; ++k) {
                    C.push_back({i, j, k});
                }
            }
        }
        solve_candidates(std::move(C), n, -1, 1, n, true);
    }

    i64 T = ask(1, n);
    auto pairs = find_length_pairs(T, n);

    i64 L = 1, R = n;
    while (true) {
        vector<pair<i64, i64>> active;
        i64 len = R - L + 1;
        i64 w_min = len + 1;
        i64 total_triples = 0;

        for (auto [L1, L2] : pairs) {
            i64 s = L1 + L2;
            if (s <= len) {
                active.push_back({L1, L2});
                if (s < w_min) w_min = s;
                if (total_triples <= 100) {
                    total_triples += len - s + 1;
                }
            }
        }
        pairs.swap(active);
        if (pairs.empty()) return 0;

        if (total_triples <= 32) {
            vector<Triple> C;
            for (auto [L1, L2] : pairs) {
                i64 max_i = R - (L1 + L2) + 1;
                for (i64 i = L; i <= max_i; ++i) {
                    C.push_back({i, i + L1, i + L1 + L2 - 1});
                }
            }
            solve_candidates(std::move(C), n, -1, L, R, false);
        }

        i64 m = (len <= 2 * w_min - 3) ? (L + w_min - 2) : (L + (R - L) / 2);
        i64 v = ask(L, m);

        if (v == 0) {
            L = m;
        } else if (v == T) {
            R = m;
        } else {
            i64 d_v = inv_tri(v);
            vector<Triple> C;
            for (auto [L1, L2] : pairs) {
                i64 T1 = tri(L1);
                if (v < T1) {
                    if (d_v != -1) {
                        i64 i = m - d_v + 1;
                        Triple c{i, i + L1, i + L1 + L2 - 1};
                        if (L <= c.i && c.k <= R && eval_query(L, m, c) == v) {
                            C.push_back(c);
                        }
                    }
                } else if (v == T1) {
                    for (i64 i : {m - L1, m - L1 + 1}) {
                        Triple c{i, i + L1, i + L1 + L2 - 1};
                        if (L <= c.i && c.k <= R && eval_query(L, m, c) == v) {
                            C.push_back(c);
                        }
                    }
                } else {
                    i64 d2 = inv_tri(v - T1);
                    if (d2 != -1) {
                        i64 j = m - d2 + 1;
                        i64 i = j - L1;
                        Triple c{i, j, j + L2 - 1};
                        if (L <= c.i && c.k <= R && eval_query(L, m, c) == v) {
                            C.push_back(c);
                        }
                    }
                }
            }
            solve_candidates(std::move(C), n, m, L, R, false);
        }
    }

    return 0;
}
