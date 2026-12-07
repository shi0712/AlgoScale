#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using ull = unsigned long long;
using i128 = __int128_t;
using u128 = __uint128_t;

static mt19937_64 rng(88172645463325252ULL);

ll ask(ll l, ll r) {
    cout << "? " << l << ' ' << r << '\n' << flush;
    ll q;
    if (!(cin >> q)) exit(0);
    if (q < 0) exit(0);
    return q;
}

ll tri(ll x) {
    return (ll)((i128)x * (x - 1) / 2);
}

ll triLen(ll q) {
    ll lo = 1, hi = 2000000000LL;
    while (lo <= hi) {
        ll mid = lo + (hi - lo) / 2;
        i128 v = (i128)mid * (mid - 1) / 2;
        if (v == q) return mid;
        if (v < q) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

ull mulMod(ull a, ull b, ull mod) {
    return (ull)((u128)a * b % mod);
}

ull powMod(ull a, ull e, ull mod) {
    ull r = 1;
    while (e) {
        if (e & 1) r = mulMod(r, a, mod);
        a = mulMod(a, a, mod);
        e >>= 1;
    }
    return r;
}

bool isPrime(ull n) {
    if (n < 2) return false;
    for (ull p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        if (n % p == 0) return n == p;
    }

    ull d = n - 1;
    int s = 0;
    while ((d & 1) == 0) {
        d >>= 1;
        ++s;
    }

    for (ull a : {2ULL, 325ULL, 9375ULL, 28178ULL, 450775ULL, 9780504ULL, 1795265022ULL}) {
        if (a % n == 0) continue;
        ull x = powMod(a, d, n);
        if (x == 1 || x == n - 1) continue;
        bool composite = true;
        for (int r = 1; r < s; ++r) {
            x = mulMod(x, x, n);
            if (x == n - 1) {
                composite = false;
                break;
            }
        }
        if (composite) return false;
    }
    return true;
}

ull pollard(ull n) {
    if (n % 2 == 0) return 2;
    if (n % 3 == 0) return 3;
    while (true) {
        ull c = rng() % (n - 1) + 1;
        ull x = rng() % (n - 2) + 2;
        ull y = x;
        ull d = 1;
        auto f = [&](ull v) -> ull {
            return (ull)(((u128)v * v + c) % n);
        };
        while (d == 1) {
            x = f(x);
            y = f(f(y));
            ull diff = x > y ? x - y : y - x;
            d = gcd(diff, n);
        }
        if (d != n) return d;
    }
}

void factorize(ull n, map<ull, int>& fac) {
    if (n == 1) return;
    if (isPrime(n)) {
        ++fac[n];
        return;
    }
    ull d = pollard(n);
    factorize(d, fac);
    factorize(n / d, fac);
}

bool tonelli(ull n, ull p, ull& answer) {
    if (n == 0) {
        answer = 0;
        return true;
    }
    if (powMod(n, (p - 1) / 2, p) != 1) return false;

    ull q = p - 1;
    int s = 0;
    while ((q & 1) == 0) {
        q >>= 1;
        ++s;
    }

    ull z = 2;
    while (powMod(z, (p - 1) / 2, p) != p - 1) ++z;

    ull m = s;
    ull c = powMod(z, q, p);
    ull t = powMod(n, q, p);
    ull r = powMod(n, (q + 1) / 2, p);

    while (t != 1) {
        ull tt = t;
        int i = 0;
        while (tt != 1) {
            tt = mulMod(tt, tt, p);
            ++i;
            if (i == (int)m) return false;
        }
        ull b = powMod(c, 1ULL << (m - i - 1), p);
        m = i;
        c = mulMod(b, b, p);
        t = mulMod(t, c, p);
        r = mulMod(r, b, p);
    }
    answer = r;
    return true;
}

ull isqrt(ull v) {
    ull r = (ull)sqrtl((long double)v);
    while ((u128)(r + 1) * (r + 1) <= v) ++r;
    while ((u128)r * r > v) --r;
    return r;
}

bool cornacchia(ull p, ull root, ll& x, ll& y) {
    ull a = p, b = root;
    while ((u128)b * b > p) {
        ull t = a % b;
        a = b;
        b = t;
    }
    ull rem = p - (ull)((u128)b * b);
    ull c = isqrt(rem);
    if ((u128)c * c != rem) return false;
    x = (ll)b;
    y = (ll)c;
    return true;
}

bool primeRep(ull p, ll& x, ll& y) {
    ull root;
    if (!tonelli(p - 1, p, root)) return false;
    if (cornacchia(p, root, x, y)) return true;
    if (root != 0 && cornacchia(p, p - root, x, y)) return true;
    return false;
}

struct Gaussian {
    ll x, y;
};

Gaussian mulG(Gaussian a, Gaussian b) {
    return {
        (ll)((i128)a.x * b.x - (i128)a.y * b.y),
        (ll)((i128)a.x * b.y + (i128)a.y * b.x)
    };
}

Gaussian powG(Gaussian a, int e) {
    Gaussian r{1, 0};
    while (e) {
        if (e & 1) r = mulG(r, a);
        a = mulG(a, a);
        e >>= 1;
    }
    return r;
}

vector<pair<ll, ll>> enumerateLengths(ll n, ll S) {
    ull N = (ull)((i128)8 * S + 2);
    map<ull, int> fac;
    factorize(N, fac);

    vector<Gaussian> reps{{1, 0}};

    for (auto [p, e] : fac) {
        vector<Gaussian> next;
        if (p == 2) {
            Gaussian f = powG({1, 1}, e);
            for (auto z : reps) next.push_back(mulG(z, f));
        } else if (p % 4 == 3) {
            if (e & 1) return {};
            ull v = 1;
            for (int i = 0; i < e / 2; ++i) v *= p;
            for (auto z : reps) next.push_back({z.x * (ll)v, z.y * (ll)v});
        } else {
            ll a, b;
            if (!primeRep(p, a, b)) return {};
            Gaussian pi{a, b};
            Gaussian pj{a, -b};
            vector<Gaussian> fs;
            for (int r = 0; r <= e; ++r) {
                fs.push_back(mulG(powG(pi, r), powG(pj, e - r)));
            }
            for (auto z : reps) {
                for (auto f : fs) next.push_back(mulG(z, f));
            }
        }
        sort(next.begin(), next.end(), [](const Gaussian& a, const Gaussian& b) {
            if (a.x != b.x) return a.x < b.x;
            return a.y < b.y;
        });
        next.erase(unique(next.begin(), next.end(), [](const Gaussian& a, const Gaussian& b) {
            return a.x == b.x && a.y == b.y;
        }), next.end());
        reps.swap(next);
    }

    set<pair<ll, ll>> result;
    for (auto z : reps) {
        for (int sx = -1; sx <= 1; sx += 2) {
            for (int sy = -1; sy <= 1; sy += 2) {
                ll x = sx * z.x;
                ll y = sy * z.y;
                vector<pair<ll, ll>> variants{{x, y}, {y, x}};
                for (auto [u, v] : variants) {
                    u = llabs(u);
                    v = llabs(v);
                    if (u <= 0 || v <= 0) continue;
                    if ((u & 1) == 0 || (v & 1) == 0) continue;
                    ll A = (u + 1) / 2;
                    ll B = (v + 1) / 2;
                    if (A < 2 || B < 1) continue;
                    if (A + B > n) continue;
                    if (tri(A) + tri(B) != S) continue;
                    result.insert({A, B});
                }
            }
        }
    }
    return vector<pair<ll, ll>>(result.begin(), result.end());
}

struct Interval {
    ll l, r;
};

struct Candidate {
    ll A, B;
    vector<Interval> possible;
};

void normalize(vector<Interval>& v) {
    sort(v.begin(), v.end(), [](const Interval& a, const Interval& b) {
        if (a.l != b.l) return a.l < b.l;
        return a.r < b.r;
    });
    vector<Interval> out;
    for (auto in : v) {
        if (out.empty() || in.l > out.back().r + 1) {
            out.push_back(in);
        } else {
            out.back().r = max(out.back().r, in.r);
        }
    }
    v.swap(out);
}

void updateCandidates(vector<Candidate>& cands, ll x, ll q, ll S) {
    for (auto& c : cands) {
        vector<Interval> out;
        ll ta = tri(c.A);
        for (auto in : c.possible) {
            if (q == 0) {
                ll l = max(in.l, x);
                if (l <= in.r) out.push_back({l, in.r});
            }
            if (q == S) {
                ll r = min(in.r, x - c.A - c.B + 1);
                if (in.l <= r) out.push_back({in.l, r});
            }

            ll y = triLen(q);
            if (y != -1 && y <= c.A) {
                ll pos = x - y + 1;
                if (pos >= in.l && pos <= in.r) out.push_back({pos, pos});
            }

            if (q >= ta) {
                ll t = triLen(q - ta);
                if (t != -1 && t <= c.B) {
                    ll pos = x - c.A - t + 1;
                    if (pos >= in.l && pos <= in.r) out.push_back({pos, pos});
                }
            }
        }
        normalize(out);
        c.possible.swap(out);
    }

    cands.erase(remove_if(cands.begin(), cands.end(), [](const Candidate& c) {
        return c.possible.empty();
    }), cands.end());
}

ll predict(ll i, ll A, ll B, ll x, ll S) {
    if (x < i) return 0;
    if (x < i + A) return tri(x - i + 1);
    if (x < i + A + B) return tri(A) + tri(x - i - A + 1);
    return S;
}

struct Hypothesis {
    ll i, A, B;
};

ll chooseQuery(const vector<Candidate>& cands, ll n, ll S) {
    ll bestLen = 1;
    const Candidate* best = nullptr;
    Interval bestInterval{0, 0};

    for (const auto& c : cands) {
        for (auto in : c.possible) {
            ll len = in.r - in.l + 1;
            if (len > bestLen) {
                bestLen = len;
                best = &c;
                bestInterval = in;
            }
        }
    }

    if (best != nullptr) {
        ll D = best->A + best->B - 1;
        ll x = (ll)(((i128)bestInterval.l + bestInterval.r + D) / 2);
        x = max(x, bestInterval.l + 1);
        x = min(x, bestInterval.r);
        return x;
    }

    vector<Hypothesis> hs;
    for (const auto& c : cands) {
        for (auto in : c.possible) {
            hs.push_back({in.l, c.A, c.B});
        }
    }

    if (hs.size() < 2) return 1;

    Hypothesis h0 = hs[0];
    for (size_t idx = 1; idx < hs.size(); ++idx) {
        Hypothesis h1 = hs[idx];
        vector<ll> xs;

        auto addAround = [&](ll v) {
            for (ll d = -1; d <= 1; ++d) {
                ll x = v + d;
                if (x >= 1 && x <= n) xs.push_back(x);
            }
        };

        for (auto h : {h0, h1}) {
            addAround(h.i);
            addAround(h.i + 1);
            addAround(h.i + h.A - 1);
            addAround(h.i + h.A);
            addAround(h.i + h.A + h.B - 2);
            addAround(h.i + h.A + h.B - 1);
            addAround(h.i + h.A + h.B);
        }
        xs.push_back(1);
        xs.push_back(n);
        sort(xs.begin(), xs.end());
        xs.erase(unique(xs.begin(), xs.end()), xs.end());

        vector<ll> all = xs;
        for (size_t k = 0; k + 1 < xs.size(); ++k) {
            all.push_back(xs[k] + (xs[k + 1] - xs[k]) / 2);
        }
        sort(all.begin(), all.end());
        all.erase(unique(all.begin(), all.end()), all.end());

        for (ll x : all) {
            if (predict(h0.i, h0.A, h0.B, x, S) != predict(h1.i, h1.A, h1.B, x, S)) {
                return x;
            }
        }

        if (n <= 2000) {
            for (ll x = 1; x <= n; ++x) {
                if (predict(h0.i, h0.A, h0.B, x, S) != predict(h1.i, h1.A, h1.B, x, S)) {
                    return x;
                }
            }
        }
    }

    return min(n, h0.i + 1);
}

void fallback(ll n, ll S) {
    ll lo = 1, hi = n;
    while (lo < hi) {
        ll mid = lo + (hi - lo) / 2;
        ll q = ask(1, mid);
        if (q > 0) hi = mid;
        else lo = mid + 1;
    }
    ll i = lo - 1;

    lo = i + 2;
    hi = n;
    while (lo < hi) {
        ll mid = lo + (hi - lo) / 2;
        ll q = ask(1, mid);
        if (q == tri(mid - i + 1)) lo = mid + 1;
        else hi = mid;
    }
    ll j = lo;
    ll A = j - i;
    ll B = triLen(S - tri(A));
    if (B < 1) exit(0);
    ll k = j + B - 1;
    cout << "! " << i << ' ' << j << ' ' << k << '\n' << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ll n;
    if (!(cin >> n)) return 0;

    ll S = ask(1, n);
    vector<pair<ll, ll>> lengths = enumerateLengths(n, S);

    vector<Candidate> cands;
    for (auto [A, B] : lengths) {
        Candidate c;
        c.A = A;
        c.B = B;
        c.possible.push_back({1, n - A - B + 1});
        cands.push_back(c);
    }

    if (cands.empty()) {
        fallback(n, S);
        return 0;
    }

    while (true) {
        if (cands.size() == 1 && cands[0].possible.size() == 1 &&
            cands[0].possible[0].l == cands[0].possible[0].r) {
            ll i = cands[0].possible[0].l;
            ll A = cands[0].A;
            ll B = cands[0].B;
            cout << "! " << i << ' ' << i + A << ' ' << i + A + B - 1 << '\n' << flush;
            return 0;
        }

        ll x = chooseQuery(cands, n, S);
        ll q = ask(1, x);
        updateCandidates(cands, x, q, S);

        if (cands.empty()) {
            fallback(n, S);
            return 0;
        }
    }
}
