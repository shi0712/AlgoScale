#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static const ll INF = (ll)4e18;

struct Origin {
    int side; // 0 = early chain is left chain, 1 = early chain is right chain
    ll originFloor;
    vector<int> lx; // left chain distances from origin, nearest to farthest
    vector<ll> lP;  // suffix max of C+dist for left chain
    vector<int> ry; // right chain distances
    vector<ll> rQ;  // suffix max of C+dist for right chain
    // early chain info: length n, for a=0..n
    int n;
    vector<ll> m;          // start distance (0 for a=0)
    vector<ll> earlyReq;   // minimal T for early prefix validity
    vector<ll> earlyFloor; // floor of early point a-1 for a>=1
};

// scratch buffers for linear CSP
struct Scratch {
    vector<int> aarr; // -1 means None
    vector<ll> D, Qv;
    vector<int> b;
    vector<ll> C, Pv;
    void ensure(int q, int p) {
        if ((int)aarr.size() < q + 1) { aarr.assign(q + 1, -1); D.assign(q + 1, 0); Qv.assign(q + 1, 0); }
        if ((int)b.size() < p + 1) { b.assign(p + 1, 0); C.assign(p + 1, 0); Pv.assign(p + 1, 0); }
    }
};

// Check two-chain CSP from origin:
// left chain: xs[0..np-1], bounds Tprime - Ps[k]
// right chain: ys[0..nq-1], bounds Tprime - Qs[k]
// returns feasibility.
static bool cspCheck(const int* xs, const ll* Ps, int np,
                     const int* ys, const ll* Qs, int nq,
                     ll Tprime, Scratch& sc) {
    if (np > 0) {
        ll ul0 = Tprime - Ps[0];
        if (ul0 < 0) return false;
    }
    if (nq > 0) {
        ll ur0 = Tprime - Qs[0];
        if (ur0 < 0) return false;
    }
    if (np == 0 && nq == 0) return true;
    if (np == 0) return (Tprime - Qs[0]) >= 0;
    if (nq == 0) return (Tprime - Ps[0]) >= 0;

    sc.ensure(nq, np);
    int* aarr = sc.aarr.data();
    ll* D = sc.D.data();
    ll* Qv = sc.Qv.data();
    int* b = sc.b.data();
    ll* C = sc.C.data();
    ll* Pv = sc.Pv.data();

    aarr[0] = 0;
    D[0] = 0;
    Qv[0] = -(Tprime - Qs[0]);
    b[0] = 0;
    C[0] = 0;
    Pv[0] = -(Tprime - Ps[0]);

    int next_i = 1;
    int jb = 0;
    int ia = 0;
    bool dead = false;

    for (int j = 1; j <= nq; ++j) {
        // finalize b's with value < j
        while (next_i <= np && !dead) {
            int i = next_i;
            int found = -1;
            bool kill = false;
            ll thresh = -2LL * xs[i - 1];
            while (jb < j) {
                if (aarr[jb] >= 0 && aarr[jb] < i) {
                    if (Qv[jb] <= thresh) { found = jb; break; }
                    else ++jb;
                } else {
                    kill = true;
                    break;
                }
            }
            if (found >= 0) {
                b[i] = found;
                C[i] = 2LL * xs[i - 1] + D[found];
                if (i < np) {
                    ll uli = Tprime - Ps[i];
                    Pv[i] = C[i] - uli;
                }
                ++next_i;
            } else {
                if (kill) dead = true;
                break;
            }
        }
        // compute a[j]
        if (dead) {
            aarr[j] = -1;
            continue;
        }
        int lim = min(next_i, np);
        ll threshY = -2LL * ys[j - 1];
        while (ia < lim && Pv[ia] > threshY) ++ia;
        if (ia < lim) {
            aarr[j] = ia;
            D[j] = 2LL * ys[j - 1] + C[ia];
            if (j < nq) {
                ll urj = Tprime - Qs[j];
                Qv[j] = D[j] - urj;
            }
        } else {
            aarr[j] = -1;
            dead = true;
        }
    }
    bool ok = (aarr[nq] >= 0) || (next_i > np);
    return ok;
}

