#include <bits/stdc++.h>
using namespace std;

struct FastInput {
    static constexpr int SZ = 1 << 20;
    char buf[SZ];
    int pos = 0, len = 0;

    inline char getChar() {
        if (pos == len) {
            len = (int)fread(buf, 1, SZ, stdin);
            pos = 0;
            if (len == 0) return 0;
        }
        return buf[pos++];
    }

    int readInt() {
        char c = getChar();
        while (c && c <= ' ') c = getChar();
        int x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return x;
    }
};

int main() {
    FastInput in;
    int n = in.readInt();
    int P = in.readInt();
    int Q = in.readInt();

    vector<int> h(n);
    vector<int> freq;
    int H = 0;
    long long totalHalvingOperations = 0;

    for (int i = 0; i < n; ++i) {
        h[i] = in.readInt();
        H = max(H, h[i]);
        if (h[i] > 0) {
            totalHalvingOperations += 32 - __builtin_clz((unsigned)h[i]);
        }
    }

    // If all mountains can be reduced to zero using halvings alone.
    if (totalHalvingOperations <= Q) {
        cout << 0 << '\n';
        return 0;
    }

    freq.assign(H + 1, 0);
    for (int x : h) ++freq[x];

    // sq[x] = floor(sqrt(x)).
    vector<uint16_t> sq(H + 1);
    int a = 0;
    for (int x = 0; x <= H; ++x) {
        while (1LL * (a + 1) * (a + 1) <= x) ++a;
        sq[x] = (uint16_t)a;
    }

    constexpr int MAXA = 1414; // floor(sqrt(2e6))
    constexpr int MAXP = 6;    // at most 5 useful square roots

    int A = sq[H];
    static int roots[MAXP][MAXA + 1];
    for (int x = 0; x <= A; ++x) roots[0][x] = x;
    for (int k = 1; k < MAXP; ++k) {
        for (int x = 0; x <= A; ++x) {
            roots[k][x] = sq[roots[k - 1][x]];
        }
    }

    // F(mu) = min sum(height + mu * number_of_halvings),
    // subject to using at most P square roots.
    auto evaluate = [&](int mu) -> long long {
        vector<int> c0(H + 1);

        if (P == 0) {
            c0[0] = 0;
            long long base = 0;
            for (int x = 1; x <= H; ++x) {
                c0[x] = min(x, mu + c0[x >> 1]);
                if (freq[x]) base += 1LL * freq[x] * c0[x];
            }
            return base;
        }

        int smallSize = (A + 1) * MAXP;
        vector<int> small(smallSize);

        // small[a*MAXP+k]:
        // minimum of final_height + mu*q starting from height a,
        // after k additional square roots and q halvings.
        for (int x = 0; x <= A; ++x) {
            for (int k = 0; k < MAXP; ++k) {
                int cur = roots[k][x];
                int best = cur;
                int q = 0;
                while (cur > 0) {
                    cur >>= 1;
                    ++q;
                    best = min(best, cur + mu * q);
                }
                small[x * MAXP + k] = best;
            }
        }

        static vector<int> head1, mark, next1, rem;
        static int evalId = 0;

        if ((int)head1.size() != H + 1) {
            head1.resize(H + 1);
            mark.assign(H + 1, 0);
            next1.resize(H + 1);
            rem.resize(H + 1);
        }

        ++evalId;

        long long base = 0;
        int maxGain = 0;
        c0[0] = 0;

        for (int x = 1; x <= H; ++x) {
            // Either no halving, or halve once and solve for x/2.
            c0[x] = min(x, mu + c0[x >> 1]);

            int f = freq[x];
            if (f == 0) continue;

            base += 1LL * f * c0[x];

            int root = sq[x];
            int gain = c0[x] - small[root * MAXP];
            maxGain = max(maxGain, gain);

            if (gain > 0) {
                if (mark[gain] != evalId) {
                    mark[gain] = evalId;
                    head1[gain] = -1;
                }
                next1[x] = head1[gain];
                head1[gain] = x;
                rem[x] = f;
            }
        }

        if (maxGain == 0) return base;

        // Higher-level marginal gains depend only on root = floor(sqrt(h)).
        // A source (root,l) represents the gain of the l-th square root,
        // where l >= 2.
        int sourceCount = (A + 1) * MAXP;
        vector<int> headHigh(MAXP * (A + 1));
        vector<int> nextHigh(sourceCount);
        vector<int> avail(sourceCount);
        vector<uint8_t> linked(sourceCount);

        for (int l = 0; l < MAXP; ++l) {
            fill(headHigh.begin() + l * (A + 1),
                 headHigh.begin() + (l + 1) * (A + 1), -1);
        }
        fill(avail.begin(), avail.end(), 0);
        fill(linked.begin(), linked.end(), 0);

        auto addHigh = [&](int root, int level, int count) {
            if (level >= MAXP || count == 0) return;

            int idx = root * MAXP;
            int gain = small[idx + level - 2] - small[idx + level - 1];
            if (gain <= 0) return;

            int id = root * MAXP + level;
            if (!linked[id]) {
                linked[id] = 1;
                int bucket = level * (A + 1) + gain;
                nextHigh[id] = headHigh[bucket];
                headHigh[bucket] = id;
            }
            avail[id] += count;
        };

        long long totalGain = 0;
        int left = P;

        // Select the P largest marginal gains.
        for (int gain = maxGain; gain >= 1 && left > 0; --gain) {
            // First square roots: their gains depend on the original height.
            if (mark[gain] == evalId) {
                for (int x = head1[gain]; x != -1 && left > 0; x = next1[x]) {
                    int take = min(rem[x], left);
                    if (take == 0) continue;

                    rem[x] -= take;
                    left -= take;
                    totalGain += 1LL * gain * take;

                    // Unlock second-square-root gains.
                    addHigh(sq[x], 2, take);
                }
            }

            if (left == 0) break;

            // Later gains are at most A.
            if (gain <= A) {
                // Increasing level order handles gains tied at the same value.
                for (int level = 2; level < MAXP && left > 0; ++level) {
                    int bucket = level * (A + 1) + gain;
                    int id = headHigh[bucket];
                    headHigh[bucket] = -1;

                    while (id != -1 && left > 0) {
                        int take = min(avail[id], left);
                        if (take > 0) {
                            avail[id] -= take;
                            left -= take;
                            totalGain += 1LL * gain * take;

                            int root = id / MAXP;
                            addHigh(root, level + 1, take);
                        }
                        id = nextHigh[id];
                    }
                }
            }
        }

        return base - totalGain;
    };

    // No halving can have marginal benefit above ceil(H/2).
    int hi = (H + 1) / 2;
    vector<long long> cache(hi + 1, LLONG_MIN);

    auto dualValue = [&](int mu) -> long long {
        if (cache[mu] == LLONG_MIN) {
            cache[mu] = evaluate(mu) - 1LL * mu * Q;
        }
        return cache[mu];
    };

    if (Q == 0) {
        cout << dualValue(hi) << '\n';
        return 0;
    }

    // F(mu) - mu*Q is concave in mu.
    int lo = 0;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (dualValue(mid) <= dualValue(mid + 1)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    cout << dualValue(lo) << '\n';
    return 0;
}
