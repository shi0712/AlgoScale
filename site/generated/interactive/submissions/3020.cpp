#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

ll invC2(ll v) {
    if (v < 0) return -1;
    ll d = 1 + 8 * v;
    ll s = sqrtl((long double)d);
    while (s * s > d) --s;
    while ((s + 1) * (s + 1) <= d) ++s;
    if (s * s != d) return -1;
    ll n1 = (1 + s) / 2;
    ll n2 = (1 - s) / 2;
    if (n1 >= 0 && n1 * (n1 - 1) / 2 == v) return n1;
    if (n2 >= 0 && n2 * (n2 - 1) / 2 == v) return n2;
    return -1;
}

ll query(ll l, ll r) {
    cout << "? " << l << " " << r << endl;
    ll res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    return res;
}

bool solveA(ll T, ll f, ll g, ll x, ll n, ll &i, ll &j, ll &k) {
    ll p = invC2(f);
    if (p < 0) return false;
    ll num = 2 * (T - g);
    ll den = p - 1;
    if (den <= 0) return false;
    if (num % den != 0) return false;
    ll val = num / den;
    if ((val - (p - 2)) % 2 != 0) return false;
    ll r = (val - (p - 2)) / 2;
    if (r < 1) return false;
    ll a = p + r - 1;
    ll rem = T - a * (a - 1) / 2;
    if (rem < 0) return false;
    ll b = invC2(rem);
    if (b < 0) return false;
    i = x - p + 1;
    j = i + a;
    k = j + b - 1;
    if (i < 1 || a <= 1 || k > n) return false;
    if (!(i <= x && x <= j - 1)) return false;
    if (f != p * (p - 1) / 2) return false;
    if (g != (a - p + 1) * (a - p) / 2 + b * (b - 1) / 2) return false;
    if (T != a * (a - 1) / 2 + b * (b - 1) / 2) return false;
    return true;
}

bool solveB(ll T, ll f, ll g, ll x, ll n, ll &i, ll &j, ll &k) {
    ll r = invC2(g);
    if (r < 0) return false;
    ll num = 2 * (T - f);
    ll den = r - 1;
    if (den <= 0) return false;
    if (num % den != 0) return false;
    ll val = num / den;
    if ((val - (r - 2)) % 2 != 0) return false;
    ll q = (val - (r - 2)) / 2;
    if (q < 1) return false;
    ll b = q + r - 1;
    ll rem = T - b * (b - 1) / 2;
    if (rem < 0) return false;
    ll a = invC2(rem);
    if (a < 0) return false;
    j = x - q + 1;
    i = j - a;
    k = j + b - 1;
    if (i < 1 || a <= 1 || k > n) return false;
    if (!(j <= x && x <= k)) return false;
    if (g != r * (r - 1) / 2) return false;
    if (f != a * (a - 1) / 2 + q * (q - 1) / 2) return false;
    if (T != a * (a - 1) / 2 + b * (b - 1) / 2) return false;
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ll n;
    if (!(cin >> n)) return 0;

    ll T = query(1, n);

    if (T == 1) {
        ll lo = 1, hi = n;
        while (lo < hi) {
            ll mid = (lo + hi) / 2;
            ll f = query(1, mid);
            if (f > 0) hi = mid;
            else lo = mid + 1;
        }
        ll i = lo - 1;
        ll j = i + 2;
        ll k = j;
        cout << "! " << i << " " << j << " " << k << endl;
        return 0;
    }

    // T > 1
    ll lo = 1, hi = n;
    ll x = -1, f = -1;
    while (lo <= hi) {
        ll mid = (lo + hi) / 2;
        ll q = query(1, mid);
        if (q == 0) {
            lo = mid + 1;
        } else if (q == T) {
            hi = mid - 1;
        } else {
            x = mid;
            f = q;
            break;
        }
    }

    if (x == -1) {
        // fallback: binary search for i
        lo = 1; hi = n;
        while (lo < hi) {
            ll mid = (lo + hi) / 2;
            ll q = query(1, mid);
            if (q > 0) hi = mid;
            else lo = mid + 1;
        }
        ll i = lo - 1;
        ll U = query(i + 1, n);
        ll a = T - U + 1;
        ll Cb = T - a * (a - 1) / 2;
        ll b = invC2(Cb);
        ll j = i + a;
        ll k = j + b - 1;
        cout << "! " << i << " " << j << " " << k << endl;
        return 0;
    }

    ll g = query(x, n);

    ll ai, aj, ak, bi, bj, bk;
    bool okA = solveA(T, f, g, x, n, ai, aj, ak);
    bool okB = solveB(T, f, g, x, n, bi, bj, bk);

    ll i = -1, j = -1, k = -1;

    if (okA && okB) {
        if (ai == bi && aj == bj && ak == bk) {
            i = ai; j = aj; k = ak;
        } else {
            ll h = query(1, x - 1);
            ll d = f - h;
            bool okA2 = false, okB2 = false;
            if (ai <= x && x <= aj - 1) {
                if (d == x - ai) okA2 = true;
            } else if (aj <= x && x <= ak) {
                if (d == x - aj) okA2 = true;
            }
            if (bi <= x && x <= bj - 1) {
                if (d == x - bi) okB2 = true;
            } else if (bj <= x && x <= bk) {
                if (d == x - bj) okB2 = true;
            }
            if (okA2 && !okB2) {
                i = ai; j = aj; k = ak;
            } else if (okB2 && !okA2) {
                i = bi; j = bj; k = bk;
            } else {
                // fallback
                lo = 1; hi = n;
                while (lo < hi) {
                    ll mid = (lo + hi) / 2;
                    ll q = query(1, mid);
                    if (q > 0) hi = mid;
                    else lo = mid + 1;
                }
                i = lo - 1;
                ll U = query(i + 1, n);
                ll a = T - U + 1;
                ll Cb = T - a * (a - 1) / 2;
                ll b = invC2(Cb);
                j = i + a;
                k = j + b - 1;
            }
        }
    } else if (okA) {
        i = ai; j = aj; k = ak;
    } else if (okB) {
        i = bi; j = bj; k = bk;
    } else {
        // fallback
        lo = 1; hi = n;
        while (lo < hi) {
            ll mid = (lo + hi) / 2;
            ll q = query(1, mid);
            if (q > 0) hi = mid;
            else lo = mid + 1;
        }
        i = lo - 1;
        ll U = query(i + 1, n);
        ll a = T - U + 1;
        ll Cb = T - a * (a - 1) / 2;
        ll b = invC2(Cb);
        j = i + a;
        k = j + b - 1;
    }

    cout << "! " << i << " " << j << " " << k << endl;
    return 0;
}
