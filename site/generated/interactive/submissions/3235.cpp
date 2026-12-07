#include <bits/stdc++.h>
using namespace std;

using ll = long long;

ll N, X0, Y0, MMAX;

bool ask(ll x, ll y) {
    cout << "? " << x << ' ' << y << '\n' << flush;
    string s;
    if (!(cin >> s)) exit(0);
    if (s == "-1") exit(0);
    return s == "true";
}

ll oddCeil(ll x) {
    if (x & 1LL) return x;
    return x + 1;
}

// First non-red distance in the chosen horizontal direction.
// U is an upper bound, and all queried distances are smaller than U.
ll firstHorizontalRun(bool toRight, ll U) {
    ll lowerA = 1;          // lower bound for the run length
    ll lowerM = 3;          // lower bound for M
    ll lo = 0;              // known red distance
    ll hi = U;              // run length is at most hi

    while (true) {
        ll t = lowerA + lowerM - 1;
        if (t >= hi) break;

        ll x = toRight ? X0 + t : X0 - t;
        if (ask(x, Y0)) {
            lo = t;
            lowerA = t + 1;
            lowerM = oddCeil(max(3LL, lowerA));
        } else {
            hi = t;
            break;
        }
    }

    while (hi - lo > 1) {
        ll mid = (lo + hi) / 2;
        ll x = toRight ? X0 + mid : X0 - mid;
        if (ask(x, Y0)) lo = mid;
        else hi = mid;
    }
    return hi;
}

// Find the other horizontal run.  Since M is odd, the two run lengths
// have the same parity, and their sum is M+1.
ll secondHorizontalRun(ll first, bool toRight, ll U) {
    ll lowerM = oddCeil(max(3LL, first));

    ll A = max(1LL, lowerM + 1 - first);
    if ((A & 1LL) != (first & 1LL)) ++A;

    ll hi = U;
    if ((hi & 1LL) != (first & 1LL)) --hi;

    while (true) {
        ll t = A + lowerM - 1;
        if (t >= hi) break;

        ll x = toRight ? X0 + t : X0 - t;
        if (ask(x, Y0)) {
            A = t + 2;
            lowerM = oddCeil(max({3LL, first, first + A - 1}));
        } else {
            hi = t;
            break;
        }
    }

    while (A < hi) {
        ll count = (hi - A) / 2 + 1;
        ll mid = A + ((count - 1) / 2) * 2;
        ll x = toRight ? X0 + mid : X0 - mid;
        if (ask(x, Y0)) A = mid + 2;
        else hi = mid;
    }
    return A;
}

// With M known, find the first non-red distance vertically.
ll knownMVerticalRun(bool upward, ll M, ll sentinel) {
    ll lo = 0;
    ll hi = min(M, sentinel);

    while (hi - lo > 1) {
        ll mid = (lo + hi) / 2;
        ll y = upward ? Y0 + mid : Y0 - mid;
        if (ask(X0, y)) lo = mid;
        else hi = mid;
    }
    return hi;
}

struct Candidate {
    ll cx, cy;
};

