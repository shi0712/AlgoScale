#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using i128 = __int128_t;

static constexpr int64 MOD1 = 2147483647LL; // 2^31 - 1 (prime)
static constexpr int64 MOD2 = 2147483629LL; // prime > 2*10^6

struct Pt {
    int64 x, y;
    int id;
    bool operator==(const Pt& o) const { return x == o.x && y == o.y; }
    bool operator<(const Pt& o) const { return x != o.x ? x < o.x : y < o.y; }
};

int64 cross(const Pt& a, const Pt& b, const Pt& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

bool on_segment(const Pt& a, const Pt& b, const Pt& p) {
    if (cross(a, b, p) != 0) return false;
    return min(a.x, b.x) <= p.x && p.x <= max(a.x, b.x) &&
           min(a.y, b.y) <= p.y && p.y <= max(a.y, b.y);
}

bool segments_improper_intersect(const Pt& a, const Pt& b, const Pt& c, const Pt& d) {
    if ((a == c && b == d) || (a == d && b == c)) return true;
    if (a == c) return on_segment(a, b, d) || on_segment(c, d, b);
    if (a == d) return on_segment(a, b, c) || on_segment(c, d, b);
    if (b == c) return on_segment(a, b, d) || on_segment(c, d, a);
    if (b == d) return on_segment(a, b, c) || on_segment(c, d, a);

    if (max(a.x, b.x) < min(c.x, d.x) || max(c.x, d.x) < min(a.x, b.x)) return false;
    if (max(a.y, b.y) < min(c.y, d.y) || max(c.y, d.y) < min(a.y, b.y)) return false;

    int64 c1 = cross(a, b, c);
    int64 c2 = cross(a, b, d);
    int64 c3 = cross(c, d, a);
    int64 c4 = cross(c, d, b);

    if (c1 == 0 && on_segment(a, b, c)) return true;
    if (c2 == 0 && on_segment(a, b, d)) return true;
    if (c3 == 0 && on_segment(c, d, a)) return true;
    if (c4 == 0 && on_segment(c, d, b)) return true;

    return ((c1 > 0) != (c2 > 0)) && ((c3 > 0) != (c4 > 0));
}

int64 mod_pow(int64 base, int64 exp, int64 mod) {
    int64 res = 1 % mod;
    base %= mod;
    if (base < 0) base += mod;
    while (exp > 0) {
        if (exp & 1) res = (i128)res * base % mod;
        base = (i128)base * base % mod;
        exp >>= 1;
    }
    return res;
}

int64 mod_inv(int64 a, int64 mod) {
    return mod_pow(a, mod - 2, mod);
}

pair<int64, int64> reduce_frac(int64 p, int64 q) {
    if (q < 0) { p = -p; q = -q; }
    if (p == 0) return {0, 1};
    int64 g = std::gcd(llabs(p), q);
    return {p / g, q / g};
}

// Evaluate y(p/q) for segment (a, b) assuming min(a.x, b.x) < p/q < max(a.x, b.x).
// Returns (num, den) with den > 0, where den = q * |b.x - a.x| <= 2 * 10^6.
pair<int64, int64> eval_edge_y(const Pt& a, const Pt& b, int64 p, int64 q) {
    Pt u = a, v = b;
    if (u.x > v.x) swap(u, v);
    int64 dx = v.x - u.x;
    int64 dy = v.y - u.y;
    int64 den = q * dx;
    int64 num = u.y * den + dy * (p - q * u.x);
    return {num, den};
}

// Compute L(p/q) modulo (MOD1, MOD2) for a set of edges crossing x = p/q (p/q not an integer).
pair<int64, int64> eval_L_mod(const vector<pair<int, int>>& edges, const vector<Pt>& pts, int64 p, int64 q) {
    struct YVal {
        int64 num, den;
        bool operator<(const YVal& o) const {
            return (i128)num * o.den < (i128)o.num * den;
        }
    };
    vector<YVal> ys;
    ys.reserve(edges.size());
    for (auto [u, v] : edges) {
        const Pt& a = pts[u];
        const Pt& b = pts[v];
        int64 mnx = min(a.x, b.x), mxx = max(a.x, b.x);
        if (mnx * q < p && p < mxx * q) {
            auto [num, den] = eval_edge_y(a, b, p, q);
            ys.push_back({num, den});
        }
    }
    sort(ys.begin(), ys.end());
    int64 ans1 = 0, ans2 = 0;
    for (size_t i = 0; i + 1 < ys.size(); i += 2) {
        int64 v1_lo = ((ys[i].num % MOD1 + MOD1) % MOD1) * mod_inv(ys[i].den, MOD1) % MOD1;
        int64 v1_hi = ((ys[i + 1].num % MOD1 + MOD1) % MOD1) * mod_inv(ys[i + 1].den, MOD1) % MOD1;
        ans1 = (ans1 + v1_hi - v1_lo + MOD1) % MOD1;

        int64 v2_lo = ((ys[i].num % MOD2 + MOD2) % MOD2) * mod_inv(ys[i].den, MOD2) % MOD2;
        int64 v2_hi = ((ys[i + 1].num % MOD2 + MOD2) % MOD2) * mod_inv(ys[i + 1].den, MOD2) % MOD2;
        ans2 = (ans2 + v2_hi - v2_lo + MOD2) % MOD2;
    }
    return {ans1, ans2};
}

void answer_and_exit(int64 twice_area) {
    auto [u, v] = reduce_frac(twice_area, 2);
    cout << "! " << u << " " << v << '\n';
    cout.flush();
    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n) || n < 3) return 0;
    vector<Pt> pts(n);
    for (int i = 0; i < n; ++i) {
        if (!(cin >> pts[i].x >> pts[i].y)) return 0;
        pts[i].id = i;
    }

    map<pair<int64, int64>, pair<int64, int64>> query_cache;
    auto ask = [&](int64 p, int64 q) -> pair<int64, int64> {
        auto [rp, rq] = reduce_frac(p, q);
        auto it = query_cache.find({rp, rq});
        if (it != query_cache.end()) return it->second;
        cout << "? " << rp << " " << rq << '\n';
        cout.flush();
        int64 r, s;
        if (!(cin >> r >> s) || r < 0 || s <= 0) {
            exit(0);
        }
        return query_cache[{rp, rq}] = {r, s};
    };

    // 1. Compute convex hull keeping all collinear boundary points.
    vector<Pt> sorted_pts = pts;
    sort(sorted_pts.begin(), sorted_pts.end());
    vector<Pt> lower, upper;
    for (const auto& p : sorted_pts) {
        while (lower.size() >= 2 && cross(lower[lower.size() - 2], lower.back(), p) < 0) {
            lower.pop_back();
        }
        lower.push_back(p);
    }
    for (int i = n - 1; i >= 0; --i) {
        const auto& p = sorted_pts[i];
        while (upper.size() >= 2 && cross(upper[upper.size() - 2], upper.back(), p) < 0) {
            upper.pop_back();
        }
        upper.push_back(p);
    }
    vector<Pt> hull = lower;
    hull.pop_back();
    for (size_t i = 0; i + 1 < upper.size(); ++i) {
        hull.push_back(upper[i]);
    }

    int h = (int)hull.size();
    int64 hull_twice_area = 0;
    for (int i = 0; i < h; ++i) {
        const Pt& a = hull[i];
        const Pt& b = hull[(i + 1) % h];
        hull_twice_area += a.x * b.y - a.y * b.x;
    }
    hull_twice_area = llabs(hull_twice_area);

    // Layer 1: All vertices lie on the convex hull boundary -> unique simple polygon, 0 queries!
    if (h == n) {
        answer_and_exit(hull_twice_area);
    }

    // Collect sorted unique x-coordinates.
    vector<int64> xs;
    xs.reserve(n);
    for (const auto& p : pts) xs.push_back(p.x);
    sort(xs.begin(), xs.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());
    int m = (int)xs.size();

    // Helper to generate candidate non-integer rational queries in [0, 1000], q <= 1000.
    auto build_candidate_queries = [&]() -> vector<pair<int64, int64>> {
        vector<pair<int64, int64>> cands;
        auto add_q = [&](int64 num, int64 den) {
            if (den <= 0 || num <= 0 || num >= 1000 * den) return;
            auto [rp, rq] = reduce_frac(num, den);
            if (rq == 1 || rq > 1000) return; // avoid integer x so no vertex/vertical edge is hit
            cands.push_back({rp, rq});
        };
        for (int t = 0; t + 1 < m; ++t) {
            int64 a = xs[t], b = xs[t + 1];
            add_q(a + b, 2);
            add_q(2 * a + b, 3);
            add_q(a + 2 * b, 3);
            add_q(3 * a + b, 4);
            add_q(a + 3 * b, 4);
            add_q(2 * a + 3 * b, 5);
            add_q(3 * a + 2 * b, 5);
            add_q(3 * a + 4 * b, 7);
            add_q(4 * a + 3 * b, 7);
        }
        sort(cands.begin(), cands.end());
        cands.erase(unique(cands.begin(), cands.end()), cands.end());
        if (cands.size() > 600) {
            // Keep evenly spaced subset plus all odd-sum midpoints
            vector<pair<int64, int64>> sub;
            for (int t = 0; t + 1 < m; ++t) {
                auto [rp, rq] = reduce_frac(xs[t] + xs[t + 1], 2);
                if (rq == 2) sub.push_back({rp, rq});
            }
            size_t step = max<size_t>(1, cands.size() / 400);
            for (size_t i = 0; i < cands.size(); i += step) sub.push_back(cands[i]);
            sort(sub.begin(), sub.end());
            sub.erase(unique(sub.begin(), sub.end()), sub.end());
            return sub;
        }
        return cands;
    };

    // Layer 2A: Exactly 1 interior point (h == n - 1, any n <= 1000) -> at most h candidate polygons!
    if (h == n - 1) {
        vector<bool> on_hull(n, false);
        for (const auto& p : hull) on_hull[p.id] = true;
        int inner_id = -1;
        for (int i = 0; i < n; ++i) {
            if (!on_hull[i]) { inner_id = i; break; }
        }
        const Pt& qpt = pts[inner_id];

        vector<int64> cand_twice_area(h);
        for (int i = 0; i < h; ++i) {
            const Pt& a = hull[i];
            const Pt& b = hull[(i + 1) % h];
            int64 tri = llabs(cross(a, b, qpt));
            cand_twice_area[i] = hull_twice_area - tri;
        }

        vector<int> alive(h);
        iota(alive.begin(), alive.end(), 0);
        auto cands = build_candidate_queries();

        while (true) {
            bool all_same = true;
            for (size_t i = 1; i < alive.size(); ++i) {
                if (cand_twice_area[alive[i]] != cand_twice_area[alive[0]]) {
                    all_same = false;
                    break;
                }
            }
            if (all_same) {
                answer_and_exit(cand_twice_area[alive[0]]);
            }

            // Pick query minimizing maximum distinct areas in any response bucket.
            int best_idx = -1;
            int best_max_distinct = INT_MAX;
            int best_sum_distinct = INT_MAX;

            for (int qi = 0; qi < (int)cands.size(); ++qi) {
                auto [p, q] = cands[qi];
                // L_poly_i(p/q) = L_hull(p/q) - L_tri_i(p/q); sorting by L_tri_i(p/q) groups identically!
                vector<pair<pair<int64, int64>, int64>> buckets;
                buckets.reserve(alive.size());
                for (int idx : alive) {
                    vector<pair<int, int>> tri_edges = {
                        {hull[idx].id, hull[(idx + 1) % h].id},
                        {hull[(idx + 1) % h].id, inner_id},
                        {inner_id, hull[idx].id}
                    };
                    auto lmod = eval_L_mod(tri_edges, pts, p, q);
                    buckets.push_back({lmod, cand_twice_area[idx]});
                }
                sort(buckets.begin(), buckets.end());
                int max_d = 0, sum_d = 0;
                for (size_t i = 0; i < buckets.size(); ) {
                    size_t j = i;
                    int distinct_a = 0;
                    int64 last_a = -1;
                    while (j < buckets.size() && buckets[j].first == buckets[i].first) {
                        if (buckets[j].second != last_a) {
                            ++distinct_a;
                            last_a = buckets[j].second;
                        }
                        ++j;
                    }
                    max_d = max(max_d, distinct_a);
                    sum_d += distinct_a;
                    i = j;
                }
                if (max_d < best_max_distinct || (max_d == best_max_distinct && sum_d < best_sum_distinct)) {
                    best_max_distinct = max_d;
                    best_sum_distinct = sum_d;
                    best_idx = qi;
                }
            }

            if (best_idx == -1) break;
            auto [p, q] = cands[best_idx];
            auto [r, s] = ask(p, q);
            int64 target1 = (r % MOD1) * mod_inv(s, MOD1) % MOD1;
            int64 target2 = (r % MOD2) * mod_inv(s, MOD2) % MOD2;

            vector<pair<int, int>> hull_edges(h);
            for (int i = 0; i < h; ++i) hull_edges[i] = {hull[i].id, hull[(i + 1) % h].id};
            auto [hl1, hl2] = eval_L_mod(hull_edges, pts, p, q);

            vector<int> next_alive;
            for (int idx : alive) {
                vector<pair<int, int>> tri_edges = {
                    {hull[idx].id, hull[(idx + 1) % h].id},
                    {hull[(idx + 1) % h].id, inner_id},
                    {inner_id, hull[idx].id}
                };
                auto [tl1, tl2] = eval_L_mod(tri_edges, pts, p, q);
                int64 pl1 = (hl1 - tl1 + MOD1) % MOD1;
                int64 pl2 = (hl2 - tl2 + MOD2) % MOD2;
                if (pl1 == target1 && pl2 == target2) {
                    next_alive.push_back(idx);
                }
            }
            if (next_alive.empty() || next_alive.size() == alive.size()) break;
            alive.swap(next_alive);
        }
    }

    // Precompute valid_edge[u][v] in O(n^2 log n) for Layer 2B & Layer 3.
    vector<vector<uint8_t>> valid_edge(n, vector<uint8_t>(n, 0));
    for (int u = 0; u < n; ++u) {
        struct RayPt {
            int64 rx, ry, dist2;
            int v;
            bool operator<(const RayPt& o) const {
                if (rx != o.rx) return rx < o.rx;
                if (ry != o.ry) return ry < o.ry;
                return dist2 < o.dist2;
            }
        };
        vector<RayPt> rays;
        rays.reserve(n - 1);
        for (int v = 0; v < n; ++v) {
            if (u == v) continue;
            int64 dx = pts[v].x - pts[u].x;
            int64 dy = pts[v].y - pts[u].y;
            int64 g = std::gcd(llabs(dx), llabs(dy));
            rays.push_back({dx / g, dy / g, dx * dx + dy * dy, v});
        }
        sort(rays.begin(), rays.end());
        for (size_t i = 0; i < rays.size(); ++i) {
            if (i == 0 || rays[i].rx != rays[i - 1].rx || rays[i].ry != rays[i - 1].ry) {
                valid_edge[u][rays[i].v] = 1;
            }
        }
    }

    // Layer 2B: Small n (n <= 12) exact simple-polygon enumeration + decision tree.
    if (n <= 12) {
        vector<int> hull_pos(n, -1);
        for (int i = 0; i < h; ++i) hull_pos[hull[i].id] = i;
        int max_skipped_hull = n - h;

        struct Poly {
            vector<pair<int, int>> edges;
            int64 twice_area;
        };
        vector<Poly> polys;
        vector<int> path = {hull[0].id};
        vector<uint8_t> vis(n, 0);
        vis[hull[0].id] = 1;
        int states = 0;
        bool aborted = false;

        auto dfs = [&](auto& self, int skipped_hull) -> void {
            if (aborted) return;
            if (++states > 40000 || polys.size() > 5000) {
                aborted = true;
                return;
            }
            int u = path.back();
            if ((int)path.size() == n) {
                int start = path[0];
                if (path[1] > path.back()) return; // break reversal symmetry
                if (!valid_edge[u][start]) return;
                int final_skip = skipped_hull;
                if (hull_pos[u] != -1) {
                    int nxt_h = (hull_pos[u] + 1) % h;
                    int prv_h = (hull_pos[u] - 1 + h) % h;
                    if (start != hull[nxt_h].id && start != hull[prv_h].id) ++final_skip;
                    if (final_skip > max_skipped_hull) return;
                }
                for (int i = 1; i + 2 < n; ++i) {
                    if (segments_improper_intersect(pts[u], pts[start], pts[path[i]], pts[path[i + 1]])) {
                        return;
                    }
                }
                Poly poly;
                poly.edges.reserve(n);
                int64 area2 = 0;
                for (int i = 0; i < n; ++i) {
                    int a = path[i], b = path[(i + 1) % n];
                    poly.edges.push_back({a, b});
                    area2 += pts[a].x * pts[b].y - pts[a].y * pts[b].x;
                }
                poly.twice_area = llabs(area2);
                polys.push_back(std::move(poly));
                return;
            }

            for (int v = 0; v < n; ++v) {
                if (vis[v] || !valid_edge[u][v]) continue;
                int next_skip = skipped_hull;
                if (hull_pos[u] != -1) {
                    int nxt_h = (hull_pos[u] + 1) % h;
                    int prv_h = (hull_pos[u] - 1 + h) % h;
                    if (v != hull[nxt_h].id && v != hull[prv_h].id) {
                        ++next_skip;
                        if (next_skip > max_skipped_hull) continue;
                    }
                }
                bool ok = true;
                for (int i = 0; i + 2 < (int)path.size(); ++i) {
                    if (segments_improper_intersect(pts[u], pts[v], pts[path[i]], pts[path[i + 1]])) {
                        ok = false;
                        break;
                    }
                }
                if (!ok) continue;

                vis[v] = 1;
                path.push_back(v);
                self(self, next_skip);
                path.pop_back();
                vis[v] = 0;
                if (aborted) return;
            }
        };

        dfs(dfs, 0);

        if (!aborted && !polys.empty()) {
            vector<int> alive(polys.size());
            iota(alive.begin(), alive.end(), 0);
            auto cands = build_candidate_queries();

            while (true) {
                bool all_same = true;
                for (size_t i = 1; i < alive.size(); ++i) {
                    if (polys[alive[i]].twice_area != polys[alive[0]].twice_area) {
                        all_same = false;
                        break;
                    }
                }
                if (all_same) {
                    answer_and_exit(polys[alive[0]].twice_area);
                }

                int best_idx = -1;
                int best_max_distinct = INT_MAX;
                int best_sum_distinct = INT_MAX;

                for (int qi = 0; qi < (int)cands.size(); ++qi) {
                    auto [p, q] = cands[qi];
                    vector<pair<pair<int64, int64>, int64>> buckets;
                    buckets.reserve(alive.size());
                    for (int idx : alive) {
                        auto lmod = eval_L_mod(polys[idx].edges, pts, p, q);
                        buckets.push_back({lmod, polys[idx].twice_area});
                    }
                    sort(buckets.begin(), buckets.end());
                    int max_d = 0, sum_d = 0;
                    for (size_t i = 0; i < buckets.size(); ) {
                        size_t j = i;
                        int distinct_a = 0;
                        int64 last_a = -1;
                        while (j < buckets.size() && buckets[j].first == buckets[i].first) {
                            if (buckets[j].second != last_a) {
                                ++distinct_a;
                                last_a = buckets[j].second;
                            }
                            ++j;
                        }
                        max_d = max(max_d, distinct_a);
                        sum_d += distinct_a;
                        i = j;
                    }
                    if (max_d < best_max_distinct || (max_d == best_max_distinct && sum_d < best_sum_distinct)) {
                        best_max_distinct = max_d;
                        best_sum_distinct = sum_d;
                        best_idx = qi;
                    }
                }

                if (best_idx == -1) break;
                auto [p, q] = cands[best_idx];
                auto [r, s] = ask(p, q);
                int64 target1 = (r % MOD1) * mod_inv(s, MOD1) % MOD1;
                int64 target2 = (r % MOD2) * mod_inv(s, MOD2) % MOD2;

                vector<int> next_alive;
                for (int idx : alive) {
                    auto [pl1, pl2] = eval_L_mod(polys[idx].edges, pts, p, q);
                    if (pl1 == target1 && pl2 == target2) {
                        next_alive.push_back(idx);
                    }
                }
                if (next_alive.empty() || next_alive.size() == alive.size()) break;
                alive.swap(next_alive);
            }
        }
    }

    // Layer 3: General vertical slab sweep with exact edge deduction from both sides.
    vector<vector<int>> verts_at_x(m);
    for (int i = 0; i < n; ++i) {
        int xi = (int)(lower_bound(xs.begin(), xs.end(), pts[i].x) - xs.begin());
        verts_at_x[xi].push_back(i);
    }

    vector<uint8_t> slab_done(m - 1, 0);
    vector<int64> slab_L1(m - 1, 0), slab_L2(m - 1, 0);

    set<pair<int, int>> known_edges;
    vector<int> deg(n, 0);
    auto add_known_edge = [&](int u, int v) -> bool {
        if (u > v) swap(u, v);
        if (known_edges.insert({u, v}).second) {
            deg[u]++;
            deg[v]++;
            return true;
        }
        return false;
    };

    auto is_edge_compatible = [&](int u, int v) -> bool {
        int a = min(u, v), b = max(u, v);
        if (known_edges.count({a, b})) return true;
        if (deg[u] >= 2 || deg[v] >= 2) return false;
        if (!valid_edge[u][v]) return false;
        for (auto [eu, ev] : known_edges) {
            if (segments_improper_intersect(pts[u], pts[v], pts[eu], pts[ev])) {
                return false;
            }
        }
        return true;
    };

    auto query_slab = [&](int t) {
        if (slab_done[t]) return;
        int64 p = xs[t] + xs[t + 1];
        int64 q = 2;
        auto [r, s] = ask(p, q);
        slab_L1[t] = (r % MOD1) * mod_inv(s, MOD1) % MOD1;
        slab_L2[t] = (r % MOD2) * mod_inv(s, MOD2) % MOD2;
        slab_done[t] = 1;
    };

    // Sweep pass: dir = +1 (left-to-right), dir = -1 (right-to-left).
    auto sweep_pass = [&](int dir) -> bool {
        bool changed = false;
        bool active_known = true;
        vector<pair<int, int>> active_edges;

        int start_t = (dir == 1) ? 0 : (m - 2);
        int end_t = (dir == 1) ? (m - 1) : -1;

        for (int t = start_t; t != end_t; t += dir) {
            int col_idx = (dir == 1) ? t : (t + 1);
            if (!active_known) break;
            if (verts_at_x[col_idx].size() != 1) {
                active_known = false;
                break;
            }
            int v = verts_at_x[col_idx][0];
            vector<pair<int, int>> stay_edges;
            int c_in = 0;
            for (auto [eu, ev] : active_edges) {
                if (eu == v || ev == v) {
                    ++c_in;
                } else {
                    stay_edges.push_back({eu, ev});
                }
            }
            int c_out = 2 - c_in;
            if (c_out < 0 || c_out > 2) {
                active_known = false;
                break;
            }

            if (c_out == 0) {
                active_edges = std::move(stay_edges);
                if (!slab_done[t]) {
                    auto [l1, l2] = eval_L_mod(active_edges, pts, xs[t] + xs[t + 1], 2);
                    slab_L1[t] = l1;
                    slab_L2[t] = l2;
                    slab_done[t] = 1;
                }
                continue;
            }

            // Collect forward candidates w (with x(w) >= xs[t+1] if dir==1, or x(w) <= xs[t] if dir==-1).
            vector<int> cands;
            for (int w = 0; w < n; ++w) {
                if (w == v) continue;
                if (dir == 1 && pts[w].x < xs[t + 1]) continue;
                if (dir == -1 && pts[w].x > xs[t]) continue;
                int a = min(v, w), b = max(v, w);
                if (known_edges.count({a, b})) {
                    // Check if already in stay_edges (impossible since v wasn't in stay_edges)
                    cands.push_back(w);
                } else if (is_edge_compatible(v, w)) {
                    cands.push_back(w);
                }
            }

            if (c_out == 1) {
                // If one candidate is already in known_edges (and not in active_edges), it is forced!
                vector<int> forced;
                for (int w : cands) {
                    int a = min(v, w), b = max(v, w);
                    if (known_edges.count({a, b})) forced.push_back(w);
                }
                if (forced.size() == 1) cands = forced;

                if (cands.size() == 1) {
                    int w = cands[0];
                    if (add_known_edge(v, w)) changed = true;
                    active_edges = std::move(stay_edges);
                    active_edges.push_back({v, w});
                    if (!slab_done[t]) {
                        auto [l1, l2] = eval_L_mod(active_edges, pts, xs[t] + xs[t + 1], 2);
                        slab_L1[t] = l1;
                        slab_L2[t] = l2;
                        slab_done[t] = 1;
                    }
                } else if (cands.size() > 1) {
                    query_slab(t);
                    vector<int> matching;
                    for (int w : cands) {
                        auto test_edges = stay_edges;
                        test_edges.push_back({v, w});
                        auto [l1, l2] = eval_L_mod(test_edges, pts, xs[t] + xs[t + 1], 2);
                        if (l1 == slab_L1[t] && l2 == slab_L2[t]) {
                            matching.push_back(w);
                        }
                    }
                    if (matching.size() == 1) {
                        int w = matching[0];
                        if (add_known_edge(v, w)) changed = true;
                        active_edges = std::move(stay_edges);
                        active_edges.push_back({v, w});
                    } else {
                        active_known = false;
                        break;
                    }
                } else {
                    active_known = false;
                    break;
                }
            } else { // c_out == 2
                vector<pair<int, int>> pairs;
                for (size_t i = 0; i < cands.size(); ++i) {
                    for (size_t j = i + 1; j < cands.size(); ++j) {
                        int w1 = cands[i], w2 = cands[j];
                        bool k1 = known_edges.count({min(v, w1), max(v, w1)});
                        bool k2 = known_edges.count({min(v, w2), max(v, w2)});
                        if (!k1 && deg[v] + (k2 ? 1 : 0) >= 2) continue;
                        if (!k2 && deg[v] + (k1 ? 1 : 0) >= 2) continue;
                        pairs.push_back({w1, w2});
                    }
                }
                if (pairs.size() == 1) {
                    auto [w1, w2] = pairs[0];
                    if (add_known_edge(v, w1)) changed = true;
                    if (add_known_edge(v, w2)) changed = true;
                    active_edges = std::move(stay_edges);
                    active_edges.push_back({v, w1});
                    active_edges.push_back({v, w2});
                    if (!slab_done[t]) {
                        auto [l1, l2] = eval_L_mod(active_edges, pts, xs[t] + xs[t + 1], 2);
                        slab_L1[t] = l1;
                        slab_L2[t] = l2;
                        slab_done[t] = 1;
                    }
                } else if (pairs.size() > 1) {
                    query_slab(t);
                    vector<pair<int, int>> matching;
                    for (auto [w1, w2] : pairs) {
                        auto test_edges = stay_edges;
                        test_edges.push_back({v, w1});
                        test_edges.push_back({v, w2});
                        auto [l1, l2] = eval_L_mod(test_edges, pts, xs[t] + xs[t + 1], 2);
                        if (l1 == slab_L1[t] && l2 == slab_L2[t]) {
                            matching.push_back({w1, w2});
                        }
                    }
                    if (matching.size() == 1) {
                        auto [w1, w2] = matching[0];
                        if (add_known_edge(v, w1)) changed = true;
                        if (add_known_edge(v, w2)) changed = true;
                        active_edges = std::move(stay_edges);
                        active_edges.push_back({v, w1});
                        active_edges.push_back({v, w2});
                    } else {
                        active_known = false;
                        break;
                    }
                } else {
                    active_known = false;
                    break;
                }
            }
        }
        return changed;
    };

    while (true) {
        bool c1 = sweep_pass(1);
        bool c2 = sweep_pass(-1);
        if (!c1 && !c2) break;
    }

    // Query any remaining undetermined slabs directly at their midpoints.
    int64 twice_area_mod1 = 0;
    for (int t = 0; t + 1 < m; ++t) {
        query_slab(t);
        int64 width = xs[t + 1] - xs[t];
        twice_area_mod1 = (twice_area_mod1 + (i128)(2 * width) * slab_L1[t]) % MOD1;
    }

    answer_and_exit(twice_area_mod1);
    return 0;
}
