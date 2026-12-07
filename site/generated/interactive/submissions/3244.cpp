#include <bits/stdc++.h>
using namespace std;

using ll = long long;

static int ceilLog2Width(ll w) {
    // ceil(log2(w + 1)), for w >= 1
    ll need = w + 1;
    int h = 0;
    ll p = 1;
    while (p < need) {
        p <<= 1;
        ++h;
    }
    return h;
}

// Estimated cost when B >= U.  Midpoint queries halve the interval;
// surplus money above U pays for several consecutive failures.
static ll halvingEstimate(ll B, ll L, ll U) {
    if (U <= L) return 0;
    ll w = U - L;
    int h = ceilLog2Width(w);

    ll s = (B - U) / L;
    if (s > h) s = h;

    ll best = LLONG_MAX;
    for (int k = 0; k <= h; ++k) {
        ll cur = s + k;
        ll rem = max(0LL, (ll)h - cur);
        ll later = (rem + cur) / (cur + 1);
        best = min(best, (ll)k + later);
    }
    return (ll)h + best;
}

// Approximate remaining number of operations.
static ll estimate(ll B, ll L, ll U) {
    if (U <= L) return 0;

    if (L == 0) {
        return 1 + estimate(B + 1, 1, U);
    }

    if (B >= U) {
        return halvingEstimate(B, L, U);
    }

    // Option 1: use guaranteed successful operations to reach B >= U.
    ll t = (U - B + L - 1) / L;
    ll raised = B + t * L;
    ll topCost = t + halvingEstimate(raised, L, U);

    if (B <= L) return topCost;

    // Option 2: risk the whole balance, doubling both balance and lower bound
    // on success.  On failure the new upper bound is B-1.
    ll failU = B - 1;
    ll failCost = 0;
    if (failU > L) {
        ll tf = (failU + L - 1) / L;
        failCost = tf + halvingEstimate(tf * L, L, failU);
    }

    ll successCost = estimate(2 * B, B, U);
    ll riskCost = 1 + max(failCost, successCost);

    return min(topCost, riskCost);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    const ll LIMIT = 100000000000000LL;
    ll B = 1;
    ll L = 0;
    ll U = LIMIT;

    int consecutiveTopups = 0;
    int queryCount = 0;

    auto sendQuery = [&](ll x) -> int {
        cout << "? " << x << '\n' << flush;
        ++queryCount;

        string response;
        if (!(cin >> response)) exit(0);

        if (response == "Fired!") exit(0);
        if (response == "Lucky!") return 1;
        if (response == "Fraudster!") return -1;
        exit(0);
    };

    while (L < U) {
        if (U - L == 1) {
            while (B < U) {
                ll x = L;
                int r = sendQuery(x);
                if (r > 0) B += x;
                else {
                    B -= x;
                    U = x - 1;
                }
            }
            ll x = U;
            int r = sendQuery(x);
            if (r > 0) {
                L = x;
                B += x;
            } else {
                B -= x;
                U = x - 1;
            }
            continue;
        }

        ll low = L + 1;
        ll high = min(B, U);
        bool riskAvailable = (low <= high);

        ll bestCost = LLONG_MAX;
        ll bestSum = LLONG_MAX;
        int bestType = -1; // 0 = guaranteed top-up, 1 = risky query
        ll bestX = -1;

        auto considerRisk = [&](ll x) {
            if (x < low || x > high) return;

            ll f = estimate(B - x, L, x - 1);
            ll s = estimate(B + x, x, U);
            ll cost = 1 + max(f, s);
            ll sum = f + s;

            bool better = false;
            if (bestType == -1 || cost < bestCost) {
                better = true;
            } else if (cost == bestCost) {
                if (sum < bestSum) {
                    better = true;
                } else if (sum == bestSum) {
                    if (bestType == 0) better = true;
                    else if (x > bestX) better = true;
                }
            }

            if (better) {
                bestCost = cost;
                bestSum = sum;
                bestType = 1;
                bestX = x;
            }
        };

        // Safety fallback: never let the heuristic delay progress indefinitely.
        if (queryCount >= 180) {
            if (!riskAvailable) {
                ll x = L;
                int r = sendQuery(x);
                if (r > 0) {
                    B += x;
                    ++consecutiveTopups;
                } else {
                    B -= x;
                    U = x - 1;
                    consecutiveTopups = 0;
                }
                continue;
            }

            ll x;
            if (B >= U) x = L + (U - L) / 2;
            else x = B;

            int r = sendQuery(x);
            consecutiveTopups = 0;
            if (r > 0) {
                B += x;
                L = x;
            } else {
                B -= x;
                U = x - 1;
            }
            continue;
        }

        if (L > 0 && !(riskAvailable && consecutiveTopups >= 16)) {
            ll nextEst = estimate(B + L, L, U);
            ll cost = 1 + nextEst;
            ll sum = nextEst;

            bool better = false;
            if (bestType == -1 || cost < bestCost) {
                better = true;
            } else if (cost == bestCost) {
                if (sum < bestSum) better = true;
                else if (sum == bestSum && bestType == 1) better = true;
            }

            if (better) {
                bestCost = cost;
                bestSum = sum;
                bestType = 0;
                bestX = L;
            }
        }

        if (riskAvailable) {
            // The failure estimate increases with x, while the success
            // estimate decreases.  Locate their crossing point.
            ll lo = low, hi = high;
            while (lo < hi) {
                ll mid = lo + (hi - lo) / 2;
                ll f = estimate(B - mid, L, mid - 1);
                ll s = estimate(B + mid, mid, U);
                if (f <= s) hi = mid;
                else lo = mid + 1;
            }
            ll cross = lo;

            vector<ll> candidates;
            candidates.reserve(80);
            candidates.push_back(low);
            candidates.push_back(high);
            candidates.push_back(cross);
            candidates.push_back(cross - 1);
            candidates.push_back(cross + 1);
            candidates.push_back(B);
            candidates.push_back(L + (U - L) / 2);
            candidates.push_back(L + (U - L) / 3);
            candidates.push_back(L + 2 * (U - L) / 3);

            for (int i = 0; i <= 24; ++i) {
                candidates.push_back(low + (high - low) * i / 24);
            }

            if (high - low <= 200) {
                for (ll x = low; x <= high; ++x) candidates.push_back(x);
            }

            sort(candidates.begin(), candidates.end());
            candidates.erase(unique(candidates.begin(), candidates.end()),
                             candidates.end());
            for (ll x : candidates) considerRisk(x);
        }

        if (bestType == -1) {
            // This should only be reachable in a degenerate state.
            if (L > 0) {
                bestType = 0;
                bestX = L;
            } else {
                bestType = 1;
                bestX = 1;
            }
        }

        ll x = bestX;
        int r = sendQuery(x);

        if (bestType == 0) {
            if (r > 0) {
                B += x;
                ++consecutiveTopups;
            } else {
                B -= x;
                U = x - 1;
                consecutiveTopups = 0;
            }
        } else {
            consecutiveTopups = 0;
            if (r > 0) {
                B += x;
                L = x;
            } else {
                B -= x;
                U = x - 1;
            }
        }
    }

    cout << "! " << L << '\n' << flush;
    return 0;
}
