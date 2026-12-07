#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using ld = long double;

const int N = 100000;

struct F {
    int r, t;
};

struct C {
    int r, t, x;
};

struct Line {
    int p, k;
};

bool ask(int x1, int y1, int x2, int y2, ld &v) {
    cout << "query " << x1 << ' ' << y1 << ' ' << x2 << ' ' << y2 << '\n' << flush;
    if (!(cin >> v)) exit(0);
    if (v < -0.5L) exit(0);
    return true;
}

vector<F> get_factors(int y0, ld L) {
    vector<F> res;
    set<pair<int, int>> seen;

    ll A = llroundl(L * L / 4.0L);

    for (ll d = -3; d <= 3; ++d) {
        ll v = A + d;
        if (v <= 0) continue;

        for (ll a = 1; a * a <= v; ++a) {
            if (v % a != 0) continue;
            ll b = v / a;
            if ((a + b) & 1) continue;

            ll r = (a + b) / 2;
            ll s = (b - a) / 2;
            if (r < 100 || r > 50000 || s >= r) continue;

            for (int sg = -1; sg <= 1; sg += 2) {
                int t = (int)(sg * s);
                int cy = y0 + t;
                if (cy < r || cy > N - r) continue;

                ld pred = 2.0L * sqrtl((ld)r * r - (ld)t * t);
                if (fabsl(pred - L) > 3e-6L) continue;

                if (seen.insert({(int)r, t}).second) {
                    res.push_back({(int)r, t});
                }
            }

            if (s == 0) {
                int t = 0;
                int cy = y0;
                if (cy >= r && cy <= N - r) {
                    ld pred = 2.0L * sqrtl((ld)r * r);
                    if (fabsl(pred - L) <= 3e-6L &&
                        seen.insert({(int)r, t}).second) {
                        res.push_back({(int)r, t});
                    }
                }
            }
        }
    }

    sort(res.begin(), res.end(), [](const F &a, const F &b) {
        if (a.r != b.r) return a.r < b.r;
        return a.t < b.t;
    });
    return res;
}

ld discrete_distance(const F &f, int p, int k) {
    ll A = (ll)N * (f.t - k);
    ld z = (ld)A / (ld)p;
    ll x0 = (ll)floorl(z);
    ll best = LLONG_MAX;

    for (ll x : {x0, x0 + 1}) {
        x = max(x, (ll)f.r);
        x = min(x, (ll)(N - f.r));
        if (x < f.r || x > N - f.r) continue;
        best = min(best, llabs(A - (ll)p * x));
    }

    return (ld)best / (ld)N;
}

ld line_length(int r, int t, int x, int p, int k) {
    ld q = (ld)t - (ld)k - (ld)p * (ld)x / (ld)N;
    ld kk = 1.0L + (ld)p * (ld)p / ((ld)N * (ld)N);
    ld v = (ld)r * (ld)r - q * q / kk;
    if (v <= 0) return 0;
    return 2.0L * sqrtl(v);
}

Line choose_line(int y0, const vector<F> &fs, const vector<C> *cs,
                 const set<pair<int, int>> &used) {
    vector<int> ps;
    for (int p = 1; p <= 400; ++p) ps.push_back(p);
    for (int p = 1; p <= N; ++p) {
        if (N % p == 0) ps.push_back(p);
    }
    sort(ps.begin(), ps.end());
    ps.erase(unique(ps.begin(), ps.end()), ps.end());

    Line best{-1, 0};
    ld best_score = -1;

    for (int p : ps) {
        ld lo = (ld)-y0;
        ld hi = (ld)N - y0 - p;

        for (const F &f : fs) {
            lo = max(lo, (ld)f.t - f.r - (ld)p * f.r / N);
            hi = min(hi, (ld)f.t + f.r - (ld)p * (N - f.r) / N);
        }

        ll kl = (ll)floorl(lo) + 1;
        ll kh = (ll)ceill(hi) - 1;
        kl = max(kl, (ll)-y0);
        kh = min(kh, (ll)N - y0 - p);
        if (kl > kh) continue;

        vector<ld> pts;
        pts.push_back(lo);
        pts.push_back(hi);
        pts.push_back(0);

        for (const F &f : fs) {
            ld a = (ld)f.t - (ld)p * (N - f.r) / N;
            ld b = (ld)f.t - (ld)p * f.r / N;
            pts.push_back(a);
            pts.push_back(b);
        }

        sort(pts.begin(), pts.end());
        vector<ld> all = pts;
        for (size_t i = 0; i + 1 < pts.size(); ++i) {
            all.push_back((pts[i] + pts[i + 1]) / 2);
        }

        vector<int> ks;
        auto add_k = [&](ld z) {
            ll v = (ll)floorl(z);
            for (ll q : {v - 1, v, v + 1, (ll)ceill(z), (ll)ceill(z) + 1}) {
                if (q < kl || q > kh) continue;
                ks.push_back((int)q);
            }
        };

        for (ld z : all) add_k(z);

        if (p <= 3 && kh - kl <= 200000 &&
            (cs == nullptr || cs->size() < 5000)) {
            for (ll k = kl; k <= kh; ++k) ks.push_back((int)k);
        }

        sort(ks.begin(), ks.end());
        ks.erase(unique(ks.begin(), ks.end()), ks.end());

        for (int k : ks) {
            if (used.count({p, k})) continue;

            ld min_d = 1e18L;
            for (const F &f : fs) {
                min_d = min(min_d, discrete_distance(f, p, k));
            }

            ld score;
            if (cs != nullptr && !cs->empty()) {
                vector<ld> lens;
                lens.reserve(cs->size());
                for (const C &c : *cs) {
                    lens.push_back(line_length(c.r, c.t, c.x, p, k));
                }
                sort(lens.begin(), lens.end());
                ld sep = 1e18L;
                for (size_t i = 1; i < lens.size(); ++i) {
                    sep = min(sep, lens[i] - lens[i - 1]);
                }
                score = sep + 1e-12L * (ld)p * min_d;
            } else {
                score = (ld)p * min_d;
            }

            if (score > best_score) {
                best_score = score;
                best = {p, k};
            }
        }
    }

    if (best.p != -1) return best;

    for (int p = 1; p <= N; ++p) {
        ld lo = (ld)-y0;
        ld hi = (ld)N - y0 - p;
        for (const F &f : fs) {
            lo = max(lo, (ld)f.t - f.r - (ld)p * f.r / N);
            hi = min(hi, (ld)f.t + f.r - (ld)p * (N - f.r) / N);
        }
        ll kl = (ll)floorl(lo) + 1;
        ll kh = (ll)ceill(hi) - 1;
        kl = max(kl, (ll)-y0);
        kh = min(kh, (ll)N - y0 - p);
        for (ll k = kl; k <= kh; ++k) {
            if (!used.count({p, (int)k})) return {p, (int)k};
        }
    }

    return {-1, 0};
}

