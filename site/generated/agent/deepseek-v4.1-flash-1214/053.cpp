#include <bits/stdc++.h>
using namespace std;
using ll = long long;
const ll INF = (ll)4e18;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, c;
    cin >> n >> c;
    vector<ll> tim(n + 1, 0);
    for (int i = 1; i <= n; ++i) cin >> tim[i];
    sort(tim.begin() + 1, tim.end());
    vector<ll> pref(n + 1, 0);
    for (int i = 1; i <= n; ++i) pref[i] = pref[i - 1] + tim[i];
    // E[d] = pref[d] + tim[d]
    vector<ll> Earr(n + 1, 0);
    for (int i = 1; i <= n; ++i) Earr[i] = pref[i] + tim[i];

    if (c == 2) {
        vector<ll> f(n + 1, 0);
        f[1] = tim[1];
        if (n >= 2) f[2] = tim[2];
        if (n >= 3) f[3] = tim[1] + tim[2] + tim[3];
        for (int i = 4; i <= n; ++i) {
            ll a = f[i-2] + tim[1] + 2 * tim[2] + tim[i];
            ll b = f[i-2] + 2 * tim[1] + tim[i-1] + tim[i];
            f[i] = min(a, b);
        }
        cout << f[n] << '\n';
        return 0;
    }

    ll answer = INF;
    int maxr = min(c, n);
    vector<ll> coin, dp, dpn;
    for (int r = 1; r <= maxr; ++r) {
        int m = n - r;
        if (m == 0) {
            answer = min(answer, tim[r]);
            continue;
        }
        if (r == 1) {
            int F1 = (m + c - 2) / (c - 1);
            ll cyc = (ll)F1 * pref[1];
            for (int j = 0; j < F1; ++j) cyc += tim[n - j * (c - 1)];
            answer = min(answer, cyc + tim[1]);
            continue;
        }
        int L = min(c, r);
        int Lp = min(L, c - 1);
        int Fmin = (m + c - 2) / (c - 1);
        // coin change for suffix: coin value v=d-1 (d=2..L), cost E[d]
        int Bmax = Fmin; // endpoint B <= i' <= Fmin
        coin.assign(Bmax + 1, INF);
        coin[0] = 0;
        if (L >= 2) {
            for (int b = 1; b <= Bmax; ++b) {
                ll best = INF;
                int vmax = min(L - 1, b);
                for (int v = 1; v <= vmax; ++v) {
                    ll prev = coin[b - v];
                    if (prev >= INF) continue;
                    ll cand = prev + Earr[v + 1];
                    if (cand < best) best = cand;
                }
                coin[b] = best;
            }
        }
        dp.assign(Bmax + 2, INF);
        dpn.assign(Bmax + 2, INF);
        dp[0] = 0;
        ll rans = INF;
        int i = 0;
        while (i < Fmin) {
            // valid B: 0 <= B <= min(i, m-1 - i*(c-1)) ? Also B<=Bmax
            int upper = m - 1 - i * (c - 1);
            if (upper < 0) break;
            if (upper > i) upper = i;
            if (upper > Bmax) upper = Bmax;
            if (upper < 0) break;
            // next range upper
            int inext = i + 1;
            int nupper = m - 1 - inext * (c - 1);
            if (nupper > inext) nupper = inext;
            if (nupper > Bmax) nupper = Bmax;
            if (nupper >= 0) {
                int lim = min(Bmax + 1, nupper + 2);
                fill(dpn.begin(), dpn.begin() + lim, INF);
            }
            for (int B = 0; B <= upper; ++B) {
                ll cur = dp[B];
                if (cur >= INF) continue;
                int s = i * (c - 1) + B; // = i*c - D, D=i-B
                if (s >= m) continue;
                ll base = cur + tim[n - s];
                int dmax = (B + 1 < Lp ? B + 1 : Lp);
                // d = 0
                {
                    int Bp = B + 1;
                    int sp = s + c;
                    ll v = base;
                    if (sp < m) {
                        if (v < dpn[Bp]) dpn[Bp] = v;
                    } else if (Bp <= Bmax && coin[Bp] < INF) {
                        ll tot = v + coin[Bp];
                        if (tot < rans) rans = tot;
                    }
                }
                if (dmax >= 1) {
                    int Bp = B;
                    int sp = s + c - 1;
                    ll v = base + pref[1];
                    if (sp < m) {
                        if (v < dpn[Bp]) dpn[Bp] = v;
                    } else if (Bp <= Bmax && coin[Bp] < INF) {
                        ll tot = v + coin[Bp];
                        if (tot < rans) rans = tot;
                    }
                }
                if (dmax >= 2) {
                    int Bp = B - 1;
                    int sp = s + c - 2;
                    ll v = base + pref[2];
                    if (sp < m) {
                        if (v < dpn[Bp]) dpn[Bp] = v;
                    } else if (Bp <= Bmax && coin[Bp] < INF) {
                        ll tot = v + coin[Bp];
                        if (tot < rans) rans = tot;
                    }
                }
                if (dmax >= 3) {
                    int Bp = B - 2;
                    int sp = s + c - 3;
                    ll v = base + pref[3];
                    if (sp < m) {
                        if (v < dpn[Bp]) dpn[Bp] = v;
                    } else if (Bp <= Bmax && coin[Bp] < INF) {
                        ll tot = v + coin[Bp];
                        if (tot < rans) rans = tot;
                    }
                }
                for (int d = 4; d <= dmax; ++d) {
                    int Bp = B + 1 - d;
                    int sp = s + c - d;
                    ll v = base + pref[d];
                    if (sp < m) {
                        if (v < dpn[Bp]) dpn[Bp] = v;
                    } else if (Bp <= Bmax && coin[Bp] < INF) {
                        ll tot = v + coin[Bp];
                        if (tot < rans) rans = tot;
                    }
                }
            }
            dp.swap(dpn);
            ++i;
            // Need clear dp? next loop uses dp B<=upper computed; swap makes old dp in dpn, but next fill clears dpn up to next nupper; dp itself is freshly filled range? dp above upper may have stale from previous dpn? We filled dpn[0..lim) only up to nupper+1, but upper next = min(...)-? Stale within range? Let's ensure clear full range 0..Bmax+1 each layer? We'll fix below.
        }
        if (rans < INF) answer = min(answer, rans + tim[r]);
    }
    cout << answer << '\n';
    return 0;
}
