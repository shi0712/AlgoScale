#include <bits/stdc++.h>
using namespace std;

using ll = long long;

struct Oracle {
    ll n, x0, y0;
    map<pair<ll, ll>, bool> cache;

    Oracle(ll n_, ll x_, ll y_) : n(n_), x0(x_), y0(y_) {
        cache[{x0, y0}] = true;
    }

    bool valid(ll x, ll y) const {
        return x >= 1 && x <= n && y >= 1 && y <= n;
    }

    bool ask(ll x, ll y) {
        if (!valid(x, y)) return false;

        pair<ll, ll> key = {x, y};
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;

        cout << "? " << x << ' ' << y << endl;

        string s;
        if (!(cin >> s)) exit(0);
        bool result;
        if (s == "true") result = true;
        else if (s == "false") result = false;
        else exit(0);

        cache[key] = result;
        return result;
    }

    bool axis(int a, ll c) {
        if (c < 1 || c > n) return false;
        if (a == 0) return ask(c, y0);
        return ask(x0, c);
    }

    bool cached(ll x, ll y) const {
        return cache.find({x, y}) != cache.end();
    }

    vector<pair<ll, ll>> known() const {
        vector<pair<ll, ll>> result;
        for (const auto &it : cache) result.push_back(it.first);
        return result;
    }
};

struct Side {
    int dir;
    ll lo = 0;
    ll hi = -1;
    bool started = false;
};

struct EdgeFinder {
    Oracle &oracle;
    int axis;
    ll p;
    ll minM;
    Side left, right;

    EdgeFinder(Oracle &o, int a, ll pos, ll minimum)
        : oracle(o), axis(a), p(pos), minM(minimum), left{-1}, right{1} {}

    ll lowerM() const {
        ll k = max(minM, left.lo + right.lo + 1);
        if (k % 2 == 0) ++k;
        return k;
    }

    void probe(Side &s, ll d) {
        s.started = true;
        bool result = oracle.axis(axis, p + s.dir * d);
        if (result) s.lo = d;
        else s.hi = d;
    }

    void advance(Side &s) {
        if (s.hi >= 0) return;
        ll d;
        if (!s.started) d = 1;
        else d = s.lo + lowerM();
        probe(s, d);
    }

    void step() {
        advance(left);
        advance(right);
    }

    bool hasFalse() const {
        return left.hi >= 0 || right.hi >= 0;
    }

    ll minHi() const {
        ll result = LLONG_MAX;
        if (left.hi >= 0) result = min(result, left.hi);
        if (right.hi >= 0) result = min(result, right.hi);
        return result;
    }

    void finishSide(Side &s) {
        while (s.hi < 0) advance(s);
        while (s.hi - s.lo > 1) {
            ll mid = s.lo + (s.hi - s.lo) / 2;
            bool result = oracle.axis(axis, p + s.dir * mid);
            if (result) s.lo = mid;
            else s.hi = mid;
        }
    }

    pair<ll, ll> finish() {
        if (left.hi >= 0 && right.hi < 0) {
            finishSide(left);
            finishSide(right);
        } else if (right.hi >= 0 && left.hi < 0) {
            finishSide(right);
            finishSide(left);
        } else if (left.hi >= 0 && right.hi >= 0) {
            finishSide(left);
            finishSide(right);
        } else {
            if (p - 1 <= oracle.n - p) {
                finishSide(left);
                finishSide(right);
            } else {
                finishSide(right);
                finishSide(left);
            }
        }
        return {left.lo, right.lo};
    }
};

vector<pair<ll, ll>> mergeIntervals(vector<pair<ll, ll>> v) {
    sort(v.begin(), v.end());
    vector<pair<ll, ll>> result;
    for (const auto &iv : v) {
        if (result.empty() || iv.first > result.back().second + 1) {
            result.push_back(iv);
        } else {
            result.back().second = max(result.back().second, iv.second);
        }
    }
    return result;
}

