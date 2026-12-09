#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;

namespace FastIO {
static constexpr size_t BUF_SIZE = 1 << 20;
static char buf[BUF_SIZE];
static size_t pos = 0, len = 0;

inline char next_char() {
    if (pos == len) {
        pos = 0;
        len = fread(buf, 1, BUF_SIZE, stdin);
        if (len == 0) return EOF;
    }
    return buf[pos++];
}

inline int32_t read_int() {
    char c = next_char();
    while (c <= ' ') {
        if (c == EOF) return 0;
        c = next_char();
    }
    bool neg = false;
    if (c == '-') {
        neg = true;
        c = next_char();
    }
    int64_t val = 0;
    while (c >= '0' && c <= '9') {
        val = val * 10 + (c - '0');
        c = next_char();
    }
    return neg ? (int32_t)(-val) : (int32_t)val;
}
}  // namespace FastIO

struct Event {
    int32_t x;
    int32_t id_type;  // (id << 1) | type, type: 0 = REMOVE, 1 = INSERT
};

struct TaggedPt {
    int64_t nx, ny;
    int32_t d, tag;
};

struct Inc {
    int32_t c, vid;
};

struct RelPt {
    int64_t rx, ry;
    int32_t vid;
};

static inline uint32_t treap_prio(int32_t u) {
    uint32_t z = (uint32_t)u + 0x9e3779b9u;
    z = (z ^ (z >> 16)) * 0x85ebca6bu;
    z = (z ^ (z >> 13)) * 0xc2b2ae35u;
    return z ^ (z >> 16);
}

static inline TaggedPt make_tagged(int64_t nx, int64_t ny, int32_t d, int32_t tag) {
    int64_t rx = nx % d;
    if (rx < 0) rx = -rx;
    int64_t ry = ny % d;
    if (ry < 0) ry = -ry;
    int32_t g = std::gcd(d, (int32_t)rx);
    if (g > 1) g = std::gcd(g, (int32_t)ry);
    if (g > 1) {
        nx /= g;
        ny /= g;
        d /= g;
    }
    return {nx, ny, d, tag};
}

