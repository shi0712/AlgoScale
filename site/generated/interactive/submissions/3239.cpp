#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static constexpr ll MOD = 1000000007LL;

struct Point {
    ll x, y;
};

struct Query {
    ll p = 0, q = 1;
};

struct Plan {
    bool ok = false;
    Query first, last;
};

static inline ll norm(ll x) {
    x %= MOD;
    if (x < 0) x += MOD;
    return x;
}

static ll modPow(ll a, ll e) {
    ll r = 1;
    while (e) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

static inline ll invMod(ll a) {
    return modPow(norm(a), MOD - 2);
}

static ll parseMod(const string& s) {
    ll r = 0;
    for (char c : s) {
        if (c >= '0' && c <= '9') {
            r = (r * 10 + (c - '0')) % MOD;
        }
    }
    return r;
}

static ll ask(ll p, ll q) {
    cout << "? " << p << ' ' << q << '\n' << flush;
    string a, b;
    if (!(cin >> a >> b)) exit(0);
    if (a == "-1" || b == "-1") exit(0);
    ll r = parseMod(a);
    ll s = parseMod(b);
    return r * invMod(s) % MOD;
}

// Ratio beta/alpha = u/v on interval [x, x+d].
static optional<Query> makeQuery(ll u, ll v, ll x, ll d) {
    if (u <= 0 || v <= 0) return nullopt;
    ll g = gcd(u, v);
    u /= g;
    v /= g;
    ll sum = u + v;
    ll g2 = gcd(sum, d);
    ll q = sum / g2;
    if (q > 1000) return nullopt;
    ll p = (v * x + u * (x + d)) / g2;
    return Query{p, q};
}

static vector<int> xs;
static vector<int> d;

// Tries to represent weights w[l..r] using one query in every interval
// from l to r-1.  Thus a successful plan costs r-l queries.
static Plan findPlan(int blockA, int l, int r, const vector<ll>& w) {
    int len = (int)w.size();
    int n = r - l;
    Plan ans;

    // The whole block always has the midpoint plan.
    if (l == 0 && r == len - 1) {
        Query q1 = *makeQuery(1, 1, xs[blockA + l], d[blockA + l]);
        Query q2 = *makeQuery(1, 1, xs[blockA + r - 1], d[blockA + r - 1]);
        ans.ok = true;
        ans.first = q1;
        ans.last = q2;
        return ans;
    }

    if (n == 1) {
        auto q = makeQuery(w[1], w[0], xs[blockA + l], d[blockA + l]);
        if (q) {
            ans.ok = true;
            ans.first = ans.last = *q;
        }
        return ans;
    }

    // With all middle ratios equal to 1, the last left-coefficient is
    // P + sign*w[0]*R0.
    ll P = w[1];
    for (int j = 2; j <= n - 1; ++j) {
        P = w[j] - P;
    }
    ll Q = w[0];
    ll wn = w[n];
    int sign = (n & 1) ? 1 : -1;

    auto tryCandidate = [&](ll u0, ll v0) -> bool {
        if (u0 <= 0 || v0 <= 0) return false;
        auto q1 = makeQuery(u0, v0, xs[blockA + l], d[blockA + l]);
        if (!q1) return false;

        ll denNum = P * v0 + sign * Q * u0;
        if (denNum <= 0) return false;

        auto q2 = makeQuery(wn * v0, denNum,
                            xs[blockA + r - 1], d[blockA + r - 1]);
        if (!q2) return false;

        ans.ok = true;
        ans.first = *q1;
        ans.last = *q2;
        return true;
    };

    // Natural boundary construction.
    int gl = blockA + l;
    ll extLeft = (l == 0 ? 0LL : (ll)d[gl - 1]);
    if (tryCandidate((ll)d[gl], extLeft + d[gl])) return ans;

    if (tryCandidate(1, 1)) return ans;

    vector<pair<ll, ll>> candidates;
    auto add = [&](ll u, ll v) {
        if (u > 0 && v > 0) candidates.push_back({u, v});
    };

    int limit = (n == 2 ? 12 : 5);

    for (int s = 2; s <= limit; ++s) {
        for (int t = 1; t < s; ++t) {
            add(t, s);
        }
    }

    if (P > 0) {
        for (int s = 2; s <= limit; ++s) {
            for (int t = 1; t < s; ++t) {
                add((ll)t * P, (ll)s * Q);
            }
        }
    }

    for (int s = 2; s <= limit; ++s) {
        for (int t = 1; t <= s; ++t) {
            ll num = sign * ((ll)wn * t - P * s);
            add(num, Q * s);
        }
    }

    sort(candidates.begin(), candidates.end());
    candidates.erase(unique(candidates.begin(), candidates.end()), candidates.end());

    for (auto [u, v] : candidates) {
        if (tryCandidate(u, v)) return ans;
    }
    return ans;
}

static ll cross(const Point& a, const Point& b, const Point& c) {
    return (b.x - a.x) * (c.y - a.y) -
           (b.y - a.y) * (c.x - a.x);
}

static void printArea2(ll area2) {
    area2 = llabs(area2);
    if (area2 % 2 == 0) {
        cout << "! " << area2 / 2 << " 1\n";
    } else {
        cout << "! " << area2 << " 2\n";
    }
    cout << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    vector<Point> pts(n);
    for (auto& p : pts) cin >> p.x >> p.y;

    // If every vertex lies on the convex-hull boundary, the polygon is
    // forced to be convex and its area is already known.
    vector<Point> sorted = pts;
    sort(sorted.begin(), sorted.end(), [](const Point& a, const Point& b) {
        if (a.x != b.x) return a.x < b.x;
        return a.y < b.y;
    });
    sorted.erase(unique(sorted.begin(), sorted.end(), [](const Point& a, const Point& b) {
        return a.x == b.x && a.y == b.y;
    }), sorted.end());

    if (sorted.size() <= 2) {
        printArea2(0);
        return 0;
    }

    vector<Point> hull;
    for (const Point& p : sorted) {
        while (hull.size() >= 2 &&
               cross(hull[hull.size() - 2], hull.back(), p) <= 0) {
            hull.pop_back();
        }
        hull.push_back(p);
    }
    size_t lowerSize = hull.size();
    for (int i = (int)sorted.size() - 2; i >= 0; --i) {
        const Point& p = sorted[i];
        while (hull.size() > lowerSize &&
               cross(hull[hull.size() - 2], hull.back(), p) <= 0) {
            hull.pop_back();
        }
        hull.push_back(p);
    }
    hull.pop_back();

    bool allOnHull = true;
    for (const Point& p : pts) {
        bool on = false;
        for (size_t i = 0; i < hull.size(); ++i) {
            const Point& a = hull[i];
            const Point& b = hull[(i + 1) % hull.size()];
            if (cross(a, b, p) == 0 &&
                min(a.x, b.x) <= p.x && p.x <= max(a.x, b.x) &&
                min(a.y, b.y) <= p.y && p.y <= max(a.y, b.y)) {
                on = true;
                break;
            }
        }
        if (!on) {
            allOnHull = false;
            break;
        }
    }

    if (allOnHull) {
        ll area2 = 0;
        for (size_t i = 0; i < hull.size(); ++i) {
            const Point& a = hull[i];
            const Point& b = hull[(i + 1) % hull.size()];
            area2 += a.x * b.y - a.y * b.x;
        }
        printArea2(area2);
        return 0;
    }

    map<int, int> cnt;
    for (const Point& p : pts) ++cnt[p.x];
    for (auto [x, c] : cnt) xs.push_back(x);

    int m = (int)xs.size();
    if (m <= 1) {
        printArea2(0);
        return 0;
    }

    d.resize(m - 1);
    for (int i = 0; i + 1 < m; ++i) d[i] = xs[i + 1] - xs[i];

    // A jump can only occur at an x-coordinate containing at least two
    // vertices.  Split there; inside each block the slice length is
    // continuous and piecewise linear.
    vector<int> cuts{0};
    for (int i = 1; i + 1 < m; ++i) {
        if (cnt[xs[i]] >= 2) cuts.push_back(i);
    }
    cuts.push_back(m - 1);

    vector<char> canSingleton(m, false);
    for (int i = 0; i < m; ++i) {
        canSingleton[i] = (cnt[xs[i]] == 1 || i == 0 || i == m - 1);
    }

    ll S = 0; // S = 2 * area, modulo MOD

    for (int bi = 0; bi + 1 < (int)cuts.size(); ++bi) {
        int a = cuts[bi];
        int b = cuts[bi + 1];
        int len = b - a + 1;

        vector<ll> w(len, 0);
        w[0] = d[a];
        for (int j = 1; j + 1 < len; ++j) {
            int g = a + j;
            w[j] = (ll)d[g - 1] + d[g];
        }
        w[len - 1] = d[b - 1];

        vector<vector<unsigned char>> eff(
            len, vector<unsigned char>(len, 0));

        for (int l = 0; l < len; ++l) {
            for (int r = l + 1; r < len; ++r) {
                eff[l][r] = findPlan(a, l, r, w).ok;
            }
        }

        const int NEG = -1000000000;
        vector<int> dp(len + 1, NEG), parent(len + 1, -2);
        dp[0] = 0;

        for (int pos = 0; pos < len; ++pos) {
            if (dp[pos] == NEG) continue;

            if (canSingleton[a + pos] && dp[pos] > dp[pos + 1]) {
                dp[pos + 1] = dp[pos];
                parent[pos + 1] = -1;
            }

            for (int r = pos + 1; r < len; ++r) {
                if (eff[pos][r] && dp[pos] + 1 > dp[r + 1]) {
                    dp[r + 1] = dp[pos] + 1;
                    parent[r + 1] = pos;
                }
            }
        }

        if (dp[len] == NEG) {
            // Theoretical fallback; the whole-block midpoint plan always
            // reaches this state.
            for (int k = a; k < b; ++k) {
                Query q = *makeQuery(1, 1, xs[k], d[k]);
                ll value = ask(q.p, q.q);
                S = norm(S + 2LL * d[k] * value);
            }
            continue;
        }

        vector<pair<int, int>> components;
        vector<int> singletons;

        int pos = len;
        while (pos > 0) {
            int p = parent[pos];
            if (p == -1) {
                singletons.push_back(pos - 1);
                --pos;
            } else {
                components.push_back({p, pos - 1});
                pos = p;
            }
        }

        auto processSingleton = [&](int p) {
            ll value = ask(xs[a + p], 1);
            S = norm(S + w[p] * value);
        };

        auto processComponent = [&](int l, int r) {
            Plan plan = findPlan(a, l, r, w);
            int edges = r - l;
            vector<Query> qs(edges);
            vector<ll> values(edges);

            for (int k = 0; k < edges; ++k) {
                Query q;
                if (edges == 1 || k == 0) {
                    q = plan.first;
                } else if (k == edges - 1) {
                    q = plan.last;
                } else {
                    q = *makeQuery(1, 1, xs[a + l + k], d[a + l + k]);
                }
                qs[k] = q;
                values[k] = ask(q.p, q.q);
            }

            ll c = 0;
            ll previousBeta = 0;

            for (int k = 0; k < edges; ++k) {
                int g = a + l + k;
                ll den = (ll)d[g] * qs[k].q % MOD;
                ll invDen = invMod(den);

                ll alpha = norm((ll)xs[g + 1] * qs[k].q - qs[k].p);
                alpha = alpha * invDen % MOD;

                ll beta = norm(qs[k].p - (ll)xs[g] * qs[k].q);
                beta = beta * invDen % MOD;

                if (k == 0) {
                    c = w[l] * invMod(alpha) % MOD;
                } else {
                    ll rhs = norm(w[l + k] - c * previousBeta);
                    c = rhs * invMod(alpha) % MOD;
                }

                S = norm(S + c * values[k]);
                previousBeta = beta;
            }
        };

        for (int p : singletons) processSingleton(p);
        for (auto [l, r] : components) processComponent(l, r);
    }

    // Since the polygon lies in [0,1000]^2, 0 <= 2*area <= 2,000,000.
    printArea2(S);
    return 0;
}
