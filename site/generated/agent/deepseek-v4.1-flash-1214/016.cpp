#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static const ll INF = (1LL << 60);

struct Curves {
    vector<ll> W, U, P;
    ll totalSign = 0;
};

// Process one subsequence: specificColor is the non-blue color in it.
static Curves buildCurves(const string& s, const vector<int>& col,
                          int C, int specificColor) {
    int n = (int)s.size();
    Curves res;
    res.W.assign(C + 1, -INF);
    res.U.assign(C + 1, INF);
    res.P.assign(C + 1, -INF);

    ll totalNon = 0;
    for (int i = 0; i < n; ++i)
        if (col[i] == specificColor) ++totalNon;

    // empty prefix (m=0)
    res.W[0] = max(res.W[0], 0LL);
    res.P[0] = max(res.P[0], 0LL);
    res.U[0] = min(res.U[0], totalNon);

    int m = 0;
    ll g = 0, G = 0;
    for (int i = 0; i < n; ++i) {
        int ci = col[i];
        if (ci == specificColor) {
            ++g;
            G += (s[i] == '(' ? 1 : -1);
        } else if (ci == 2) {
            ++m;
        } else {
            continue;
        }
        ll parity = (g + m) & 1LL;
        res.W[m] = max(res.W[m], parity - G);
        res.P[m] = max(res.P[m], parity - g);
        res.U[m] = min(res.U[m], totalNon - g - parity);
    }
    res.totalSign = G;
    return res;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    string s;
    cin >> s;
    vector<int> col(n);
    for (int i = 0; i < n; ++i) cin >> col[i];

    int C = 0, cntGray = 0, cntLime = 0;
    for (int i = 0; i < n; ++i) {
        if (col[i] == 2) ++C;
        else if (col[i] == 1) ++cntGray;
        else ++cntLime;
    }
    // A = gray + blue, B = lime + blue
    if ((cntGray + C) % 2 != 0 || (cntLime + C) % 2 != 0) {
        cout << -1 << '\n';
        return 0;
    }

    Curves A = buildCurves(s, col, C, 1); // gray specific
    Curves B = buildCurves(s, col, C, 0); // lime specific

    vector<ll> Am(C + 1), Bm(C + 1), Pm(C + 1), qm(C + 1), Om(C + 1, 0);

    // A_m and B_m
    {
        ll cur = -INF;
        for (int m = 0; m <= C; ++m) {
            ll a = (A.W[m] + m) / 2;
            cur = max(cur, a);
            Am[m] = cur;
        }
        cur = -INF;
        for (int m = 0; m <= C; ++m) {
            ll b = (B.W[m] + m) / 2;
            cur = max(cur, b);
            Bm[m] = cur;
        }
    }
    // P_m = prefix max of max(pA, pB, 0)
    {
        ll cur = 0;
        for (int m = 0; m <= C; ++m) {
            ll pA = (A.P[m] + m) / 2;
            ll pB = (B.P[m] + m) / 2;
            cur = max({cur, pA, pB, 0LL});
            Pm[m] = cur;
        }
    }
    // q_m = (min(UA,UB) + C - m)/2
    for (int m = 0; m <= C; ++m) {
        ll ua = min(A.U[m], B.U[m]);
        ll num = ua + C - m;
        if (num < 0 || (num & 1LL)) { cout << -1 << '\n'; return 0; }
        qm[m] = num / 2;
    }
    // O_m cheap blue '(' count in prefix of blue positions
    {
        int m = 0;
        for (int i = 0; i < n; ++i) {
            if (col[i] == 2) {
                ++m;
                Om[m] = Om[m - 1] + (s[i] == '(' ? 1 : 0);
            }
        }
    }

    ll Pc = Pm[C], Ac = Am[C], Bc = Bm[C];
    ll needA = -INF, needB = -INF, Kmax = INF;
    ll UP = -INF, UAc = -INF, UBc = -INF, H = INF;
    for (int m = 0; m <= C; ++m) {
        needA = max(needA, Am[m] - m);
        needB = max(needB, Bm[m] - m);
        Kmax = min(Kmax, (ll)m + qm[m]);
        UP = max(UP, Pm[m] - Om[m]);
        UAc = max(UAc, Am[m] - Om[m]);
        UBc = max(UBc, Bm[m] - Om[m]);
        H = min(H, qm[m] + Om[m]);
    }

    if (Pc > Kmax) {
        cout << -1 << '\n';
        return 0;
    }

    ll loA = max({0LL, needA, Ac - Kmax});
    ll hiA = Ac;
    ll loB = max({0LL, needB, Bc - Kmax});
    ll hiB = Bc;
    if (loA > hiA || loB > hiB) {
        cout << -1 << '\n';
        return 0;
    }

    ll C0 = Om[C] + (A.totalSign + B.totalSign) / 2 - C;
    ll UP0 = max(0LL, UP);

    auto eval = [&](ll eA, ll eB) -> ll {
        ll k = max({Pc, Ac - eA, Bc - eB});
        ll M = max({UP0, UAc - eA, UBc - eB, k - H});
        return 2 * eA + 2 * eB + k + 2 * M;
    };

    auto bestB = [&](ll eA) -> ll {
        ll l = loB, r = hiB;
        while (r - l > 8) {
            ll m1 = l + (r - l) / 3;
            ll m2 = r - (r - l) / 3;
            if (eval(eA, m1) <= eval(eA, m2)) r = m2;
            else l = m1;
        }
        ll res = INF;
        for (ll x = l; x <= r; ++x) res = min(res, eval(eA, x));
        return res;
    };

    ll best = INF;
    {
        ll l = loA, r = hiA;
        while (r - l > 8) {
            ll m1 = l + (r - l) / 3;
            ll m2 = r - (r - l) / 3;
            if (bestB(m1) <= bestB(m2)) r = m2;
            else l = m1;
        }
        for (ll x = l; x <= r; ++x) best = min(best, bestB(x));
    }

    cout << C0 + best << '\n';
    return 0;
}