vector<pair<ll, ll>> fitIntervals(ll p, ll m, ll n) {
    vector<pair<ll, ll>> result;
    ll maxStart = n - 5 * m + 1;

    for (int k : {0, 2, 4}) {
        ll sLo = 1 + k * m;
        ll sHi = maxStart + k * m;
        ll l = max(0LL, p - sHi);
        ll r = min(m - 1, p - sLo);
        if (l <= r) result.push_back({l, r});
    }

    if (result.empty()) result.push_back({0, m - 1});
    return mergeIntervals(result);
}

ll findStart(Oracle &oracle, int axis, ll p, ll m, ll n, EdgeFinder *partial) {
    vector<pair<ll, ll>> intervals = fitIntervals(p, m, n);

    if (partial != nullptr) {
        vector<pair<ll, ll>> restricted;

        for (const auto &iv : intervals) {
            ll l = iv.first;
            ll r = iv.second;

            l = max(l, partial->left.lo);
            if (partial->left.hi >= 0) r = min(r, partial->left.hi - 1);

            r = min(r, m - 1 - partial->right.lo);
            if (partial->right.hi >= 0) l = max(l, m - partial->right.hi);

            if (l <= r) restricted.push_back({l, r});
        }

        restricted = mergeIntervals(restricted);
        if (!restricted.empty()) intervals = restricted;
    }

    while (true) {
        ll total = 0;
        for (const auto &iv : intervals) total += iv.second - iv.first + 1;
        if (total <= 1) break;

        ll rank = (total + 1) / 2;
        ll threshold = intervals.back().second;

        for (const auto &iv : intervals) {
            ll len = iv.second - iv.first + 1;
            if (rank <= len) {
                threshold = iv.first + rank - 1;
                break;
            }
            rank -= len;
        }

        bool result = oracle.axis(axis, p - threshold);

        vector<pair<ll, ll>> next;
        for (const auto &iv : intervals) {
            ll l = iv.first;
            ll r = iv.second;
            if (result) l = max(l, threshold);
            else r = min(r, threshold - 1);
            if (l <= r) next.push_back({l, r});
        }

        intervals = mergeIntervals(next);
    }

    return p - intervals[0].first;
}

bool possibleM(ll p, ll m, ll n) {
    ll maxStart = n - 5 * m + 1;
    for (int k : {0, 2, 4}) {
        ll lo = max(1LL, p - (k + 1) * m + 1);
        ll hi = min(maxStart, p - k * m);
        if (lo <= hi) return true;
    }
    return false;
}

