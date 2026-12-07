#include <bits/stdc++.h>
using namespace std;

using ll = long long;

ll n;

ll tri(ll x) {
    if (x <= 1) return 0;
    return x * (x - 1) / 2;
}

ll invTri(ll q) {
    if (q < 0) return -1;
    if (q == 0) return 1;
    ll r = (ll)((sqrtl(1.0L + 8.0L * q) + 1.0L) / 2.0L);
    while (tri(r) > q) --r;
    while (tri(r + 1) <= q) ++r;
    return tri(r) == q ? r : -1;
}

ll ask(ll l, ll r) {
    cout << "? " << l << ' ' << r << '\n' << flush;
    ll v;
    if (!(cin >> v) || v < 0) exit(0);
    return v;
}

[[noreturn]] void answer(ll i, ll j, ll k) {
    cout << "! " << i << ' ' << j << ' ' << k << '\n' << flush;
    exit(0);
}

struct Sol {
    ll i, j, k;
};

ll invCount(const Sol& c, ll l, ll r) {
    auto overlap = [&](ll L, ll R) -> ll {
        if (r < L || l > R) return 0;
        return min(r, R) - max(l, L) + 1;
    };
    return tri(overlap(c.i, c.j - 1)) + tri(overlap(c.j, c.k));
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (n == 4) answer(1, 3, 4);

    ll T = ask(1, n);

    // T = 2 exactly means both reversed blocks have length 2.
    if (T == 2) {
        ll lo = 1, hi = n - 3;
        while (lo < hi) {
            ll mid = (lo + hi + 3) / 2;
            mid = min(mid, hi);
            mid = max(mid, lo);

            ll v = ask(1, mid);
            if (v == 0) {
                lo = mid;
            } else if (v == 2) {
                hi = mid - 3;
            } else {
                ll a = mid - 1;
                ll b = mid - 2;
                bool oka = (lo <= a && a <= hi);
                bool okb = (lo <= b && b <= hi);

                if (oka && !okb) answer(a, a + 2, a + 3);
                if (okb && !oka) answer(b, b + 2, b + 3);

                ll p = ask(1, mid - 1);
                if (p == 0) answer(a, a + 2, a + 3);
                answer(b, b + 2, b + 3);
            }
        }
        answer(lo, lo + 2, lo + 3);
    }

    // If T is larger than the maximum possible with length at most n-1,
    // the affected interval must be the whole [1,n].
    if (T > 1 + tri(n - 3)) {
        ll product = n * (n - 1) / 2 - T;
        ll disc = n * n - 4 * product;
        ll s = (ll)sqrtl((long double)disc);
        while ((s + 1) * (s + 1) <= disc) ++s;
        while (s * s > disc) --s;

        ll a = (n - s) / 2;
        ll b = (n + s) / 2;

        if (a == b) answer(1, 1 + a, n);

        ll w = ask(a, a + 1);
        if (w == 0) answer(1, a + 1, n);
        answer(1, b + 1, n);
    }

    // For small n, sometimes one additional query identifies everything.
    if (n <= 80) {
        vector<Sol> cand;
        for (ll A = 2; A <= n - 2; ++A) {
            for (ll B = 2; A + B <= n; ++B) {
                if (tri(A) + tri(B) == T) {
                    for (ll i = 1; i + A + B - 1 <= n; ++i) {
                        ll j = i + A;
                        ll k = j + B - 1;
                        cand.push_back({i, j, k});
                    }
                }
            }
        }

        if (cand.size() == 1) answer(cand[0].i, cand[0].j, cand[0].k);

        if (cand.size() > 1 && cand.size() <= 4000) {
            for (ll l = 1; l <= n; ++l) {
                for (ll r = l + 1; r <= n; ++r) {
                    unordered_set<ll> seen;
                    seen.reserve(cand.size() * 2 + 1);
                    bool unique = true;

                    for (const Sol& c : cand) {
                        if (!seen.insert(invCount(c, l, r)).second) {
                            unique = false;
                            break;
                        }
                    }

                    if (unique) {
                        ll v = ask(l, r);
                        for (const Sol& c : cand) {
                            if (invCount(c, l, r) == v) {
                                answer(c.i, c.j, c.k);
                            }
                        }
                    }
                }
            }
        }
    }

    // Prefix inversion counts are:
    // 0 on [1,i], strictly between 0 and T on [i+1,k-1], and T on [k,n].
    ll zero = 1;
    ll total = n;
    ll lo = 2, hi = n - 1;
    ll x = -1;
    ll pv = 0;

    while (lo < hi) {
        ll mid = lo + (hi - lo) / 2;
        ll v = ask(1, mid);

        if (v == 0) {
            zero = mid;
            lo = mid + 1;

            ll R = n - mid + 1;
            if (T == 1 + tri(R - 2)) {
                if (R == 4) answer(mid, mid + 2, n);

                ll w = ask(mid + 1, mid + 2);
                if (w == 0) answer(mid, mid + 2, n);
                answer(mid, mid + R - 2, n);
            }
        } else if (v == T) {
            total = mid;
            hi = mid - 1;

            if (T == 1 + tri(mid - 2)) {
                if (mid == 4) answer(1, 3, 4);

                ll w = ask(1, 3);
                if (w == 1) answer(1, 3, mid);
                answer(1, mid - 1, mid);
            }
        } else {
            x = mid;
            pv = v;
            break;
        }
    }

    // Unreachable for valid instances, retained as a safe boundary fallback.
    if (x == -1) {
        x = lo;
        if (zero == x - 1) {
            ll U = ask(x, n);
            ll A = T - U + 1;
            ll B = invTri(T - tri(A));
            ll i = x - 1;
            ll j = i + A;
            answer(i, j, j + B - 1);
        } else {
            ll v = ask(1, x);
            ll B = T - v + 1;
            ll A = invTri(T - tri(B));
            ll k = x + 1;
            ll j = k - B + 1;
            answer(j - A, j, k);
        }
    }

    // Adjacent outside information can sometimes finish immediately.
    if (zero == x - 1) {
        ll U = ask(x, n);
        ll A = T - U + 1;
        ll B = invTri(T - tri(A));
        ll i = x - 1;
        ll j = i + A;
        answer(i, j, j + B - 1);
    }

    if (total == x + 1) {
        ll B = T - pv + 1;
        ll A = invTri(T - tri(B));
        ll k = x + 1;
        ll j = k - B + 1;
        answer(j - A, j, k);
    }

    ll S = 0;
    if (x + 1 < n) S = ask(x + 1, n);

    vector<Sol> cand;
    auto addCandidate = [&](ll i, ll j, ll k) {
        if (i >= 1 && j - i > 1 && k > j && k <= n &&
            i >= zero && k <= total) {
            cand.push_back({i, j, k});
        }
    };

    // Case 1: x lies in the first reversed block.
    ll d = invTri(pv);
    if (d >= 2) {
        ll i = x - d + 1;
        ll D = T - pv - S;
        if (i >= 1 && D >= 0 && D % d == 0) {
            ll r = D / d;
            ll A = d + r;
            ll B = invTri(T - tri(A));
            if (B >= 2) {
                ll j = i + A;
                addCandidate(i, j, j + B - 1);
            }
        }
    }

    // Case 2: x lies in the second reversed block.
    ll t = invTri(S);
    if (t >= 1) {
        ll num = T - pv - tri(t);
        if (num > 0 && num % t == 0) {
            ll s = num / t;
            ll A = invTri(pv - tri(s));
            if (A >= 2) {
                ll B = s + t;
                ll j = x - s + 1;
                ll i = j - A;
                addCandidate(i, j, j + B - 1);
            }
        }
    }

    if (cand.size() == 1) answer(cand[0].i, cand[0].j, cand[0].k);

    ll p = -1;
    if (cand.size() == 2) {
        p = (x == 2 ? 0 : ask(1, x - 1));
        ll v0 = invCount(cand[0], 1, x - 1);
        ll v1 = invCount(cand[1], 1, x - 1);

        if (p == v0 && p != v1) answer(cand[0].i, cand[0].j, cand[0].k);
        if (p == v1 && p != v0) answer(cand[1].i, cand[1].j, cand[1].k);
    }

    // General fallback using the adjacent prefix value.
    if (p == -1) p = (x == 2 ? 0 : ask(1, x - 1));
    ll delta = pv - p;

    if (delta >= 1 && pv == tri(delta + 1)) {
        ll dd = delta + 1;
        ll i = x - dd + 1;
        ll U = ask(i + 1, n);
        ll A = T - U + 1;
        ll B = invTri(T - tri(A));
        ll j = i + A;
        answer(i, j, j + B - 1);
    } else {
        ll s = delta + 1;
        ll A = invTri(pv - tri(s));
        ll B = invTri(T - tri(A));
        ll j = x - s + 1;
        ll i = j - A;
        answer(i, j, j + B - 1);
    }
}
