#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using u64 = unsigned long long;
using i128 = __int128_t;
using u128 = __uint128_t;

static ll N;

static ll T(ll x) { if (x < 1) return 0; return (ll)((i128)x * (x - 1) / 2); }

static ll isqrt_ll(i128 d) {
    if (d <= 0) return 0;
    long double ld = (long double)d;
    ll r = (ll)sqrtl(ld);
    if (r < 0) r = 0;
    while ((i128)(r + 1) * (r + 1) <= d) r++;
    while ((i128)r * r > d) r--;
    return r;
}

static ll invT(ll v) {
    if (v < 0) return -1;
    if (v == 0) return 1;
    i128 d = (i128)1 + (i128)8 * v;
    ll r = isqrt_ll(d);
    if ((i128)r * r != d) return -1;
    if (((1 + r) & 1) != 0) return -1;
    ll x = (1 + r) / 2;
    if (T(x) != v) return -1;
    return x;
}

/* ------------------ 64-bit factorization ------------------ */
static mt19937_64 rng(88172645463325252ULL);

static u64 mulmod(u64 a, u64 b, u64 m) { return (u64)((u128)a * b % m); }
static u64 powmod(u64 a, u64 e, u64 m) {
    u64 r = 1 % m;
    while (e) {
        if (e & 1) r = mulmod(r, a, m);
        a = mulmod(a, a, m);
        e >>= 1;
    }
    return r;
}
static bool isPrime(u64 n) {
    if (n < 2) return false;
    for (u64 p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        if (n % p == 0) return n == p;
    }
    u64 d = n - 1; int s = 0;
    while ((d & 1) == 0) { d >>= 1; s++; }
    for (u64 a : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        if (a % n == 0) continue;
        u64 x = powmod(a % n, d, n);
        if (x == 1 || x == n - 1) continue;
        bool ok = false;
        for (int r = 1; r < s; r++) {
            x = mulmod(x, x, n);
            if (x == n - 1) { ok = true; break; }
        }
        if (!ok) return false;
    }
    return true;
}
static u64 gcd_u64(u64 a, u64 b) { while (b) { u64 t = a % b; a = b; b = t; } return a; }
static u64 pollard(u64 n) {
    if (n % 2 == 0) return 2;
    if (n % 3 == 0) return 3;
    for (u64 p : {5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        if (n % p == 0) return p;
    }
    while (true) {
        u64 c = rng() % (n - 1) + 1;
        u64 y = rng() % (n - 1) + 1;
        const u64 m = 128;
        u64 g = 1, r = 1, q = 1, x = 0, ys = 0;
        auto f = [&](u64 v) { return (u64)(((u128)v * v + c) % n); };
        while (g == 1) {
            x = y;
            for (u64 i = 0; i < r; i++) y = f(y);
            for (u64 k = 0; k < r && g == 1; k += m) {
                ys = y;
                u64 lim = min(m, r - k);
                for (u64 i = 0; i < lim; i++) {
                    y = f(y);
                    u64 diff = x > y ? x - y : y - x;
                    q = mulmod(q, diff, n);
                }
                g = gcd_u64(q, n);
            }
            if (r > (1ULL << 60)) { g = n; break; }
            r <<= 1;
        }
        if (g == n) {
            g = 1;
            while (g == 1) {
                ys = f(ys);
                u64 diff = x > ys ? x - ys : ys - x;
                g = gcd_u64(diff, n);
            }
        }
        if (g > 1 && g < n) return g;
    }
}
static void factorize(u64 n, vector<u64>& out) {
    if (n == 1) return;
    if (isPrime(n)) { out.push_back(n); return; }
    u64 d = pollard(n);
    factorize(d, out);
    factorize(n / d, out);
}

struct G { ll re, im; };
static G gmul(const G& a, const G& b) {
    i128 re = (i128)a.re * b.re - (i128)a.im * b.im;
    i128 im = (i128)a.re * b.im + (i128)a.im * b.re;
    return G{(ll)re, (ll)im};
}
static G gpow(G a, int e) {
    G r{1, 0};
    while (e) { if (e & 1) r = gmul(r, a); a = gmul(a, a); e >>= 1; }
    return r;
}
static pair<ll,ll> gauss_rep_prime(u64 p) {
    // p prime, p % 4 == 1. Find u^2+v^2 = p.
    u64 z = 2;
    while (powmod(z, (p - 1) / 2, p) != p - 1) z++;
    u64 r = powmod(z, (p - 1) / 4, p); // r^2 = -1 mod p
    u64 a = p, b = r;
    while ((u128)b * b > p) { u64 t = a % b; a = b; b = t; }
    u64 c2 = p - b * b;
    u64 c = (u64)isqrt_ll((i128)c2);
    while ((u128)c * c < c2) c++;
    while ((u128)c * c > c2) c--;
    return {(ll)b, (ll)c};
}

// Given S (total inversions), enumerate all unordered pairs (p,q), p,q>=2, p+q<=n,
// with T(p)+T(q)=S.  Returns list of oriented pairs (a,b).
static vector<pair<ll,ll>> enumerate_pairs(ll S) {
    vector<pair<ll,ll>> oriented;
    u64 M = (u64)(4 * (i128)S + 1); // M = 4S+1, M = a^2+b^2
    vector<u64> fac;
    factorize(M, fac);
    sort(fac.begin(), fac.end());
    map<u64,int> mp;
    for (u64 p : fac) mp[p]++;
    u64 base = 1;
    vector<pair<u64,int>> ones;
    for (auto& [p, e] : mp) {
        if (p == 2) { base *= (u64)1 << (e / 2); }
        else if (p % 4 == 3) {
            for (int i = 0; i < e / 2; i++) base *= p;
        } else {
            ones.push_back({p, e});
        }
    }
    vector<G> gs;
    gs.push_back(G{(ll)base, 0});
    for (auto& [p, e] : ones) {
        auto uv = gauss_rep_prime(p);
        G pi{uv.first, uv.second};
        G conj{uv.first, -uv.second};
        vector<G> opts;
        for (int k = 0; k <= e; k++) {
            G A = gpow(pi, k);
            G B = gpow(conj, e - k);
            opts.push_back(gmul(A, B));
        }
        vector<G> ng;
        ng.reserve(gs.size() * opts.size());
        for (auto& g : gs) for (auto& o : opts) ng.push_back(gmul(g, o));
        gs.swap(ng);
    }
    set<pair<ll,ll>> unord;
    for (auto& g : gs) {
        ll x = llabs(g.re + g.im);
        ll y = llabs(g.re - g.im);
        if (x <= 0 || y <= 0) continue;
        if ((x & 1) == 0 || (y & 1) == 0) continue;
        if ((i128)x * x + (i128)y * y != (i128)2 * M) continue;
        ll p = (x + 1) / 2, q = (y + 1) / 2;
        if (p < 2 || q < 2) continue;
        if ((i128)p + q > N) continue;
        if (p > q) swap(p, q);
        unord.insert({p, q});
    }
    for (auto& pr : unord) {
        ll a = pr.first, b = pr.second;
        oriented.push_back({a, b});
        if (a != b) oriented.push_back({b, a});
    }
    return oriented;
}

/* ------------------ interaction ------------------ */
struct Ask { ll l, r, ans; };
static vector<Ask> asks;

static ll ask(ll l, ll r) {
    printf("? %lld %lld\n", l, r);
    fflush(stdout);
    ll ans;
    if (scanf("%lld", &ans) != 1) exit(0);
    if (ans < 0) exit(0);
    asks.push_back({l, r, ans});
    return ans;
}

struct Tri { ll i, p, q; };
static ll getJ(const Tri& t) { return t.i + t.p; }
static ll getK(const Tri& t) { return t.i + t.p + t.q - 1; }

static ll F(const Tri& t, ll l, ll r) {
    ll j = getJ(t), k = getK(t);
    ll a = 0, b = 0;
    ll al = max(l, t.i), ar = min(r, j - 1);
    if (ar >= al) a = ar - al + 1;
    ll bl = max(l, j), br = min(r, k);
    if (br >= bl) b = br - bl + 1;
    return T(a) + T(b);
}

static bool validTri(const Tri& t) {
    if (t.i < 1) return false;
    if (t.p < 2 || t.q < 2) return false;
    if (getK(t) > N) return false;
    return true;
}
static bool matchesKnown(const Tri& t) {
    for (const auto& q : asks) if (F(t, q.l, q.r) != q.ans) return false;
    return true;
}

static void output(const Tri& t) {
    printf("! %lld %lld %lld\n", t.i, getJ(t), getK(t));
    fflush(stdout);
}

static Tri fallbackTri(ll S) {
    // smallest r with P(r) > 0  =>  r = i+1
    ll lo = 1, hi = N;
    while (lo < hi) {
        ll mid = lo + (hi - lo) / 2;
        ll ans = ask(1, mid);
        if (ans > 0) hi = mid; else lo = mid + 1;
    }
    ll i = lo - 1;
    if (i < 1) i = 1;
    // largest r with P(r) == T(r-i+1)  =>  r = j-1
    ll l2 = i, r2 = N - 1;
    if (r2 < l2) r2 = l2;
    while (l2 < r2) {
        ll mid = l2 + (r2 - l2 + 1) / 2;
        ll ans = ask(1, mid);
        if (ans == T(mid - i + 1)) l2 = mid; else r2 = mid - 1;
    }
    ll j = l2 + 1;
    ll p = j - i;
    if (p < 2) p = 2;
    ll q = invT(S - T(p));
    if (q < 2) q = 2;
    return Tri{i, p, q};
}

int main() {
    if (scanf("%lld", &N) != 1) return 0;
    if (N == 4) { output(Tri{1, 2, 2}); return 0; } // i=1,j=3,k=4

    ll S = ask(1, N);

    vector<pair<ll,ll>> O;
    try { O = enumerate_pairs(S); } catch (...) { O.clear(); }
    bool useO = !O.empty();

    ll lo = 1, hik = N;   // invariant: i >= lo, k <= hik
    ll m = -1, v = 0;

    auto totalCount = [&]() -> i128 {
        i128 tot = 0;
        for (auto& pr : O) {
            ll len = pr.first + pr.second;
            ll hi_i = hik - len + 1;
            if (hi_i >= lo) tot += (i128)(hi_i - lo + 1);
            if (tot > (i128)4000000000000000000LL) return tot;
        }
        return tot;
    };

    while (true) {
        if (useO) {
            i128 cnt = totalCount();
            if (cnt == 0) { useO = false; O.clear(); }
            else if (cnt == 1) {
                for (auto& pr : O) {
                    ll len = pr.first + pr.second;
                    ll hi_i = hik - len + 1;
                    if (hi_i >= lo) {
                        Tri t{lo, pr.first, pr.second};
                        if (validTri(t) && matchesKnown(t)) { output(t); return 0; }
                    }
                }
                useO = false; O.clear();
            }
        }
        // choose cut m
        ll bestm;
        if (useO) {
            // balance cnt0(m) = sum max(0, hik-len+2-m) and cntS(m) = sum max(0, m-len+2-lo)
            auto cnt0 = [&](ll mm) -> i128 {
                i128 t = 0;
                for (auto& pr : O) {
                    ll len = pr.first + pr.second;
                    ll val = hik - len + 2 - mm;
                    if (val > 0) { t += val; if (t > (i128)4000000000000000000LL) break; }
                }
                return t;
            };
            auto cntS = [&](ll mm) -> i128 {
                i128 t = 0;
                for (auto& pr : O) {
                    ll len = pr.first + pr.second;
                    ll val = mm - len + 2 - lo;
                    if (val > 0) { t += val; if (t > (i128)4000000000000000000LL) break; }
                }
                return t;
            };
            ll L = lo + 1, R = hik - 1;
            if (L > R) { // shouldn't happen
                useO = false; O.clear(); bestm = (lo + hik) / 2;
            } else {
                auto balanced = [&]() -> ll {
                    ll a2 = L, b2 = R;
                    while (a2 < b2) {
                        ll mid = a2 + (b2 - a2) / 2;
                        if (cntS(mid) < cnt0(mid)) a2 = mid + 1; else b2 = mid;
                    }
                    ll r = a2;
                    if (r > L) {
                        if (max(cnt0(r - 1), cntS(r - 1)) < max(cnt0(r), cntS(r))) r--;
                    }
                    return r;
                };
                ll minlen = LLONG_MAX;
                for (auto& pr : O) minlen = min(minlen, pr.first + pr.second);
                ll W = hik - lo + 1;
                double ratio = (double)W / (double)max<ll>(1, minlen);
                ll bm = balanced();
                if (ratio > 8.0) {
                    // deep search: plain balanced cut (keeps worst case logarithmic)
                    bestm = bm;
                } else {
                    // minimizer interval [mL,mR] of cnt0+cntS maximizes interior candidates
                    auto sumf = [&](ll mm) -> i128 { return cnt0(mm) + cntS(mm); };
                    ll a3 = L, b3 = R;
                    while (a3 < b3) {
                        ll mid = a3 + (b3 - a3) / 2;
                        if (sumf(mid) <= sumf(mid + 1)) b3 = mid; else a3 = mid + 1;
                    }
                    i128 minv = sumf(a3);
                    ll mL, mR;
                    {
                        ll x = L, y = a3;
                        while (x < y) {
                            ll mid = x + (y - x) / 2;
                            if (sumf(mid) <= minv) y = mid; else x = mid + 1;
                        }
                        mL = x;
                    }
                    {
                        ll x = a3, y = R;
                        while (x < y) {
                            ll mid = x + (y - x + 1) / 2;
                            if (sumf(mid) <= minv) x = mid; else y = mid - 1;
                        }
                        mR = x;
                    }
                    if (minv == 0) {
                        // every candidate is interior here: favor larger cut (block B)
                        bestm = mR;
                    } else {
                        double tol = (W < 256 ? 0.35 : 0.7);
                        ll baseW = max(hik - bm + 1, bm - lo + 1);
                        double Kd = max((double)minlen, (double)baseW * pow(2.0, tol));
                        ll K = (ll)ceil(Kd);
                        if (K > (ll)1e18) K = (ll)1e18;
                        ll loM = hik - K + 1, hiM = lo + K - 1;
                        ll cand = min(mR, hiM);
                        if (cand >= mL && cand >= loM) bestm = cand;
                        else bestm = bm;
                    }
                }
                if (bestm <= lo) bestm = lo + 1;
                if (bestm >= hik) bestm = hik - 1;
            }
        } else {
            bestm = (lo + hik) / 2;
            if (bestm <= lo) bestm = lo + 1;
            if (bestm >= hik) bestm = hik - 1;
        }
        ll ans = ask(1, bestm);
        if (ans == 0) { lo = bestm; continue; }
        if (ans == S) { hik = bestm; continue; }
        m = bestm; v = ans;
        break;
    }

    vector<Tri> cands;

    // Candidates using enumerated (p,q) pairs
    if (useO) {
        ll aa = invT(v);
        for (auto& pr : O) {
            ll a = pr.first, b = pr.second;
            ll len = a + b;
            // Case A: m in block A
            if (aa >= 1 && aa <= a) {
                ll ii = m - aa + 1;
                if (ii >= lo && ii >= 1 && ii + len - 1 <= hik) {
                    Tri t{ii, a, b};
                    if (validTri(t) && matchesKnown(t)) cands.push_back(t);
                }
            }
            // Case B: m in block B
            ll rem = v - T(a);
            if (rem >= 0) {
                ll bb = (rem == 0 ? 1 : invT(rem));
                if (bb >= 1 && bb <= b) {
                    ll ii = m - a - bb + 1;
                    if (ii >= lo && ii >= 1 && ii + a <= m && ii + len - 1 <= hik) {
                        Tri t{ii, a, b};
                        if (validTri(t) && matchesKnown(t)) cands.push_back(t);
                    }
                }
            }
        }
        // dedupe
        sort(cands.begin(), cands.end(), [](const Tri& A, const Tri& B) {
            if (A.i != B.i) return A.i < B.i;
            if (A.p != B.p) return A.p < B.p;
            return A.q < B.q;
        });
        cands.erase(unique(cands.begin(), cands.end(), [](const Tri& A, const Tri& B) {
            return A.i == B.i && A.p == B.p && A.q == B.q;
        }), cands.end());
        if (cands.size() == 1) {
            output(cands[0]);
            return 0;
        }
    }

    ll w = ask(m, N);

    // re-filter earlier candidates against the new observation
    if (!cands.empty()) {
        vector<Tri> nc;
        for (auto& t : cands) if (F(t, m, N) == w) nc.push_back(t);
        cands.swap(nc);
        if (cands.size() == 1) {
            output(cands[0]);
            return 0;
        }
    }

    // Hypothesis A (independent of factorization)
    {
        ll a = invT(v);
        if (a >= 2) {
            ll num = 2 * (S - w);
            if (num > 0 && num % (a - 1) == 0) {
                ll t2 = num / (a - 1);
                if (((i128)t2 + a) % 2 == 0) {
                    ll p = (ll)(((i128)t2 + a) / 2);
                    if (p >= a && p >= 2) {
                        ll rem = S - T(p);
                        if (rem >= 0) {
                            ll q = invT(rem);
                            if (q >= 2) {
                                ll ii = m - a + 1;
                                Tri t{ii, p, q};
                                if (validTri(t) && matchesKnown(t)) cands.push_back(t);
                            }
                        }
                    }
                }
            }
        }
    }
    // Hypothesis B (independent of factorization)
    {
        ll b = invT(w);
        if (b >= 2) {
            ll num = 2 * (S - v);
            if (num > 0 && num % (b - 1) == 0) {
                ll t2 = num / (b - 1);
                if (((i128)t2 + b) % 2 == 0) {
                    ll q = (ll)(((i128)t2 + b) / 2);
                    if (q >= b) {
                        ll rem = S - T(q);
                        if (rem >= 0) {
                            ll p = invT(rem);
                            if (p >= 2) {
                                ll c = q - b;
                                ll j = m - c;
                                ll i = j - p;
                                Tri t{i, p, q};
                                if (validTri(t) && matchesKnown(t)) cands.push_back(t);
                            }
                        }
                    }
                }
            }
        }
    }

    sort(cands.begin(), cands.end(), [](const Tri& A, const Tri& B) {
        if (A.i != B.i) return A.i < B.i;
        if (A.p != B.p) return A.p < B.p;
        return A.q < B.q;
    });
    cands.erase(unique(cands.begin(), cands.end(), [](const Tri& A, const Tri& B) {
        return A.i == B.i && A.p == B.p && A.q == B.q;
    }), cands.end());

    if (cands.empty()) {
        Tri t = fallbackTri(S);
        output(t);
        return 0;
    }

    while (cands.size() > 1) {
        // Build candidate queries of form [1,r] and [l,N] using breakpoints.
        vector<ll> bps;
        for (auto& t : cands) {
            ll j = getJ(t), k = getK(t);
            for (ll d = -1; d <= 1; d++) {
                for (ll x : {t.i + d, j + d, k + d}) {
                    if (x >= 1 && x <= N) bps.push_back(x);
                }
            }
        }
        sort(bps.begin(), bps.end());
        bps.erase(unique(bps.begin(), bps.end()), bps.end());
        vector<ll> pts;
        for (size_t z = 0; z < bps.size(); z++) {
            pts.push_back(bps[z]);
            if (z + 1 < bps.size() && bps[z + 1] - bps[z] > 1)
                pts.push_back((bps[z] + bps[z + 1]) / 2);
        }
        vector<ll> fullpts = pts;
        fullpts.push_back(1);
        fullpts.push_back(N);
        pts = fullpts;
        if (pts.size() > 400) {
            vector<ll> samp;
            size_t step = pts.size() / 400 + 1;
            for (size_t z = 0; z < pts.size(); z += step) samp.push_back(pts[z]);
            pts.swap(samp);
        }
        ll bestL = 1, bestR = 1;
        double bestScore = 1e30;
        int bestMaxBucket = INT_MAX;
        auto eval = [&](ll l, ll r) {
            map<ll,int> bk;
            for (auto& t : cands) bk[F(t, l, r)]++;
            int mx = 0;
            for (auto& kv : bk) mx = max(mx, kv.second);
            double score = (double)mx;
            if (score < bestScore - 1e-9 || (fabs(score - bestScore) <= 1e-9 && mx < bestMaxBucket)) {
                bestScore = score; bestMaxBucket = mx; bestL = l; bestR = r;
            }
        };
        auto evalSet = [&](const vector<ll>& use) {
            for (ll r : use) if (r >= 1 && r <= N) eval(1, r);
            for (ll l : use) if (l >= 1 && l <= N) eval(l, N);
        };
        evalSet(pts);
        if (bestMaxBucket >= (int)cands.size() && pts.size() != fullpts.size()) {
            bestScore = 1e30; bestMaxBucket = INT_MAX;
            evalSet(fullpts);
        }
        ll ans = ask(bestL, bestR);
        vector<Tri> nc;
        for (auto& t : cands) if (F(t, bestL, bestR) == ans) nc.push_back(t);
        if (nc.empty()) {
            Tri t = fallbackTri(S);
            output(t);
            return 0;
        }
        cands = nc;
    }

    output(cands[0]);
    return 0;
}