struct Solver {
    int n, r;
    ll startFloor;
    vector<ll> floors; // sorted record floors
    vector<ll> C;      // tails: max(A, |p-s|) for extremes
    ll maxC, MaxPC, MinPC;
    vector<Origin> origins;
    Scratch sc;

    Solver(int n_, int m, int s, const vector<pair<ll,ll>>& req) {
        n = n_; startFloor = s;
        // collapse per floor: max arrival
        vector<ll> best(n_, -1);
        for (auto &pr : req) {
            ll a = pr.first, f = pr.second;
            if (a > best[f]) best[f] = a;
        }
        vector<pair<ll,ll>> items; // (floor, A)
        for (int f = 0; f < n; ++f) if (best[f] >= 0) items.push_back({f, best[f]});
        sort(items.begin(), items.end(), [](const auto& x, const auto& y){
            if (x.second != y.second) return x.second > y.second;
            return x.first < y.first;
        });
        // build records
        map<ll,ll> rec; // floor -> A
        ll L0 = -1, R0 = -1;
        int i = 0, sz = (int)items.size();
        ll curL = 0, curR = 0;
        while (i < sz) {
            int j = i;
            ll av = items[i].second;
            ll lo = LLONG_MAX, hi = LLONG_MIN;
            while (j < sz && items[j].second == av) {
                lo = min(lo, items[j].first);
                hi = max(hi, items[j].first);
                ++j;
            }
            if (i == 0) {
                L0 = lo; R0 = hi;
                rec[lo] = av; rec[hi] = av;
                curL = lo; curR = hi;
            } else {
                if (lo < curL) { curL = lo; rec[lo] = av; }
                if (hi > curR) { curR = hi; rec[hi] = av; }
            }
            i = j;
        }
        vector<pair<ll,ll>> recs(rec.begin(), rec.end());
        r = (int)recs.size();
        floors.resize(r);
        C.resize(r);
        for (int k = 0; k < r; ++k) {
            floors[k] = recs[k].first;
            C[k] = recs[k].second;
        }
        C[0] = max(C[0], llabs(floors[0] - startFloor));
        C[r-1] = max(C[r-1], llabs(floors[r-1] - startFloor));
        maxC = 0;
        MaxPC = LLONG_MIN; MinPC = LLONG_MAX;
        for (int k = 0; k < r; ++k) {
            maxC = max(maxC, C[k]);
            MaxPC = max(MaxPC, floors[k] + C[k]);
            MinPC = min(MinPC, floors[k] - C[k]);
        }
        // origins
        auto findIdx = [&](ll f) {
            return (int)(lower_bound(floors.begin(), floors.end(), f) - floors.begin());
        };
        vector<pair<int,int>> oc; // cidx, side (0 left,1 right)
        if (L0 == R0) {
            int ci = findIdx(L0);
            oc.push_back({ci, 0});
            oc.push_back({ci, 1});
        } else {
            oc.push_back({findIdx(R0), 0}); // origin R0, early on left
            oc.push_back({findIdx(L0), 1}); // origin L0, early on right
        }
        for (auto &pr : oc) {
            int cidx = pr.first, side = pr.second;
            ll c = floors[cidx];
            Origin org;
            org.side = side;
            org.originFloor = c;
            // left chain: indices cidx-1 down to0
            for (int k = cidx - 1; k >= 0; --k) {
                org.lx.push_back((int)(c - floors[k]));
            }
            for (int k = cidx + 1; k < r; ++k) {
                org.ry.push_back((int)(floors[k] - c));
            }
            int p = (int)org.lx.size(), q = (int)org.ry.size();
            org.lP.resize(p);
            ll cur = LLONG_MIN / 4;
            for (int k = p - 1; k >= 0; --k) {
                int recIdx = cidx - 1 - k;
                cur = max(cur, C[recIdx] + (ll)org.lx[k]);
                org.lP[k] = cur;
            }
            org.rQ.resize(q);
            cur = LLONG_MIN / 4;
            for (int k = q - 1; k >= 0; --k) {
                int recIdx = cidx + 1 + k;
                cur = max(cur, C[recIdx] + (ll)org.ry[k]);
                org.rQ[k] = cur;
            }
            // early list
            int len = (side == 0 ? p : q);
            org.n = len;
            org.m.assign(len + 1, 0);
            org.earlyReq.assign(len + 1, 0);
            org.earlyFloor.assign(len + 1, 0);
            vector<ll> pref(len + 1, LLONG_MIN / 4);
            if (len > 0) pref[0] = LLONG_MIN / 4;
            for (int a = 1; a <= len; ++a) {
                int k = a - 1;
                int recIdx, dist;
                if (side == 0) { recIdx = cidx - 1 - k; dist = org.lx[k]; }
                else { recIdx = cidx + 1 + k; dist = org.ry[k]; }
                org.m[a] = dist;
                org.earlyFloor[a] = floors[recIdx];
                pref[a] = max(pref[a-1], C[recIdx] - (ll)dist);
            }
            org.earlyReq[0] = C[cidx];
            for (int a = 1; a <= len; ++a) {
                ll best = max(C[cidx], pref[a-1]);
                org.earlyReq[a] = org.m[a] + best;
            }
            origins.push_back(move(org));
        }
    }

