#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using ull = unsigned long long;

static ll n;

static ull query(ll l, ll r) {
    cout << "xor " << l << ' ' << r << '\n' << flush;

    ll response;
    if (!(cin >> response) || response == -1) exit(0);
    return static_cast<ull>(response);
}

[[noreturn]] static void answer(ull a, ull b, ull c) {
    cout << "ans " << a << ' ' << b << ' ' << c << '\n' << flush;
    exit(0);
}

static int bitLength(ull x) {
    return x == 0 ? 0 : 64 - __builtin_clzll(x);
}

struct Triple {
    ull a, b, c;
};

static int stateId(int ta, int tb, int tc, int eab, int ebc, int positiveA) {
    return ta
         | (tb << 1)
         | (tc << 2)
         | (eab << 3)
         | (ebc << 4)
         | (positiveA << 5);
}

static bool findUniqueTriple(ull total, Triple &result) {
    array<vector<Triple>, 64> current, next;
    current[stateId(1, 1, 1, 1, 1, 0)].push_back({0, 0, 0});

    for (int bit = 59; bit >= 0; --bit) {
        for (auto &v : next) v.clear();

        int nb = (static_cast<ull>(n) >> bit) & 1ULL;
        int sb = (total >> bit) & 1ULL;

        for (int id = 0; id < 64; ++id) {
            if (current[id].empty()) continue;

            int ta = id & 1;
            int tb = (id >> 1) & 1;
            int tc = (id >> 2) & 1;
            int eab = (id >> 3) & 1;
            int ebc = (id >> 4) & 1;
            int positiveA = (id >> 5) & 1;

            for (const Triple &prefix : current[id]) {
                for (int xa = 0; xa <= 1; ++xa) {
                    for (int xb = 0; xb <= 1; ++xb) {
                        int xc = xa ^ xb ^ sb;

                        if (ta && xa > nb) continue;
                        if (tb && xb > nb) continue;
                        if (tc && xc > nb) continue;

                        if (eab && xa > xb) continue;
                        if (ebc && xb > xc) continue;

                        int nta = ta && (xa == nb);
                        int ntb = tb && (xb == nb);
                        int ntc = tc && (xc == nb);
                        int neab = eab && (xa == xb);
                        int nebc = ebc && (xb == xc);
                        int npositiveA = positiveA || xa;

                        int nid = stateId(nta, ntb, ntc, neab, nebc, npositiveA);
                        if (next[nid].size() >= 2) continue;

                        Triple candidate = prefix;
                        if (xa) candidate.a |= 1ULL << bit;
                        if (xb) candidate.b |= 1ULL << bit;
                        if (xc) candidate.c |= 1ULL << bit;
                        next[nid].push_back(candidate);
                    }
                }
            }
        }

        current.swap(next);
    }

    vector<Triple> valid;
    for (int id = 0; id < 64 && valid.size() < 2; ++id) {
        int eab = (id >> 3) & 1;
        int ebc = (id >> 4) & 1;
        int positiveA = (id >> 5) & 1;

        if (eab || ebc || !positiveA) continue;

        for (const Triple &candidate : current[id]) {
            valid.push_back(candidate);
            if (valid.size() == 2) break;
        }
    }

    if (valid.size() == 1) {
        result = valid[0];
        return true;
    }
    return false;
}

static void solveNonzero(ull total) {
    ll lo = 1, hi = n;

    while (lo < hi) {
        ll mid = lo + (hi - lo) / 2;
        ull value = query(1, mid);

        if (value == 0) {
            lo = mid + 1;
            continue;
        }
        if (value == total) {
            hi = mid;
            continue;
        }

        bool canBeA =
            static_cast<ull>(lo) <= value &&
            value <= static_cast<ull>(mid);

        ull possibleC = total ^ value;
        bool canBeAB =
            static_cast<ull>(mid) < possibleC &&
            possibleC <= static_cast<ull>(hi);

        if (canBeA && canBeAB) {
            ull singleton = query(static_cast<ll>(value),
                                  static_cast<ll>(value));
            if (singleton == value) {
                canBeAB = false;
            } else {
                canBeA = false;
            }
        }

        if (canBeA) {
            ull a = value;
            ll left = mid + 1;
            ll right = hi - 1;

            while (left < right) {
                ll m = left + (right - left) / 2;
                ull prefix = query(1, m);

                if (prefix == a) {
                    left = m + 1;
                } else if (prefix == total) {
                    right = m - 1;
                } else {
                    ull b = prefix ^ a;
                    ull c = total ^ prefix;
                    answer(a, b, c);
                }
            }

            ull b = static_cast<ull>(left);
            ull c = total ^ a ^ b;
            answer(a, b, c);
        }

        ull ab = value;
        ull c = possibleC;
        ll left = lo;
        ll right = mid - 1;

        while (left < right) {
            ll m = left + (right - left) / 2;
            ull prefix = query(1, m);

            if (prefix == 0) {
                left = m + 1;
            } else if (prefix == ab) {
                right = m - 1;
            } else {
                ull a = prefix;
                ull b = ab ^ a;
                answer(a, b, c);
            }
        }

        ull a = static_cast<ull>(left);
        ull b = ab ^ a;
        answer(a, b, c);
    }

    exit(0);
}