vector<C> filter_candidates(const vector<F> &fs, int p, int k, ld L) {
    vector<C> res;

    const vector<ld> eps_list = {3e-6L, 1e-5L, 1e-4L, 1e-3L};

    for (ld eps : eps_list) {
        res.clear();
        ld kk = 1.0L + (ld)p * (ld)p / ((ld)N * (ld)N);

        for (const F &f : fs) {
            ld rr = (ld)f.r * f.r;
            ld hlo = 0;
            if (L - eps > 0) hlo = (L - eps) * (L - eps) / 4;
            ld hhi = (L + eps) * (L + eps) / 4;

            if (hlo > rr + 1e-9L) continue;

            ld qlo = sqrtl(max(0.0L, kk * (rr - hhi)));
            ld qhi = sqrtl(max(0.0L, kk * (rr - hlo)));

            for (int sg = -1; sg <= 1; sg += 2) {
                ld a = (ld)N * ((ld)f.t - k - sg * qlo) / p;
                ld b = (ld)N * ((ld)f.t - k - sg * qhi) / p;
                if (a > b) swap(a, b);

                ll xlo = (ll)ceill(a) - 1;
                ll xhi = (ll)floorl(b) + 1;
                xlo = max(xlo, (ll)f.r);
                xhi = min(xhi, (ll)(N - f.r));

                for (ll x = xlo; x <= xhi; ++x) {
                    ld q = (ld)f.t - k - (ld)p * (ld)x / N;
                    ld v = rr - q * q / kk;
                    ld pred = v > 0 ? 2.0L * sqrtl(v) : 0;
                    if (fabsl(pred - L) <= 2 * eps + 1e-7L) {
                        res.push_back({f.r, f.t, (int)x});
                    }
                }
            }
        }

        sort(res.begin(), res.end(), [](const C &a, const C &b) {
            if (a.r != b.r) return a.r < b.r;
            if (a.t != b.t) return a.t < b.t;
            return a.x < b.x;
        });
        res.erase(unique(res.begin(), res.end(), [](const C &a, const C &b) {
            return a.r == b.r && a.t == b.t && a.x == b.x;
        }), res.end());

        if (!res.empty()) break;
    }

    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<int> ys;
    for (int y = 1; y < N; y += 199) ys.push_back(y);
    sort(ys.begin(), ys.end(), [](int a, int b) {
        int da = abs(a - N / 2);
        int db = abs(b - N / 2);
        if (da != db) return da < db;
        return a < b;
    });

    int y0 = -1;
    ld L0 = 0;
    for (int y : ys) {
        ld v;
        ask(0, y, N, y, v);
        if (v > 1e-3L) {
            y0 = y;
            L0 = v;
            break;
        }
    }

    if (y0 == -1) return 0;

    vector<F> fs = get_factors(y0, L0);
    if (fs.empty()) return 0;

    set<pair<int, int>> used;
    vector<C> cs;

    Line ln = choose_line(y0, fs, nullptr, used);

    while (true) {
        if (ln.p == -1) return 0;

        used.insert({ln.p, ln.k});
        ld v;
        ask(0, y0 + ln.k, N, y0 + ln.k + ln.p, v);

        vector<C> ncs = filter_candidates(fs, ln.p, ln.k, v);
        if (!ncs.empty()) cs = ncs;

        if (cs.size() == 1) {
            cout << "answer " << cs[0].x << ' ' << y0 + cs[0].t << ' '
                 << cs[0].r << '\n' << flush;
            return 0;
        }

        ln = choose_line(y0, fs, cs.empty() ? nullptr : &cs, used);
    }
}
