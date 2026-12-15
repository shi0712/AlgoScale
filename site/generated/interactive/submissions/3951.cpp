#include <bits/stdc++.h>
using namespace std;
using ll = long long;

static ll N, M; // N odd, M = (N-1)/2

static inline ll modn(ll x) {
    x %= N;
    if (x < 0) x += N;
    return x;
}
static inline ll distc(ll x, ll y) {
    ll d = x - y;
    if (d < 0) d = -d;
    ll o = N - d;
    return d < o ? d : o;
}

struct Seg {
    ll l, r;
    ll A, B;
    int sa, sb;
};

struct Piece {
    ll l, r, g0, slope;
};

static inline ll posAt(ll A, int s, ll p) {
    return modn(A + (ll)s * p);
}

static void getPieces(const Seg& sg, ll t, vector<Piece>& out) {
    out.clear();
    if (sg.l > sg.r) return;
    ll crit[16];
    int ncrit = 0;
    crit[ncrit++] = sg.l;
    ll cs[3] = { t, modn(t + M), modn(t + M + 1) };
    if (sg.sa != 0) {
        for (int i = 0; i < 3; ++i) {
            ll p0 = modn((ll)sg.sa * modn(cs[i] - sg.A));
            if (p0 > sg.l && p0 <= sg.r) crit[ncrit++] = p0;
        }
    }
    if (sg.sb != 0) {
        for (int i = 0; i < 3; ++i) {
            ll p0 = modn((ll)sg.sb * modn(cs[i] - sg.B));
            if (p0 > sg.l && p0 <= sg.r) crit[ncrit++] = p0;
        }
    }
    sort(crit, crit + ncrit);
    ncrit = int(unique(crit, crit + ncrit) - crit);
    for (int i = 0; i < ncrit; ++i) {
        ll st = crit[i];
        ll en = (i + 1 < ncrit ? crit[i + 1] - 1 : sg.r);
        if (st > en) continue;
        ll ya = posAt(sg.A, sg.sa, st);
        ll yb = posAt(sg.B, sg.sb, st);
        ll g0 = distc(ya, t) + distc(yb, t);
        ll slope = 0;
        if (st < en) {
            ll ya2 = posAt(sg.A, sg.sa, st + 1);
            ll yb2 = posAt(sg.B, sg.sb, st + 1);
            slope = (distc(ya2, t) + distc(yb2, t)) - g0;
        }
        out.push_back({st, en, g0, slope});
    }
}

struct Stat {
    ll mx;
    ll ns;
    ll ss;
};

