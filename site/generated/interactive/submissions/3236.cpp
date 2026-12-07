#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using ld = long double;

static ld ask(ll x1, ll y1, ll x2, ll y2) {
    cout << "query " << x1 << ' ' << y1 << ' ' << x2 << ' ' << y2
         << '\n' << flush;
    ld v;
    if (!(cin >> v) || v < 0.0L) exit(0);
    return v;
}

static ll chord_square(ld length) {
    if (length < 0.5L) return 0;
    ld h = length * 0.5L;
    return (ll)llroundl(h * h);
}

static int ceil_log2_ld(ld x) {
    if (x <= 1.0L) return 0;
    return (int)ceill(log2l(x));
}

static ll find_x_known_radius(ll b, ll r) {
    ll L = r;
    ll U = 100000 - r;

    while (true) {
        if (L == U) return L;

        if (U - L <= 2 * r - 2) {
            ll T = U - r + 1;
            ld p = ask(0, b, T, b);
            return (ll)llroundl((ld)T + (ld)r - p);
        }

        ll T = (L + U) / 2;
        ld p = ask(0, b, T, b);

        if (p < 0.5L) {
            L = T + r;
        } else if (p > (ld)(2 * r) - 0.5L) {
            U = T - r;
        } else {
            return (ll)llroundl((ld)T + (ld)r - p);
        }
    }
}

static ll find_chord_midpoint(ll y, ll H) {
    const ld EPS = 4.0e-6L;
    const ld EPS_INT = 1.0e-10L;

    ld s = sqrtl((ld)H);

    ll L = max(100LL, (ll)ceill(s - EPS_INT));
    ll U = min(99900LL, (ll)floorl(100000.0L - s + EPS_INT));

    while (L < U) {
        ll T = (L + U) / 2;
        ld p = ask(0, y, T, y);

        ll cand = (ll)llroundl((ld)T + s - p);
        bool found = false;
        ll answer = cand;

        for (int off = -1; off <= 1 && !found; ++off) {
            ll a = cand + off;
            if (a < L || a > U) continue;

            ld left = (ld)a - s;
            ld right = (ld)a + s;

            if (left < (ld)T && (ld)T < right) {
                ld predicted = (ld)T - left;
                if (fabsl(predicted - p) <= EPS) {
                    answer = a;
                    found = true;
                }
            }
        }

        if (found) return answer;

        if (p <= EPS) {
            ll nl = (ll)ceill((ld)T + s - EPS_INT);
            L = max(L, nl);
        } else if (fabsl(p - 2.0L * s) <= EPS) {
            ll nu = (ll)floorl((ld)T - s + EPS_INT);
            U = min(U, nu);
        } else {
            return cand;
        }
    }

    return L;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<int> ys;
    ys.reserve(502);
    for (int k = 0; k < 502; ++k) {
        ys.push_back(199 + 199 * k);
    }

    sort(ys.begin(), ys.end(), [](int a, int b) {
        int da = abs(a - 50000);
        int db = abs(b - 50000);
        if (da != db) return da < db;
        return a < b;
    });

    int y = -1;
    ll H = 0;

    for (int yy : ys) {
        ld length = ask(0, yy, 100000, yy);
        if (length > 0.5L) {
            y = yy;
            H = chord_square(length);
            break;
        }
    }

    if (y < 0) return 0;

    ld s = sqrtl((ld)H);
    ll r_min = max(100LL, (ll)ceill(s));

    ld ratio_a =
        (100000.0L - 2.0L * (ld)r_min + 1.0L) /
        (2.0L * (ld)r_min - 1.0L);

    int estimate_a = 2 + ceil_log2_ld(ratio_a) + 1;

    ld width = 99900.0L - 100.0L + 1.0L;
    int estimate_b = ceil_log2_ld(width / (2.0L * s)) + 2;

    ll a, b, r;

    if (estimate_b < estimate_a) {
        a = find_chord_midpoint(y, H);

        ld q_length = ask(a, 0, a, y);
        ll q = (ll)llroundl(q_length);

        ll sum = H / q;
        r = (q + sum) / 2;

        if (q * q < H) {
            ll d = (sum - q) / 2;
            b = (ll)y + d;
        } else {
            ll d = (q - sum) / 2;
            b = (ll)y - d;
        }
    } else {
        ll H1;
        int step;

        ld next_length = ask(0, y + 1, 100000, y + 1);
        if (next_length > 0.5L) {
            H1 = chord_square(next_length);
            step = 1;
        } else {
            ld prev_length = ask(0, y - 1, 100000, y - 1);
            H1 = chord_square(prev_length);
            step = -1;
        }

        ll d = (ll)llroundl(
            ((ld)H1 - (ld)H + 1.0L) / (2.0L * (ld)step)
        );

        ll r_squared = H + d * d;
        r = (ll)llroundl(sqrtl((ld)r_squared));
        b = (ll)y + d;

        a = find_x_known_radius(b, r);
    }

    cout << "answer " << a << ' ' << b << ' ' << r << '\n' << flush;
    return 0;
}