struct Query {
    ll x, y;
    int mask;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N >> X0 >> Y0)) return 0;

    MMAX = N / 5;
    if ((MMAX & 1LL) == 0) --MMAX;

    ll Uleft = min(X0, MMAX);
    ll Uright = min(N - X0 + 1, MMAX);

    ll a, b; // right and left red-run lengths
    if (Uright <= Uleft) {
        a = firstHorizontalRun(true, Uright);
        ll secondU = min(Uleft, MMAX + 1 - a);
        b = secondHorizontalRun(a, false, secondU);
    } else {
        b = firstHorizontalRun(false, Uleft);
        ll secondU = min(Uright, MMAX + 1 - b);
        a = secondHorizontalRun(b, true, secondU);
    }

    ll M = a + b - 1;
    ll u = b - 1; // horizontal offset inside the red square

    ll upSentinel = N - Y0 + 1;
    ll downSentinel = Y0;

    ll v; // vertical offset inside the red square
    if (min(M, upSentinel) <= min(M, downSentinel)) {
        ll d = knownMVerticalRun(true, M, upSentinel);
        v = M - d;
    } else {
        ll e = knownMVerticalRun(false, M, downSentinel);
        v = e - 1;
    }

    ll H = (5 * M - 1) / 2;
    vector<Candidate> candidates;

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if ((i + j) & 1) continue;

            ll lx = X0 - (ll)i * M - u;
            ll ly = Y0 - (ll)j * M - v;

            if (lx < 1 || ly < 1) continue;
            if (lx + 5 * M - 1 > N || ly + 5 * M - 1 > N) continue;

            candidates.push_back({lx + H, ly + H});
        }
    }

    int n = (int)candidates.size();
    int full = (1 << n) - 1;

    if (n == 1) {
        cout << "! " << candidates[0].cx << ' ' << candidates[0].cy << '\n' << flush;
        return 0;
    }

    vector<ll> xs, ys;
    auto addCoord = [&](vector<ll>& vec, ll z) {
        if (1 <= z && z <= N) vec.push_back(z);
    };

    for (int t = -4; t <= 5; ++t) {
        ll zx = X0 - u + (ll)t * M;
        addCoord(xs, zx - 1);
        addCoord(xs, zx);
        addCoord(xs, zx + 1);

        ll zy = Y0 - v + (ll)t * M;
        addCoord(ys, zy - 1);
        addCoord(ys, zy);
        addCoord(ys, zy + 1);
    }

    addCoord(xs, 1);
    addCoord(xs, N);
    addCoord(xs, X0);
    addCoord(ys, 1);
    addCoord(ys, N);
    addCoord(ys, Y0);

    sort(xs.begin(), xs.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());
    sort(ys.begin(), ys.end());
    ys.erase(unique(ys.begin(), ys.end()), ys.end());

    vector<Query> queries;
    vector<int> seen(1 << n, -1);

    for (ll x : xs) {
        for (ll y : ys) {
            int mask = 0;

            for (int k = 0; k < n; ++k) {
                // Recover this candidate's board position from its center.
                ll lx = candidates[k].cx - H;
                ll ly = candidates[k].cy - H;

                if (x < lx || y < ly) continue;
                if (x > lx + 5 * M - 1 || y > ly + 5 * M - 1) continue;

                ll ix = (x - lx) / M;
                ll iy = (y - ly) / M;
                if (((ix + iy) & 1LL) == 0) mask |= (1 << k);
            }

            if (mask == 0 || mask == full) continue;
            if (seen[mask] == -1) {
                seen[mask] = (int)queries.size();
                queries.push_back({x, y, mask});
            }
        }
    }

    vector<int> memo(1 << n, -1);
    vector<int> choice(1 << n, -1);

    function<int(int)> solve = [&](int S) -> int {
        if ((S & (S - 1)) == 0) return 0;
        if (memo[S] != -1) return memo[S];

        int best = 100;
        int bestBalance = 1000;
        int bestIndex = -1;

        for (int qi = 0; qi < (int)queries.size(); ++qi) {
            int A = S & queries[qi].mask;
            if (A == 0 || A == S) continue;
            int B = S ^ A;

            int da = solve(A);
            int db = solve(B);
            int cost = 1 + max(da, db);
            int balance = abs(__builtin_popcount((unsigned)A) -
                              __builtin_popcount((unsigned)B));

            if (cost < best || (cost == best && balance < bestBalance)) {
                best = cost;
                bestBalance = balance;
                bestIndex = qi;
            }
        }

        memo[S] = best;
        choice[S] = bestIndex;
        return best;
    };

    solve(full);

    int S = full;
    while ((S & (S - 1)) != 0) {
        int qi = choice[S];
        if (qi < 1 && qi != 0) {
            // This should not occur for valid instances.
            break;
        }

        bool result = ask(queries[qi].x, queries[qi].y);
        if (result) S &= queries[qi].mask;
        else S &= ~queries[qi].mask;
    }

    int index = __builtin_ctz((unsigned)S);
    cout << "! " << candidates[index].cx << ' ' << candidates[index].cy << '\n' << flush;
    return 0;
}