static Stat evalQuery(const vector<Seg>& segs, ll t) {
    vector<pair<ll,ll>> consts; // (value, total length)
    vector<array<ll,3>> progs;  // (start_value, signed_slope, length)
    vector<Piece> pieces;
    consts.reserve(segs.size() * 4);
    progs.reserve(segs.size() * 4);
    for (const Seg& sg : segs) {
        getPieces(sg, t, pieces);
        for (const Piece& pc : pieces) {
            if (pc.slope == 0) {
                consts.push_back({pc.g0, pc.r - pc.l + 1});
            } else {
                progs.push_back({pc.g0, pc.slope, pc.r - pc.l + 1});
            }
        }
    }
    sort(consts.begin(), consts.end());
    vector<pair<ll,ll>> cm;
    cm.reserve(consts.size());
    for (auto& pr : consts) {
        if (!cm.empty() && cm.back().first == pr.first) cm.back().second += pr.second;
        else cm.push_back(pr);
    }

    auto progCountAt = [&](ll w) -> ll {
        ll c = 0;
        for (auto& pr : progs) {
            ll num = w - pr[0];
            ll sl = pr[1];
            if (num % sl == 0) {
                ll k = num / sl;
                if (k >= 0 && k < pr[2]) ++c;
            }
        }
        return c;
    };

    vector<ll> cand;
    cand.reserve(cm.size() + 2 * progs.size());
    for (auto& pr : cm) cand.push_back(pr.first);
    for (auto& pr : progs) {
        cand.push_back(pr[0]);
        cand.push_back(pr[0] + pr[1] * (pr[2] - 1));
    }
    sort(cand.begin(), cand.end());
    cand.erase(unique(cand.begin(), cand.end()), cand.end());

    ll mx = 0;
    for (ll w : cand) {
        ll b = 0;
        auto it = lower_bound(cm.begin(), cm.end(), make_pair(w, -(1LL<<62)));
        if (it != cm.end() && it->first == w) b = it->second;
        ll tot = b + progCountAt(w);
        if (tot > mx) mx = tot;
    }

    ll ss = 0;
    ll singleton = 0;
    ll cmP1 = 0;
    for (auto& pr : cm) {
        ll b = pr.second;
        ll p = progCountAt(pr.first);
        ss += b * b + 2 * b * p;
        if (p == 1) ++cmP1;
        if (b == 1 && p == 0) ++singleton;
    }

    // sum over w of (number of progressions covering w)^2
    vector<pair<ll,int>> ev[2];
    ev[0].reserve(progs.size() * 2 + 4);
    ev[1].reserve(progs.size() * 2 + 4);
    for (auto& pr : progs) {
        ll g0 = pr[0], sl = pr[1], len = pr[2];
        ll other = g0 + sl * (len - 1);
        ll lo = min(g0, other), hi = max(g0, other);
        int d = sl > 0 ? (int)sl : (int)(-sl);
        if (d == 1) {
            for (int par = 0; par < 2; ++par) {
                ll first = ((lo & 1LL) == par) ? lo : lo + 1;
                if (first > hi) continue;
                ll last = ((hi & 1LL) == par) ? hi : hi - 1;
                ll j0 = (first - par) / 2;
                ll j1 = (last - par) / 2;
                ev[par].push_back({j0, +1});
                ev[par].push_back({j1 + 1, -1});
            }
        } else { // d == 2
            int par = (int)(lo & 1LL);
            ll j0 = (lo - par) / 2;
            ll j1 = (hi - par) / 2;
            ev[par].push_back({j0, +1});
            ev[par].push_back({j1 + 1, -1});
        }
    }
    ll sweepP1 = 0;
    for (int par = 0; par < 2; ++par) {
        auto& e = ev[par];
        if (e.empty()) continue;
        sort(e.begin(), e.end());
        ll cur = 0;
        ll prevX = e[0].first;
        size_t i = 0;
        while (i < e.size()) {
            ll x = e[i].first;
            if (cur > 0) {
                ll len = x - prevX;
                ss += cur * cur * len;
                if (cur == 1) sweepP1 += len;
            }
            while (i < e.size() && e[i].first == x) {
                cur += e[i].second;
                ++i;
            }
            prevX = x;
        }
    }
    singleton += sweepP1 - cmP1;
    ll C = 0;
    for (const Seg& s2 : segs) C += s2.r - s2.l + 1;
    ll ns = C - singleton;
    return {mx, ns, ss};
}

static vector<Seg> initialSegments(ll v) {
    vector<Seg> segs;
    // one transmitter at point 0
    if (1 <= v && v <= M) {
        segs.push_back({0, 0, 0, modn(v), 0, 0});
        segs.push_back({0, 0, 0, modn(-v), 0, 0});
    }
    // distances p and q = v-p, both positive, p < q, four sign choices
    ll L = max(1LL, v - M);
    ll R = min(M, (v - 1) / 2);
    if (L <= R) {
        for (int s1 = 1; s1 >= -1; s1 -= 2) {
            for (int s2 = 1; s2 >= -1; s2 -= 2) {
                ll B = modn((ll)s2 * v);
                // a = s1*p, b = s2*(v-p) = s2*v - s2*p
                segs.push_back({L, R, 0, B, s1, -s2});
            }
        }
    }
    // p == q
    if ((v & 1LL) == 0) {
        ll p = v / 2;
        if (1 <= p && p <= M) {
            segs.push_back({p, p, 0, 0, 1, -1});
        }
    }
    return segs;
}

static ll countCands(const vector<Seg>& segs) {
    ll c = 0;
    for (const Seg& s : segs) c += s.r - s.l + 1;
    return c;
}

static vector<Seg> filterSegs(const vector<Seg>& segs, ll t, ll w) {
    vector<Seg> out;
    vector<Piece> pieces;
    for (const Seg& sg : segs) {
        getPieces(sg, t, pieces);
        for (const Piece& pc : pieces) {
            if (pc.slope == 0) {
                if (pc.g0 == w) out.push_back({pc.l, pc.r, sg.A, sg.B, sg.sa, sg.sb});
            } else {
                ll num = w - pc.g0;
                if (num % pc.slope == 0) {
                    ll p = pc.l + num / pc.slope;
                    if (pc.l <= p && p <= pc.r)
                        out.push_back({p, p, sg.A, sg.B, sg.sa, sg.sb});
                }
            }
        }
    }
    return out;
}