bool fits(ll s, ll k, ll m, ll n) {
    ll start = s - k * m;
    return start >= 1 && start + 5 * m - 1 <= n;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ll n, x0, y0;
    if (!(cin >> n >> x0 >> y0)) return 0;

    Oracle oracle(n, x0, y0);

    ll maxM = n / 5;
    if (maxM % 2 == 0) --maxM;

    ll m = -1;
    ll minM = 3;

    if (maxM == 3) {
        m = 3;
    } else if (maxM <= 3000) {
        vector<ll> possible;
        for (ll cur = 3; cur <= maxM; cur += 2) {
            if (possibleM(x0, cur, n) && possibleM(y0, cur, n)) {
                possible.push_back(cur);
            }
        }
        if (!possible.empty()) minM = possible.front();
        if (possible.size() == 1) m = possible[0];
    }

    ll sx = -1, sy = -1;
    EdgeFinder finderX(oracle, 0, x0, minM);
    EdgeFinder finderY(oracle, 1, y0, minM);
    EdgeFinder *partialX = nullptr;
    EdgeFinder *partialY = nullptr;

    if (m < 0) {
        for (int round = 0; round < 3; ++round) {
            finderX.step();
            finderY.step();
            if (finderX.hasFalse() || finderY.hasFalse()) break;
        }

        bool fx = finderX.hasFalse();
        bool fy = finderY.hasFalse();

        int chosen;
        if (fx && fy) {
            chosen = finderX.minHi() <= finderY.minHi() ? 0 : 1;
        } else if (fx) {
            chosen = 0;
        } else if (fy) {
            chosen = 1;
        } else {
            ll dx = min(x0 - 1, n - x0);
            ll dy = min(y0 - 1, n - y0);
            chosen = dx <= dy ? 0 : 1;
        }

        if (chosen == 0) {
            pair<ll, ll> edges = finderX.finish();
            m = edges.first + edges.second + 1;
            sx = x0 - edges.first;
            partialY = &finderY;
        } else {
            pair<ll, ll> edges = finderY.finish();
            m = edges.first + edges.second + 1;
            sy = y0 - edges.first;
            partialX = &finderX;
        }
    }

    if (sx < 0) sx = findStart(oracle, 0, x0, m, n, partialX);
    if (sy < 0) sy = findStart(oracle, 1, y0, m, n, partialY);

    vector<int> kx, ky;
    for (int k : {0, 2, 4}) {
        if (fits(sx, k, m, n)) kx.push_back(k);
        if (fits(sy, k, m, n)) ky.push_back(k);
    }
    if (kx.empty()) kx = {0, 2, 4};
    if (ky.empty()) ky = {0, 2, 4};

    vector<pair<int, int>> states;
    for (int a : kx) {
        for (int b : ky) states.push_back({a, b});
    }

    vector<pair<ll, ll>> points;

    for (ll dx = -4; dx <= 4; ++dx) {
        for (ll ux = -1; ux <= 1; ++ux) {
            ll x = sx + dx * m + ux;
            for (ll dy = -4; dy <= 4; ++dy) {
                for (ll uy = -1; uy <= 1; ++uy) {
                    ll y = sy + dy * m + uy;
                    if (oracle.valid(x, y)) points.push_back({x, y});
                }
            }
        }
    }

    vector<pair<ll, ll>> known = oracle.known();
    for (const auto &pt : known) points.push_back(pt);

    sort(points.begin(), points.end());
    points.erase(unique(points.begin(), points.end()), points.end());

    auto redAt = [&](ll s, ll k, ll q) -> bool {
        ll start = s - k * m;
        if (q < start || q > start + 5 * m - 1) return false;
        ll block = (q - start) / m;
        return block % 2 == 0;
    };

    struct Query {
        ll x, y;
        int trueMask;
        bool isCached;
    };

    vector<Query> queries;
    for (const auto &pt : points) {
        Query q;
        q.x = pt.first;
        q.y = pt.second;
        q.trueMask = 0;
        q.isCached = oracle.cached(q.x, q.y);

        for (int i = 0; i < (int)states.size(); ++i) {
            if (redAt(sx, states[i].first, q.x) &&
                redAt(sy, states[i].second, q.y)) {
                q.trueMask |= (1 << i);
            }
        }
        queries.push_back(q);
    }

    vector<int> memo(1 << states.size(), -1);
    const int INF = 1e9;

    function<int(int)> solve = [&](int mask) -> int {
        if ((mask & (mask - 1)) == 0) return 0;
        int &answer = memo[mask];
        if (answer != -1) return answer;

        answer = INF;
        for (const auto &q : queries) {
            int yes = mask & q.trueMask;
            int no = mask & ~q.trueMask;
            if (yes == 0 || no == 0) continue;

            int cost = (q.isCached ? 0 : 1) + max(solve(yes), solve(no));
            answer = min(answer, cost);
        }
        return answer;
    };

    int mask = (1 << states.size()) - 1;

    while ((mask & (mask - 1)) != 0) {
        int best = -1;
        int bestCost = INF;

        for (int i = 0; i < (int)queries.size(); ++i) {
            int yes = mask & queries[i].trueMask;
            int no = mask & ~queries[i].trueMask;
            if (yes == 0 || no == 0) continue;

            int cost = (queries[i].isCached ? 0 : 1) +
                       max(solve(yes), solve(no));
            if (cost < bestCost) {
                bestCost = cost;
                best = i;
            }
        }

        if (best < 0) break;

        bool result = oracle.ask(queries[best].x, queries[best].y);
        if (result) mask &= queries[best].trueMask;
        else mask &= ~queries[best].trueMask;
    }

    int stateIndex = __builtin_ctz(mask);
    int kxFinal = states[stateIndex].first;
    int kyFinal = states[stateIndex].second;

    ll half = (m - 1) / 2;
    ll centerX = sx + (2 - kxFinal) * m + half;
    ll centerY = sy + (2 - kyFinal) * m + half;

    cout << "! " << centerX << ' ' << centerY << endl;
    return 0;
}