int main() {
    int32_t n = FastIO::read_int();
    int32_t Sx = FastIO::read_int();
    int32_t Sy = FastIO::read_int();
    int32_t Tx = FastIO::read_int();
    int32_t Ty = FastIO::read_int();

    vector<int32_t> x(n + 1), y(n + 1), r(n + 1), v(n + 1);
    for (int32_t i = 1; i <= n; ++i) {
        x[i] = FastIO::read_int();
        y[i] = FastIO::read_int();
        r[i] = FastIO::read_int();
        v[i] = FastIO::read_int();
    }

    if (Sx == Tx && Sy == Ty) {
        printf("0\n");
        return 0;
    }

    // ---------------- Phase 1: Sweep line for containment tree & external tangencies ----------------
    vector<int32_t> parent_circle(n + 1, 0);
    vector<pair<int32_t, int32_t>> edges;
    edges.reserve(n);

    {
        vector<Event> events;
        events.reserve((size_t)2 * n);
        for (int32_t i = 1; i <= n; ++i) {
            events.push_back({x[i] - r[i], (i << 1) | 1});
            events.push_back({x[i] + r[i], (i << 1) | 0});
        }

        sort(events.begin(), events.end(), [&](const Event& a, const Event& b) {
            if (a.x != b.x) return a.x < b.x;
            int ta = a.id_type & 1, tb = b.id_type & 1;
            if (ta != tb) return ta < tb;  // REMOVE (0) before INSERT (1)
            int ia = a.id_type >> 1, ib = b.id_type >> 1;
            if (y[ia] != y[ib]) return y[ia] < y[ib];
            if (ta == 0) return r[ia] < r[ib];  // REMOVE: smaller radius first
            return r[ia] > r[ib];               // INSERT: larger radius first
        });

        int32_t m_nodes = 2 * n + 1;
        vector<int32_t> ch0(m_nodes, 0), ch1(m_nodes, 0), par(m_nodes, 0);
        vector<int32_t> dl_prev(m_nodes, 0), dl_next(m_nodes, 0);
        int32_t root = 0;

        auto rotate = [&](int32_t u) {
            int32_t f = par[u], g = par[f];
            if (ch1[f] == u) {
                int32_t b = ch0[u];
                ch1[f] = b;
                if (b) par[b] = f;
                ch0[u] = f;
            } else {
                int32_t b = ch1[u];
                ch0[f] = b;
                if (b) par[b] = f;
                ch1[u] = f;
            }
            par[f] = u;
            par[u] = g;
            if (g) {
                if (ch1[g] == f) ch1[g] = u;
                else ch0[g] = u;
            } else {
                root = u;
            }
        };

        auto erase_node = [&](int32_t u) {
            while (ch0[u] && ch1[u]) {
                if (treap_prio(ch0[u]) > treap_prio(ch1[u])) rotate(ch0[u]);
                else rotate(ch1[u]);
            }
            int32_t c = ch0[u] ? ch0[u] : ch1[u];
            int32_t f = par[u];
            if (c) par[c] = f;
            if (f) {
                if (ch1[f] == u) ch1[f] = c;
                else ch0[f] = c;
            } else {
                root = c;
            }
            ch0[u] = ch1[u] = par[u] = 0;
        };

        // Compare lower arc (i, -1) against active arc cur = (j, s2)
        auto cmp_lo_vs_arc = [&](int32_t i, int32_t cur) -> bool {
            int32_t j = (cur + 1) >> 1;
            int64_t dx = (int64_t)x[i] - x[j];
            int64_t dy = (int64_t)y[i] - y[j];
            int64_t d2 = dx * dx + dy * dy;
            if (r[j] > r[i]) {
                int64_t dr = r[j] - r[i];
                if (d2 <= dr * dr) {
                    // i is inside j: (i, -1) < (j, +1) [even cur], > (j, -1) [odd cur]
                    return (cur & 1) == 0;
                }
            } else if (r[i] > r[j]) {
                int64_t dr = r[i] - r[j];
                if (d2 <= dr * dr) {
                    return true;
                }
            }
            return y[i] < y[j];
        };

        auto check_ext_tangent = [&](int32_t a, int32_t b) {
            int64_t dx = (int64_t)x[a] - x[b];
            int64_t dy = (int64_t)y[a] - y[b];
            int64_t sr = (int64_t)r[a] + r[b];
            if (dx * dx + dy * dy == sr * sr) {
                if (a > b) swap(a, b);
                edges.emplace_back(a, b);
            }
        };

        size_t total_ev = events.size();
        size_t L = 0;
        while (L < total_ev) {
            int32_t cur_x = events[L].x;
            size_t R = L;
            while (R < total_ev && events[R].x == cur_x) ++R;
            size_t M = L;
            while (M < R && (events[M].id_type & 1) == 0) ++M;

            // Process REMOVEs in [L, M)
            for (size_t idx = L; idx < M; ++idx) {
                int32_t i = events[idx].id_type >> 1;
                int32_t u = 2 * i - 1, w = 2 * i;
                int32_t p = dl_prev[u], nxt = dl_next[w];
                dl_next[p] = nxt;
                dl_prev[nxt] = p;
                if (p && nxt && ((p & 1) == 0) && ((nxt & 1) == 1)) {
                    check_ext_tangent(p >> 1, (nxt + 1) >> 1);
                }
                erase_node(u);
                erase_node(w);
            }

            // Process INSERTs in [M, R)
            for (size_t idx = M; idx < R; ++idx) {
                int32_t i = events[idx].id_type >> 1;
                int32_t u = 2 * i - 1, w = 2 * i;
                int32_t cur = root, f = 0, dir = 0, succ = 0;
                while (cur) {
                    f = cur;
                    if (cmp_lo_vs_arc(i, cur)) {
                        succ = cur;
                        dir = 0;
                        cur = ch0[cur];
                    } else {
                        dir = 1;
                        cur = ch1[cur];
                    }
                }
                par[u] = f;
                if (f) {
                    if (dir == 0) ch0[f] = u;
                    else ch1[f] = u;
                } else {
                    root = u;
                }
                uint32_t pu = treap_prio(u);
                while (par[u] && pu > treap_prio(par[u])) rotate(u);

                // Insert w immediately after u in BST order
                if (!ch1[u]) {
                    ch1[u] = w;
                    par[w] = u;
                } else {
                    int32_t t = ch1[u];
                    while (ch0[t]) t = ch0[t];
                    ch0[t] = w;
                    par[w] = t;
                }
                uint32_t pw = treap_prio(w);
                while (par[w] && pw > treap_prio(par[w])) rotate(w);

                // Update DLL: insert u, w between p and succ
                int32_t p = dl_prev[succ];
                dl_next[p] = u;
                dl_prev[u] = p;
                dl_next[u] = w;
                dl_prev[w] = u;
                dl_next[w] = succ;
                dl_prev[succ] = w;

                // Determine parent and check vertical/oblique external tangencies
                if (succ == 0) {
                    parent_circle[i] = 0;
                } else if ((succ & 1) == 0) {
                    parent_circle[i] = succ >> 1;
                } else {
                    int32_t k = (succ + 1) >> 1;
                    parent_circle[i] = parent_circle[k];
                    check_ext_tangent(i, k);
                }
                if (p && ((p & 1) == 0)) {
                    check_ext_tangent(p >> 1, i);
                }
            }

            // Match horizontal external tangencies at x = cur_x
            size_t p1 = L, p2 = M;
            while (p1 < M && p2 < R) {
                int32_t i1 = events[p1].id_type >> 1;
                int32_t i2 = events[p2].id_type >> 1;
                if (y[i1] < y[i2]) {
                    ++p1;
                } else if (y[i1] > y[i2]) {
                    ++p2;
                } else {
                    int32_t cy = y[i1];
                    while (p1 + 1 < M && y[events[p1 + 1].id_type >> 1] == cy) ++p1;
                    int32_t a = events[p1].id_type >> 1;
                    int32_t b = i2;
                    if (a > b) swap(a, b);
                    edges.emplace_back(a, b);
                    ++p1;
                    while (p2 < R && y[events[p2].id_type >> 1] == cy) ++p2;
                }
            }

            L = R;
        }
    }

    // Deduplicate external tangencies
    sort(edges.begin(), edges.end());
    edges.erase(unique(edges.begin(), edges.end()), edges.end());
    int32_t num_ext = (int32_t)edges.size();

    // Count parent-child internal tangencies
    int32_t num_int = 0;
    for (int32_t i = 1; i <= n; ++i) {
        int32_t p = parent_circle[i];
        if (p) {
            int64_t dx = (int64_t)x[i] - x[p];
            int64_t dy = (int64_t)y[i] - y[p];
            int64_t dr = (int64_t)r[p] - r[i];
            if (dx * dx + dy * dy == dr * dr) ++num_int;
        }
    }

    // ---------------- Phase 2: Exact rational tangent points & vertex merging ----------------
    int32_t M_edges = num_ext + num_int;
    edges.reserve(M_edges);
    vector<TaggedPt> tagged_pts;
    tagged_pts.reserve((size_t)M_edges + 2);

    for (int32_t e = 0; e < num_ext; ++e) {
        int32_t a = edges[e].first, b = edges[e].second;
        int64_t nx = (int64_t)r[b] * x[a] + (int64_t)r[a] * x[b];
        int64_t ny = (int64_t)r[b] * y[a] + (int64_t)r[a] * y[b];
        int32_t d = r[a] + r[b];
        tagged_pts.push_back(make_tagged(nx, ny, d, e));
    }

    for (int32_t i = 1; i <= n; ++i) {
        int32_t p = parent_circle[i];
        if (p) {
            int64_t dx = (int64_t)x[i] - x[p];
            int64_t dy = (int64_t)y[i] - y[p];
            int64_t dr = (int64_t)r[p] - r[i];
            if (dx * dx + dy * dy == dr * dr) {
                int32_t e = (int32_t)edges.size();
                edges.emplace_back(i, p);
                int64_t nx = (int64_t)r[p] * x[i] - (int64_t)r[i] * x[p];
                int64_t ny = (int64_t)r[p] * y[i] - (int64_t)r[i] * y[p];
                int32_t d = r[p] - r[i];
                tagged_pts.push_back(make_tagged(nx, ny, d, e));
            }
        }
    }
    vector<int32_t>().swap(parent_circle);

    tagged_pts.push_back({Sx, Sy, 1, M_edges});
    tagged_pts.push_back({Tx, Ty, 1, M_edges + 1});

    sort(tagged_pts.begin(), tagged_pts.end(), [](const TaggedPt& a, const TaggedPt& b) {
        if (a.nx != b.nx) return a.nx < b.nx;
        if (a.ny != b.ny) return a.ny < b.ny;
        return a.d < b.d;
    });

    vector<int64_t> pnx, pny;
    vector<int32_t> pd;
    pnx.reserve(tagged_pts.size());
    pny.reserve(tagged_pts.size());
    pd.reserve(tagged_pts.size());

    vector<Inc> inc;
    inc.reserve((size_t)2 * M_edges + 4);

    int32_t V = 0, vid_S = -1, vid_T = -1;
    for (size_t idx = 0; idx < tagged_pts.size(); ++idx) {
        if (idx == 0 || tagged_pts[idx].nx != tagged_pts[idx - 1].nx ||
            tagged_pts[idx].ny != tagged_pts[idx - 1].ny ||
            tagged_pts[idx].d != tagged_pts[idx - 1].d) {
            pnx.push_back(tagged_pts[idx].nx);
            pny.push_back(tagged_pts[idx].ny);
            pd.push_back(tagged_pts[idx].d);
            ++V;
        }
        int32_t vid = V - 1;
        int32_t tag = tagged_pts[idx].tag;
        if (tag < M_edges) {
            inc.push_back({edges[tag].first, vid});
            inc.push_back({edges[tag].second, vid});
        } else if (tag == M_edges) {
            vid_S = vid;
        } else {
            vid_T = vid;
        }
    }
    vector<TaggedPt>().swap(tagged_pts);
    vector<pair<int32_t, int32_t>>().swap(edges);

    for (int32_t i = 1; i <= n; ++i) {
        int64_t r2 = (int64_t)r[i] * r[i];
        int64_t dx = (int64_t)Sx - x[i], dy = (int64_t)Sy - y[i];
        if (dx * dx + dy * dy == r2) inc.push_back({i, vid_S});
        dx = (int64_t)Tx - x[i];
        dy = (int64_t)Ty - y[i];
        if (dx * dx + dy * dy == r2) inc.push_back({i, vid_T});
    }

    // ---------------- Phase 3: Group by circle & build undirected arc edges ----------------
    vector<int32_t> c_head(n + 2, 0);
    for (const auto& it : inc) ++c_head[it.c + 1];
    for (int32_t c = 1; c <= n + 1; ++c) c_head[c] += c_head[c - 1];

    vector<int32_t> c_vids(inc.size());
    {
        vector<int32_t> cur(c_head.begin(), c_head.begin() + n + 1);
        for (const auto& it : inc) {
            c_vids[cur[it.c]++] = it.vid;
        }
    }
    vector<Inc>().swap(inc);

    vector<int32_t> c_len(n + 1, 0);
    size_t total_E = 0;
    for (int32_t c = 1; c <= n; ++c) {
        int32_t l = c_head[c], rr = c_head[c + 1];
        if (rr - l >= 2) {
            auto beg = c_vids.begin() + l;
            auto end = c_vids.begin() + rr;
            sort(beg, end);
            int32_t k = (int32_t)(unique(beg, end) - beg);
            c_len[c] = k;
            if (k == 2) total_E += 1;
            else if (k >= 3) total_E += (size_t)k;
        }
    }

    vector<int32_t> eu, ev;
    vector<double> ew;
    eu.reserve(total_E);
    ev.reserve(total_E);
    ew.reserve(total_E);

    constexpr long double TWO_PI_L = 6.283185307179586476925286766559005768L;
    vector<RelPt> pts_buf;

    for (int32_t c = 1; c <= n; ++c) {
        int32_t k = c_len[c];
        if (k < 2) continue;
        int32_t l = c_head[c];
        long double vr = (long double)v[c] * (long double)r[c];

        if (k == 2) {
            int32_t u = c_vids[l], w = c_vids[l + 1];
            int64_t ax = pnx[u] - (int64_t)x[c] * pd[u];
            int64_t ay = pny[u] - (int64_t)y[c] * pd[u];
            int64_t bx = pnx[w] - (int64_t)x[c] * pd[w];
            int64_t by = pny[w] - (int64_t)y[c] * pd[w];
            __int128 cross = (__int128)ax * by - (__int128)ay * bx;
            __int128 dot = (__int128)ax * bx + (__int128)ay * by;
            if (cross < 0) cross = -cross;
            long double ang = atan2l((long double)cross, (long double)dot);
            eu.push_back(u);
            ev.push_back(w);
            ew.push_back((double)(vr * ang));
        } else {
            pts_buf.resize(k);
            for (int32_t j = 0; j < k; ++j) {
                int32_t u = c_vids[l + j];
                pts_buf[j] = {pnx[u] - (int64_t)x[c] * pd[u],
                              pny[u] - (int64_t)y[c] * pd[u], u};
            }
            sort(pts_buf.begin(), pts_buf.end(), [](const RelPt& a, const RelPt& b) {
                int ha = (a.ry < 0 || (a.ry == 0 && a.rx < 0)) ? 1 : 0;
                int hb = (b.ry < 0 || (b.ry == 0 && b.rx < 0)) ? 1 : 0;
                if (ha != hb) return ha < hb;
                return (__int128)a.rx * b.ry - (__int128)a.ry * b.rx > 0;
            });
            for (int32_t j = 0; j < k; ++j) {
                const RelPt& a = pts_buf[j];
                const RelPt& b = pts_buf[(j + 1 == k) ? 0 : (j + 1)];
                __int128 cross = (__int128)a.rx * b.ry - (__int128)a.ry * b.rx;
                __int128 dot = (__int128)a.rx * b.rx + (__int128)a.ry * b.ry;
                long double dtheta = atan2l((long double)cross, (long double)dot);
                if (dtheta < 0.0L) dtheta += TWO_PI_L;
                eu.push_back(a.vid);
                ev.push_back(b.vid);
                ew.push_back((double)(vr * dtheta));
            }
        }
    }

    // Free all geometry arrays before building CSR graph
    vector<RelPt>().swap(pts_buf);
    vector<int32_t>().swap(x);
    vector<int32_t>().swap(y);
    vector<int32_t>().swap(r);
    vector<int32_t>().swap(v);
    vector<int64_t>().swap(pnx);
    vector<int64_t>().swap(pny);
    vector<int32_t>().swap(pd);
    vector<int32_t>().swap(c_head);
    vector<int32_t>().swap(c_vids);
    vector<int32_t>().swap(c_len);

    // ---------------- Phase 4: Build CSR & run Dijkstra (indexed 4-ary heap) ----------------
    vector<int32_t> head(V + 1, 0);
    size_t E = eu.size();
    for (size_t i = 0; i < E; ++i) {
        ++head[eu[i] + 1];
        ++head[ev[i] + 1];
    }
    for (int32_t i = 1; i <= V; ++i) head[i] += head[i - 1];

    vector<int32_t> to(2 * E);
    vector<double> w(2 * E);
    {
        vector<int32_t> cur(head.begin(), head.begin() + V);
        for (size_t i = 0; i < E; ++i) {
            int32_t a = eu[i], b = ev[i];
            double wt = ew[i];
            int32_t pa = cur[a]++;
            to[pa] = b;
            w[pa] = wt;
            int32_t pb = cur[b]++;
            to[pb] = a;
            w[pb] = wt;
        }
    }
    vector<int32_t>().swap(eu);
    vector<int32_t>().swap(ev);
    vector<double>().swap(ew);

    const double INF = numeric_limits<double>::infinity();
    vector<double> dist(V, INF);
    vector<int32_t> heap(V);
    vector<int32_t> hpos(V, -1);
    int32_t hsz = 0;

    auto sift_up = [&](int32_t idx) {
        int32_t u = heap[idx];
        double du = dist[u];
        while (idx > 0) {
            int32_t p = (idx - 1) >> 2;
            int32_t vp = heap[p];
            if (dist[vp] <= du) break;
            heap[idx] = vp;
            hpos[vp] = idx;
            idx = p;
        }
        heap[idx] = u;
        hpos[u] = idx;
    };

    auto push_or_decrease = [&](int32_t u) {
        if (hpos[u] == -1) {
            int32_t idx = hsz++;
            heap[idx] = u;
            hpos[u] = idx;
            sift_up(idx);
        } else {
            sift_up(hpos[u]);
        }
    };

    auto pop_min = [&]() -> int32_t {
        int32_t res = heap[0];
        hpos[res] = -1;
        int32_t u = heap[--hsz];
        if (hsz > 0) {
            double du = dist[u];
            int32_t idx = 0;
            while (true) {
                int32_t c = (idx << 2) + 1;
                if (c >= hsz) break;
                int32_t best = c;
                double db = dist[heap[c]];
                int32_t lim = (c + 4 < hsz) ? (c + 4) : hsz;
                for (int32_t k = c + 1; k < lim; ++k) {
                    double dk = dist[heap[k]];
                    if (dk < db) {
                        db = dk;
                        best = k;
                    }
                }
                if (du <= db) break;
                int32_t vb = heap[best];
                heap[idx] = vb;
                hpos[vb] = idx;
                idx = best;
            }
            heap[idx] = u;
            hpos[u] = idx;
        }
        return res;
    };

    dist[vid_S] = 0.0;
    push_or_decrease(vid_S);

    while (hsz > 0) {
        int32_t u = pop_min();
        if (u == vid_T) break;
        double du = dist[u];
        int32_t end_e = head[u + 1];
        for (int32_t e = head[u]; e < end_e; ++e) {
            int32_t nxt = to[e];
            double nd = du + w[e];
            if (nd < dist[nxt]) {
                dist[nxt] = nd;
                push_or_decrease(nxt);
            }
        }
    }

    if (dist[vid_T] == INF) {
        printf("-1\n");
    } else {
        double ans = dist[vid_T];
        if (ans == 0.0) ans = 0.0;
        printf("%.16g\n", ans);
    }

    return 0;
}
