// Steadily Growing Steam
//
// Pick disjoint sets S, T (at most k cards doubled, t_i -> 2t_i) with equal
// point sums, maximizing sum of v_i over S u T.
//
// Facts used:
//  * The objective depends only on the *set* of used cards: neither the side
//    (S/T) nor which used cards get doubled changes the value.
//  * Hence for every type t (t in [1,13]) the used cards of that type can be
//    taken to be the c_t most valuable ones, and the roles (+t, -t, +2t, -2t)
//    can be permuted freely among those c_t cards.
//  * Process cards ordered by (type ascending, value descending).  For any
//    feasible assignment the roles inside each type block can be reordered
//    (1-D Steinitz greedy) so the running balance deviates by at most 2*t from
//    the range of the block's two boundary balances.  At a type boundary only
//    a small balance is ever needed: achievable balance sets are arithmetic
//    progressions (step = gcd of the side's weights), and the smallest
//    compatible meeting point of the two sides is at most lcm(a,b) <= 12*13,
//    so |balance| <= 512 is a safe cap.
//  * The minimum number of doublings needed to balance any multiset of these
//    cards is a small constant (exhaustive search gives <= 7), so a budget cap
//    of 26 loses nothing.
//
// DP: dp[j][b] = max value, cost j, current balance b.
//     Per card (v, t): skip, +t, -t, +2t (cost 1), -2t (cost 1).
// Complexity: O(n * (K+1) * (2B+1)).
#include <bits/stdc++.h>
using namespace std;

int main() {
    int n, k;
    if (scanf("%d %d", &n, &k) != 2) return 0;
    vector<pair<int, long long>> cards; // (t, v)
    cards.reserve(n);
    for (int i = 0; i < n; i++) {
        long long v;
        int t;
        if (scanf("%lld %d", &v, &t) != 2) return 0;
        cards.push_back({t, v});
    }

    // Order: type ascending, within a type value descending.
    sort(cards.begin(), cards.end(),
         [](const pair<int, long long>& a, const pair<int, long long>& b) {
             if (a.first != b.first) return a.first < b.first;
             return a.second > b.second;
         });

    const int K = min(k, 26);        // doubling-budget cap
    const int B = 512;               // balance cap: |balance| <= B
    const int PAD = 28;              // guards the +-2t shifts
    const int L = 2 * (B + PAD) + 1; // row length (includes padding)
    const int OFF = B + PAD;         // index of balance 0
    const int W = 2 * B + 1;         // number of valid slots
    const int LO = PAD, HI = PAD + W - 1;
    const long long NEG = -(1LL << 60);

    vector<long long> dp((size_t)(K + 1) * L, NEG);
    vector<long long> ndp((size_t)(K + 1) * L, NEG);
    for (int j = 0; j <= K; j++) {
        fill(dp.begin() + (size_t)j * L + LO, dp.begin() + (size_t)j * L + LO + W, NEG);
        fill(ndp.begin() + (size_t)j * L + LO, ndp.begin() + (size_t)j * L + LO + W, NEG);
    }
    dp[OFF] = 0;

    for (const auto& c : cards) {
        const int t = c.first;
        const long long v = c.second;
        const int t2 = 2 * t;
        for (int j = 0; j <= K; j++) {
            const long long* cur = &dp[(size_t)j * L];
            const long long* prev = (j > 0) ? &dp[(size_t)(j - 1) * L] : nullptr;
            long long* out = &ndp[(size_t)j * L];
            for (int i = LO; i <= HI; i++) {
                long long best = cur[i];
                long long x = cur[i - t];
                if (x != NEG) { x += v; if (x > best) best = x; }
                x = cur[i + t];
                if (x != NEG) { x += v; if (x > best) best = x; }
                if (prev) {
                    x = prev[i - t2];
                    if (x != NEG) { x += v; if (x > best) best = x; }
                    x = prev[i + t2];
                    if (x != NEG) { x += v; if (x > best) best = x; }
                }
                out[i] = best;
            }
        }
        dp.swap(ndp);
    }

    long long ans = 0;
    for (int j = 0; j <= K; j++) ans = max(ans, dp[(size_t)j * L + OFF]);
    printf("%lld\n", ans);
    return 0;
}
