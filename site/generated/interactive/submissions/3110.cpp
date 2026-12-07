#include <bits/stdc++.h>
using namespace std;

struct Big {
    static constexpr uint32_t BASE = 1000000000;

    vector<uint32_t> d;

    Big() {}

    Big(uint64_t x) {
        while (x) {
            d.push_back((uint32_t)(x % BASE));
            x /= BASE;
        }
    }

    static Big parse(const string& s) {
        Big x;
        int n = (int)s.size();
        for (int r = n; r > 0; r -= 9) {
            int l = max(0, r - 9);
            uint32_t v = 0;
            for (int j = l; j < r; ++j) {
                v = v * 10 + (uint32_t)(s[j] - '0');
            }
            x.d.push_back(v);
        }
        x.trim();
        return x;
    }

    void trim() {
        while (!d.empty() && d.back() == 0) d.pop_back();
    }

    bool zero() const {
        return d.empty();
    }

    int cmp(const Big& o) const {
        if (d.size() != o.d.size()) {
            return d.size() < o.d.size() ? -1 : 1;
        }
        for (int i = (int)d.size() - 1; i >= 0; --i) {
            if (d[i] != o.d[i]) {
                return d[i] < o.d[i] ? -1 : 1;
            }
        }
        return 0;
    }

    string str() const {
        if (d.empty()) return "0";
        string s = to_string(d.back());
        for (int i = (int)d.size() - 2; i >= 0; --i) {
            string t = to_string(d[i]);
            s.append(9 - t.size(), '0');
            s += t;
        }
        return s;
    }

    Big mulSmall(uint32_t m) const {
        Big c;
        uint64_t carry = 0;
        for (uint32_t x : d) {
            uint64_t cur = (uint64_t)x * m + carry;
            c.d.push_back((uint32_t)(cur % BASE));
            carry = cur / BASE;
        }
        while (carry) {
            c.d.push_back((uint32_t)(carry % BASE));
            carry /= BASE;
        }
        c.trim();
        return c;
    }

    void shift(size_t k) {
        if (zero() || k == 0) return;
        d.insert(d.begin(), k, 0);
    }
};

Big operator+(const Big& a, const Big& b) {
    Big c;
    size_t n = max(a.d.size(), b.d.size());
    c.d.resize(n);
    uint64_t carry = 0;
    for (size_t i = 0; i < n; ++i) {
        uint64_t cur = carry;
        if (i < a.d.size()) cur += a.d[i];
        if (i < b.d.size()) cur += b.d[i];
        c.d[i] = (uint32_t)(cur % Big::BASE);
        carry = cur / Big::BASE;
    }
    if (carry) c.d.push_back((uint32_t)carry);
    return c;
}

Big operator-(const Big& a, const Big& b) {
    Big c;
    size_t n = max(a.d.size(), b.d.size());
    c.d.resize(n);
    int64_t borrow = 0;
    for (size_t i = 0; i < n; ++i) {
        int64_t cur = (int64_t)(i < a.d.size() ? a.d[i] : 0)
                    - (int64_t)(i < b.d.size() ? b.d[i] : 0)
                    - borrow;
        if (cur < 0) {
            cur += Big::BASE;
            borrow = 1;
        } else {
            borrow = 0;
        }
        c.d[i] = (uint32_t)cur;
    }
    c.trim();
    return c;
}

Big operator*(const Big& a, const Big& b) {
    Big c;
    if (a.zero() || b.zero()) return c;

    c.d.assign(a.d.size() + b.d.size() + 1, 0);

    for (size_t i = 0; i < a.d.size(); ++i) {
        uint64_t carry = 0;
        for (size_t j = 0; j < b.d.size(); ++j) {
            uint64_t cur = (uint64_t)c.d[i + j]
                         + (uint64_t)a.d[i] * b.d[j]
                         + carry;
            c.d[i + j] = (uint32_t)(cur % Big::BASE);
            carry = cur / Big::BASE;
        }
        size_t k = i + b.d.size();
        while (carry) {
            if (k == c.d.size()) c.d.push_back(0);
            uint64_t cur = (uint64_t)c.d[k] + carry;
            c.d[k] = (uint32_t)(cur % Big::BASE);
            carry = cur / Big::BASE;
            ++k;
        }
    }

    c.trim();
    return c;
}

pair<Big, Big> divmod(const Big& a, const Big& b) {
    Big q, r = a;
    if (a.cmp(b) < 0) return {Big(), a};

    size_t n = b.d.size();
    size_t ql = a.d.size() - n + 1;
    q.d.assign(ql, 0);

    for (size_t jj = ql; jj > 0; --jj) {
        size_t j = jj - 1;
        uint32_t lo = 0, hi = Big::BASE - 1;

        while (lo < hi) {
            uint32_t mid = lo + (hi - lo + 1) / 2;
            Big t = b.mulSmall(mid);
            t.shift(j);
            if (t.cmp(r) <= 0) {
                lo = mid;
            } else {
                hi = mid - 1;
            }
        }

        q.d[j] = lo;
        if (lo) {
            Big t = b.mulSmall(lo);
            t.shift(j);
            r = r - t;
        }
    }

    q.trim();
    r.trim();
    return {q, r};
}

Big gcdBig(Big a, Big b) {
    while (!b.zero()) {
        auto qr = divmod(a, b);
        a = std::move(b);
        b = std::move(qr.second);
    }
    return a;
}

struct Rat {
    Big n, d;