static vector<ll> genCand(const vector<Seg>& segs) {
    vector<ll> res;
    auto add = [&](ll x) { res.push_back(modn(x)); };
    add(0); add(1); add(M); add(M + 1); add(N - 1);
    add(N / 2); add(N / 4); add(N - N / 4);
    size_t lim = segs.size();
    if (lim > 400) lim = 400;
    for (size_t idx = 0; idx < lim; ++idx) {
        const Seg& sg = segs[idx];
        ll pv[4] = {sg.l, sg.r, (sg.l + sg.r) / 2, (sg.l + sg.r + 1) / 2};
        for (int k = 0; k < 4; ++k) {
            ll p = pv[k];
            ll ya = posAt(sg.A, sg.sa, p);
            ll yb = posAt(sg.B, sg.sb, p);
            ll ys[2] = {ya, yb};
            for (int j = 0; j < 2; ++j) {
                ll y = ys[j];
                add(y - 1); add(y); add(y + 1);
                add(y + M); add(y + M + 1);
            }
            add((ya + yb) / 2);
        }
        if (sg.r - sg.l <= 8) {
            for (ll p = sg.l; p <= sg.r; ++p) {
                ll ya = posAt(sg.A, sg.sa, p);
                ll yb = posAt(sg.B, sg.sb, p);
                ll ys[2] = {ya, yb};
                for (int j = 0; j < 2; ++j) {
                    ll y = ys[j];
                    add(y - 1); add(y); add(y + 1);
                    add(y + M); add(y + M + 1);
                }
                add((ya + yb) / 2);
            }
        }
    }
    sort(res.begin(), res.end());
    res.erase(unique(res.begin(), res.end()), res.end());
    return res;
}

static ll chooseT(const vector<Seg>& segs) {
    ll C = countCands(segs);
    vector<ll> cand = genCand(segs);
    ll best = -1;
    ll bestMx = LLONG_MAX, bestNs = LLONG_MAX, bestSs = LLONG_MAX;
    for (ll t : cand) {
        Stat st = evalQuery(segs, t);
        if (st.mx >= C) continue;
        if (st.mx < bestMx ||
            (st.mx == bestMx && (st.ns < bestNs ||
             (st.ns == bestNs && st.ss < bestSs)))) {
            bestMx = st.mx;
            bestNs = st.ns;
            bestSs = st.ss;
            best = t;
        }
    }
    if (best == -1) {
        // Safety fallback: search a small deterministic window / random points.
        for (ll t = 0; t < min(N, 200000LL); ++t) {
            Stat st = evalQuery(segs, t);
            if (st.mx < C) { best = t; break; }
        }
    }
    if (best == -1) {
        uint64_t seed = 88172645463325252ULL;
        for (int it = 0; it < 20000; ++it) {
            seed ^= seed << 7; seed ^= seed >> 9;
            ll t = (ll)(seed % (uint64_t)N);
            Stat st = evalQuery(segs, t);
            if (st.mx < C) { best = t; break; }
        }
    }
    return best;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;
    M = (N - 1) / 2;

    cout << "? " << 1 << '\n' << flush;
    ll v;
    if (!(cin >> v)) return 0;

    vector<Seg> segs = initialSegments(v);
    if (segs.empty()) return 0; // should never happen for valid input

    while (true) {
        ll C = countCands(segs);
        if (C <= 1) break;
        ll t = chooseT(segs);
        if (t < 0) break; // cannot happen
        cout << "? " << (t + 1) << '\n' << flush;
        ll w;
        if (!(cin >> w)) return 0;
        segs = filterSegs(segs, t, w);
        if (segs.empty()) break; // cannot happen
    }

    // Extract the unique candidate
    ll a = 0, b = 0;
    bool found = false;
    for (const Seg& sg : segs) {
        if (sg.l <= sg.r) {
            ll p = sg.l;
            a = posAt(sg.A, sg.sa, p);
            b = posAt(sg.B, sg.sb, p);
            found = true;
            break;
        }
    }
    if (!found) return 0;
    cout << "! " << (a + 1) << ' ' << (b + 1) << '\n' << flush;
    return 0;
}