static bool alive[62][62];
static int prefixCount[62][62];

static int rectangleCount(int p1, int p2, int q1, int q2, int maxBit) {
    p1 = max(p1, 1);
    q1 = max(q1, 1);
    p2 = min(p2, maxBit);
    q2 = min(q2, maxBit);

    if (p1 > p2 || q1 > q2) return 0;

    return prefixCount[p2][q2]
         - prefixCount[p1 - 1][q2]
         - prefixCount[p2][q1 - 1]
         + prefixCount[p1 - 1][q1 - 1];
}

static void solveZero() {
    int maxBit = 0;
    while (maxBit + 1 <= 60 &&
           (1ULL << (maxBit + 1)) <= static_cast<ull>(n)) {
        ++maxBit;
    }

    vector<pair<int, int>> states;
    memset(alive, 0, sizeof(alive));

    for (int q = 1; q <= maxBit; ++q) {
        for (int p = 1; p <= q; ++p) {
            ull minimumC = (1ULL << q) + (1ULL << (p - 1));
            if (minimumC <= static_cast<ull>(n)) {
                alive[p][q] = true;
                states.emplace_back(p, q);
            }
        }
    }

    ull a = 0;

    while (a == 0) {
        memset(prefixCount, 0, sizeof(prefixCount));

        for (int p = 1; p <= maxBit; ++p) {
            for (int q = 1; q <= maxBit; ++q) {
                prefixCount[p][q] =
                    static_cast<int>(alive[p][q]) +
                    prefixCount[p - 1][q] +
                    prefixCount[p][q - 1] -
                    prefixCount[p - 1][q - 1];
            }
        }

        int bestI = -1, bestJ = -1, bestCovered = -1;

        for (int i = 0; i <= maxBit; ++i) {
            for (int j = i + 1; j <= maxBit + 1; ++j) {
                int covered = 0;
                covered += rectangleCount(1, i, i, j - 1, maxBit);
                covered += rectangleCount(i + 1, j, j, maxBit, maxBit);

                if (covered > bestCovered ||
                    (covered == bestCovered && bestI != -1 &&
                     j - i < bestJ - bestI)) {
                    bestCovered = covered;
                    bestI = i;
                    bestJ = j;
                }
            }
        }

        ll left = static_cast<ll>(1ULL << bestI);
        ll right;
        if (bestJ == maxBit + 1) {
            right = n;
        } else {
            right = static_cast<ll>((1ULL << bestJ) - 1);
        }

        ull value = query(left, right);
        vector<pair<int, int>> nextStates;

        if (value != 0) {
            a = value;
            int actualP = bitLength(a);

            for (auto [p, q] : states) {
                bool containsI = p <= bestI && bestI <= q;
                bool containsJ = p <= bestJ && bestJ <= q;

                if (p == actualP &&
                    (containsI != containsJ) &&
                    (1ULL << q) + a <= static_cast<ull>(n)) {
                    nextStates.emplace_back(p, q);
                }
            }

            states.swap(nextStates);
            break;
        }

        for (auto [p, q] : states) {
            bool containsI = p <= bestI && bestI <= q;
            bool containsJ = p <= bestJ && bestJ <= q;

            if (containsI == containsJ) {
                nextStates.emplace_back(p, q);
            }
        }

        states.swap(nextStates);
        memset(alive, 0, sizeof(alive));
        for (auto [p, q] : states) alive[p][q] = true;
    }

    int lowQ = maxBit + 1;
    int highQ = 0;

    for (auto [p, q] : states) {
        lowQ = min(lowQ, q);
        highQ = max(highQ, q);
    }

    ll left = static_cast<ll>(1ULL << lowQ);
    ll right = n;

    if (highQ + 1 <= 60) {
        ull upper = (1ULL << (highQ + 1)) - 1;
        right = static_cast<ll>(min(upper, static_cast<ull>(n)));
    }

    while (left < right) {
        ll mid = left + (right - left) / 2;
        ull prefix = query(1, mid);

        if (prefix == a) {
            left = mid + 1;
        } else if (prefix == 0) {
            right = mid - 1;
        } else {
            ull c = prefix;
            ull b = a ^ c;
            answer(a, b, c);
        }
    }

    ull b = static_cast<ull>(left);
    ull c = a ^ b;
    answer(a, b, c);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (n == 3) answer(1, 2, 3);

    ull total = query(1, n);

    Triple unique{};
    if (findUniqueTriple(total, unique)) {
        answer(unique.a, unique.b, unique.c);
    }

    if (total != 0) {
        solveNonzero(total);
    } else {
        solveZero();
    }
}
