#include <bits/stdc++.h>
using namespace std;

using ll = long long;

static ll xorUpTo(ll x) {
    if (x <= 0) return 0;
    switch (x & 3LL) {
        case 0: return x;
        case 1: return 1;
        case 2: return x + 1;
        default: return 0;
    }
}

// Returns the XOR of stolen numbers in [l, r].
static ll ask(ll l, ll r) {
    cout << "xor " << l << ' ' << r << '\n' << flush;
    ll v;
    if (!(cin >> v)) exit(0);
    if (v == -1) exit(0);
    return v ^ xorUpTo(r) ^ xorUpTo(l - 1);
}

static void printAnswer(ll a, ll b, ll c) {
    cout << "ans " << a << ' ' << b << ' ' << c << '\n' << flush;
}

// The two stolen numbers lie in [L, L + 2^s - 1], and their XOR is p.
static pair<ll, ll> solvePair(ll L, int s, ll p, ll n) {
    int d = 63 - __builtin_clzll((unsigned long long)p);

    while (s > 1) {
        if (s == d + 1) {
            ll half = 1LL << d;
            ll l = max(1LL, L);
            ll r = L + half - 1;
            ll v = ask(l, r);
            return {v, p ^ v};
        }

        ll half = 1LL << (s - 1);
        ll lowerEnd = L + half - 1;

        // The interval is truncated by n, so both numbers are in its lower part.
        if (lowerEnd >= n) {
            --s;
            continue;
        }

        ll l = max(1LL, L);
        ll v = ask(l, lowerEnd);

        if (v == 0) {
            L += half;
        } else if (v != p) {
            return {v, p ^ v};
        }
        --s;
    }

    // Both numbers are the two elements of this interval.
    return {L, L + 1};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ll n;
    if (!(cin >> n)) return 0;

    if (n == 3) {
        printAnswer(1, 2, 3);
        return 0;
    }

    // For small n, keep all thefts consistent with the first answer and
    // choose subsequent interval queries greedily.
    if (n <= 120) {
        ll total = ask(1, n);
        vector<array<ll, 3>> candidates;

        for (ll a = 1; a <= n; ++a) {
            for (ll b = a + 1; b <= n; ++b) {
                for (ll c = b + 1; c <= n; ++c) {
                    if ((a ^ b ^ c) == total) {
                        candidates.push_back({a, b, c});
                    }
                }
            }
        }

        auto signature = [](const array<ll, 3>& t, ll l, ll r) -> ll {
            ll v = 0;
            for (ll x : t) {
                if (l <= x && x <= r) v ^= x;
            }
            return v;
        };

        while (candidates.size() > 1) {
            ll bestL = 1, bestR = n;
            ll bestMax = LLONG_MAX;
            ll bestSum = LLONG_MAX;

            for (ll l = 1; l <= n; ++l) {
                for (ll r = l; r <= n; ++r) {
                    ll cnt[256] = {};
                    ll mx = 0;
                    ll sum = 0;

                    for (const auto& t : candidates) {
                        ll y = signature(t, l, r);
                        ll z = ++cnt[y];
                        mx = max(mx, z);
                        sum += z;
                    }

                    if (mx < bestMax || (mx == bestMax && sum < bestSum)) {
                        bestMax = mx;
                        bestSum = sum;
                        bestL = l;
                        bestR = r;
                    }
                }
            }

            ll response = ask(bestL, bestR);
            vector<array<ll, 3>> next;
            next.reserve(candidates.size());

            for (const auto& t : candidates) {
                if (signature(t, bestL, bestR) == response) {
                    next.push_back(t);
                }
            }

            candidates.swap(next);
        }

        const auto& t = candidates[0];
        printAnswer(t[0], t[1], t[2]);
        return 0;
    }

    ll total = ask(1, n);
    ll L = 0;
    int h = 60; // Current dyadic block is [L, L + 2^h - 1].

    if (total == 0) {
        while (true) {
            ll lowerEnd = L + (1LL << (h - 1)) - 1;

            // All actual books of this block are in its lower half.
            if (lowerEnd >= n) {
                --h;
                continue;
            }

            ll l = max(1LL, L);
            ll y = ask(l, lowerEnd);

            if (y == 0) {
                // Three numbers with XOR zero cannot all lie in the upper
                // half while the block starts at zero.
                --h;
                continue;
            }

            ll boundary = L + (1LL << (h - 1));
            ll singleton = y;
            ll pairL;
            int pairSize = h - 1;

            if (singleton < boundary) {
                pairL = boundary;
            } else {
                pairL = L;
            }

            auto [u, v] = solvePair(pairL, pairSize, singleton, n);
            printAnswer(singleton, u, v);
            return 0;
        }
    }

    while (true) {
        ll lowerEnd = L + (1LL << (h - 1)) - 1;

        if (lowerEnd >= n) {
            --h;
            continue;
        }

        ll l = max(1LL, L);
        ll y = ask(l, lowerEnd);
        ll z = total ^ y;

        if (y == 0) {
            L += 1LL << (h - 1);
            --h;
            continue;
        }

        if (y == total) {
            --h;
            continue;
        }

        ll threshold = 1LL << (h - 1);
        ll singleton;
        ll pairL;
        int pairSize = h - 1;

        // A pair contained in one half has XOR below threshold.
        if (z >= threshold) {
            singleton = z;
            pairL = L;
        } else {
            singleton = y;
            pairL = L + threshold;
        }

        ll pairXor = total ^ singleton;
        auto [u, v] = solvePair(pairL, pairSize, pairXor, n);
        printAnswer(singleton, u, v);
        return 0;
    }
}