    bool cspOrigin(const Origin& org, ll Tprime, int a) {
        if (org.side == 0) {
            // early prefix on left chain: left suffix a.., right full
            int np = (int)org.lx.size() - a;
            int nq = (int)org.ry.size();
            const int* xs = org.lx.data() + a;
            const ll* Ps = org.lP.data() + a;
            const int* ys = org.ry.data();
            const ll* Qs = org.rQ.data();
            return cspCheck(xs, Ps, np, ys, Qs, nq, Tprime, sc);
        } else {
            int np = (int)org.lx.size();
            int nq = (int)org.ry.size() - a;
            const int* xs = org.lx.data();
            const ll* Ps = org.lP.data();
            const int* ys = org.ry.data() + a;
            const ll* Qs = org.rQ.data() + a;
            return cspCheck(xs, Ps, np, ys, Qs, nq, Tprime, sc);
        }
    }

    // B&B over early prefix indices [l,r]
    bool findA(const Origin& org, ll T, vector<char>& valid, int l, int r) {
        if (l > r) return false;
        // necessary: T_cont(r) <= T - m[l]
        if (!cspOrigin(org, T - org.m[l], r)) return false;
        if (l == r) return valid[l];
        int mid = (l + r) >> 1;
        if (findA(org, T, valid, mid + 1, r)) return true;
        return findA(org, T, valid, l, mid);
    }

    bool checkOrigin(const Origin& org, ll T) {
        if (T < maxC) return false;
        ll Elo = MaxPC - T;
        ll Ehi = MinPC + T;
        int len = org.n;
        vector<char> valid(len + 1, 0);
        int l = -1, r = -1;
        for (int a = 0; a <= len; ++a) {
            ll e = (a == 0 ? org.originFloor : org.earlyFloor[a]);
            if (org.earlyReq[a] <= T && Elo <= e && e <= Ehi) {
                valid[a] = 1;
                if (l == -1) l = a;
                r = a;
            }
        }
        if (l == -1) return false;
        return findA(org, T, valid, l, r);
    }

    bool feas(ll T) {
        if (T < maxC) return false;
        for (auto &org : origins) {
            if (checkOrigin(org, T)) return true;
        }
        return false;
    }
};

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, m; long long st;
    if (!(cin >> n >> st >> m)) return 0;
    vector<pair<ll,ll>> req;
    req.reserve(m);
    ll maxA = 0;
    for (int i = 0; i < m; ++i) {
        ll a, f; cin >> a >> f;
        req.push_back({a, f});
        if (a > maxA) maxA = a;
    }
    if (m == 0) { cout << 0 << '\n'; return 0; }
    Solver sol(n, m, (int)st, req);
    ll lo = maxA, hi = maxA + 2LL * n + 5;
    while (!sol.feas(hi)) hi *= 2;
    while (lo < hi) {
        ll mid = lo + (hi - lo) / 2;
        if (sol.feas(mid)) hi = mid;
        else lo = mid + 1;
    }
    cout << lo << '\n';
    return 0;
}