    Rat() : d(1) {}
};

void normalize(Rat& x) {
    if (x.n.zero()) {
        x.d = Big(1);
        return;
    }
    Big g = gcdBig(x.n, x.d);
    if (g.cmp(Big(1)) == 0) return;
    auto a = divmod(x.n, g);
    auto b = divmod(x.d, g);
    x.n = std::move(a.first);
    x.d = std::move(b.first);
}

Rat addRat(const Rat& a, const Rat& b) {
    Big g = gcdBig(a.d, b.d);
    Big da = divmod(a.d, g).first;
    Big db = divmod(b.d, g).first;

    Rat r;
    r.n = a.n * db + b.n * da;
    r.d = a.d * db;
    normalize(r);
    return r;
}

Rat scaleRat(Rat x, uint32_t k) {
    x.n = x.n.mulSmall(k);
    normalize(x);
    return x;
}

Rat halfRat(const Rat& a, const Rat& b) {
    Rat r = addRat(a, b);
    r.d = r.d.mulSmall(2);
    normalize(r);
    return r;
}

void ask(long long p, long long q, Rat& out) {
    cout << "? " << p << ' ' << q << endl;

    string a, b;
    if (!(cin >> a)) exit(0);
    if (a == "-1") exit(0);
    if (!(cin >> b)) exit(0);
    if (b == "-1") exit(0);

    out.n = Big::parse(a);
    out.d = Big::parse(b);
    if (out.d.zero()) exit(0);
    normalize(out);
}

struct Cost {
    long long queries;
    long long exact;
};

bool better(const Cost& a, const Cost& b) {
    if (a.queries != b.queries) return a.queries < b.queries;
    return a.exact < b.exact;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> x(n);
    for (int i = 0; i < n; ++i) {
        int y;
        cin >> x[i] >> y;
    }

    sort(x.begin(), x.end());

    vector<int> xs;
    vector<int> multiplicity;
    for (int v : x) {
        if (xs.empty() || xs.back() != v) {
            xs.push_back(v);
            multiplicity.push_back(1);
        } else {
            ++multiplicity.back();
        }
    }

    int m = (int)xs.size();

    if (m <= 1) {
        cout << "! 0 1" << endl;
        return 0;
    }

    vector<int> clean(m);
    for (int i = 0; i < m; ++i) {
        clean[i] = (multiplicity[i] == 1);
    }

    const Cost INF{1000000000000000LL, 1000000000000000LL};

    vector<array<Cost, 2>> dp(m, array<Cost, 2>{INF, INF});
    vector<array<int, 2>> parent(m, array<int, 2>{-1, -1});

    auto allowed = [&](int i, int s) {
        if (!clean[i]) return s == 0;
        if (i == 0 || i == m - 1) return s == 1;
        return true;
    };

    auto vertexCost = [&](int i, int s) {
        if (!clean[i]) return Cost{0, 0};
        if (i == 0 || i == m - 1) return Cost{0, 0};
        return Cost{s, s};
    };

    for (int s = 0; s < 2; ++s) {
        if (allowed(0, s)) dp[0][s] = vertexCost(0, s);
    }

    for (int i = 0; i + 1 < m; ++i) {
        array<Cost, 2> ndp{INF, INF};

        for (int s = 0; s < 2; ++s) {
            if (dp[i][s].queries >= INF.queries) continue;

            for (int t = 0; t < 2; ++t) {
                if (!allowed(i + 1, t)) continue;

                Cost c = dp[i][s];
                bool canSkip = clean[i] && clean[i + 1] && s == 1 && t == 1;
                c.queries += canSkip ? 0 : 1;

                Cost vc = vertexCost(i + 1, t);
                c.queries += vc.queries;
                c.exact += vc.exact;

                if (better(c, ndp[t])) {
                    ndp[t] = c;
                    parent[i + 1][t] = s;
                }
            }
        }

        dp[i + 1] = ndp;
    }

    int best = 0;
    if (better(dp[m - 1][1], dp[m - 1][0])) best = 1;

    vector<int> status(m);
    status[m - 1] = best;
    for (int i = m - 1; i > 0; --i) {
        status[i - 1] = parent[i][status[i]];
    }

    vector<Rat> endpointValue(m);
    vector<Rat> middleValue(max(0, m - 1));

    for (int i = 1; i + 1 < m; ++i) {
        if (status[i] == 1 && clean[i]) {
            ask(xs[i], 1, endpointValue[i]);
        }
    }

    vector<char> skipped(max(0, m - 1), 0);

    for (int i = 0; i + 1 < m; ++i) {
        if (clean[i] && clean[i + 1] && status[i] == 1 && status[i + 1] == 1) {
            skipped[i] = 1;
            continue;
        }

        long long p = (long long)xs[i] + xs[i + 1];
        long long q = 2;
        long long g = std::gcd(p, q);
        p /= g;
        q /= g;
        ask(p, q, middleValue[i]);
    }

    Rat area;

    for (int i = 0; i + 1 < m; ++i) {
        uint32_t width = (uint32_t)(xs[i + 1] - xs[i]);

        Rat contribution;
        if (skipped[i]) {
            contribution = halfRat(endpointValue[i], endpointValue[i + 1]);
        } else {
            contribution = middleValue[i];
        }

        area = addRat(area, scaleRat(contribution, width));
    }

    cout << "! " << area.n.str() << ' ' << area.d.str() << endl;
    return 0;
}
