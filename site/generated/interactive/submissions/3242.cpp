#include <bits/stdc++.h>
using namespace std;

using ll = long long;

ll n, h;

ll ask(ll x) {
    cout << "? " << x + 1 << '\n' << flush;
    ll res;
    if (!(cin >> res) || res < 0) exit(0);
    return res;
}

[[noreturn]] void give(ll x, ll y) {
    cout << "! " << x + 1 << ' ' << y + 1 << '\n' << flush;
    exit(0);
}

ll norm(ll x) {
    x %= n;
    if (x < 0) x += n;
    return x;
}

// Binary search for t in a mixed family {t, t+n-s}.
// mode 0: relative coordinate y=x.
// mode 1: relative coordinate y=h-x (mod n).
ll mixed_binary(ll s, ll A, ll B, int mode) {
    while (A < B) {
        ll mid = (A + B) / 2;
        ll c = mid + 1;
        ll x = (mode == 0 ? c : h - c);
        ll z = ask(x);
        ll T = s + c - h - 1;

        if (z == n - s) {
            B = min(B, T);
        } else if (z == s) {
            A = max(A, c);
        } else {
            A = B = (s + 2 * c - z) / 2;
        }
    }
    return A;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    h = (n - 1) / 2;

    ll v = ask(0);

    if (v == n - 1) {
        give(h, h + 1);
    }

    if (v == 1) {
        ll z = ask(1);
        if (z == 1) give(0, 1);
        give(0, n - 1);
    }

    if (v <= h) {
        ll c = v / 2 + 1;
        ll d = n - v;
        ll T = v + c - h - 1;
        ll Z = v + 2 * c;

        ll z = ask(c);

        // Both transmitters are on the non-wrapped side.
        if (z < v) {
            ll r = (v - z) / 2;
            ll s = (v + z) / 2;
            give(r, s);
        }

        // Mixed family, prefix interval.
        if (z == d) {
            ll t = mixed_binary(v, 0, T, 0);
            give(t, (t + n - v) % n);
        }

        if (z > d) {
            // Exactly one shortest path wraps.
            if ((z & 1LL) != (v & 1LL)) {
                ll r = (z - n + v) / 2;
                ll s = v - r;
                give(n - r, n - s);
            }

            // Both are on the wrapped side; the split is unique for v=3,4.
            if (v == 3 || v == 4) {
                give(n - 1, n - v + 1);
            }

            ll z3 = ask(n - c);
            if (z3 == v) {
                give(0, n - v);
            }
            ll r = (v - z3) / 2;
            ll s = (v + z3) / 2;
            give(n - r, n - s);
        }

        // Mixed suffix, extended by the pair {0,v}.
        if (z == v) {
            ll t = mixed_binary(v, c, v, 0);
            give(t, (t + n - v) % n);
        }

        // Ambiguous between mixed t=0 and a non-wrapping wrapped-side pair.
        if (z == Z) {
            ll z3 = ask(n - c);
            if (z3 == v) {
                give(0, n - v);
            }
            ll r = (v - z3) / 2;
            ll s = (v + z3) / 2;
            give(n - r, n - s);
        }

        // Strictly monotone middle part of the mixed family.
        ll t = (v + 2 * c - z) / 2;
        give(t, (t + n - v) % n);
    }

    // Use coordinates y=h-x (mod n), so the small sum is e=n-v.
    ll e = n - v;
    ll c = e / 2;
    ll d = n - e;
    ll T = e + c - h - 1;

    ll z = ask(h - c);

    // Both transmitters are on the positive side in the new coordinates.
    if (z < e) {
        ll a = e - 1;
        ll r = (a - z) / 2;
        ll s = (a + z) / 2;
        give(norm(h - r), norm(h - s));
    }

    // Mixed family, prefix interval.
    if (T >= 0 && z == d) {
        ll t = mixed_binary(e, 0, T, 1);
        ll q = (t + n - e) % n;
        give(norm(h - t), norm(h - q));
    }

    bool wrapped_side = ((z & 1LL) != (e & 1LL)) || (z > d);

    if (wrapped_side) {
        ll b = e + 1;
        ll r, s;

        if ((z & 1LL) == (e & 1LL)) {
            // One shortest path wraps, so the response determines the split.
            r = (z - n + b) / 2;
            s = b - r;
        } else if (e <= 3) {
            // The only possible split is {1,e}.
            r = 1;
            s = e;
        } else {
            ll z3 = ask(h + c);
            r = (b - z3) / 2;
            s = (b + z3) / 2;
        }

        give(norm(h - (n - r)), norm(h - (n - s)));
    }

    // Mixed family, suffix interval.
    if (z == e) {
        ll t = mixed_binary(e, c, e - 1, 1);
        ll q = (t + n - e) % n;
        give(norm(h - t), norm(h - q));
    }

    // Strictly monotone middle part of the mixed family.
    ll t = (e + 2 * c - z) / 2;
    ll q = (t + n - e) % n;
    give(norm(h - t), norm(h - q));
}
