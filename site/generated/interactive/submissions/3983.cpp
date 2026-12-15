// Interactive solution for "Flatten or Concatenate".
//
// Theory (verified by brute force on the operation model):
//   Every element of the hidden array a is a power of two and the total sum is a
//   power of two S = 2^K (flatten keeps sums, concatenate doubles them).
//   The blocks form a dyadic partition of [0,S): every block of size 2^j starts at
//   a multiple of 2^j.  Hence S >= n and the answer M = max(a) satisfies
//         M >= S/n  (rounded up to a power of two)  =>  M >= 2^(K - floor(log2 n))
//         M <= S - n + 1                             =>  M <= 2^(floor(log2(S-n+1)))
//   So, after one query for S, the answer is one of the powers of two in
//   [2^e_lo, 2^e_hi]; if that range is a single value we are done immediately.
//
//   Otherwise we run a best-first search over ranges of block indices.  For a
//   range holding m blocks with known sum x and known start value A we keep the
//   upper bound  ub = min(x-(m-1), largest aligned dyadic block inside [A,A+x)) .
//   A range can only hide a block larger than the current best `best` if it can
//   hold a block of size >= 2*best, which requires excess x-m >= 2*best-1 and an
//   aligned 2*best-block inside [A,A+x); otherwise the range is dropped.
//   Splitting a range in the middle costs one query and is great for localising a
//   concentrated large block; "peeling" two adjacent blocks costs one query and
//   yields their exact maximum (a sum of two powers of two determines the larger
//   one), which is the efficient way to clear dense stretches of small blocks.
#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
typedef __int128 lll;

static int n;

static ll query(int l, int r) {
    cout << "? " << l << " " << r << "\n" << flush;
    ll v;
    if (!(cin >> v)) exit(0);   // stream closed
    if (v == -1) exit(0);       // judge asked us to stop
    return v;
}

static inline int flog2(ll x) { return 63 - __builtin_clzll((unsigned long long)x); }

// Largest power-of-two aligned block fully contained in the value interval [A, A+x).
static ll alignedMax(ll A, ll x) {
    for (int j = 47; j >= 0; --j) {
        ll sz = 1LL << j;
        if (sz > x) continue;
        ll p = ((A + sz - 1) / sz) * sz;   // first multiple of sz at/after A
        if (p + sz <= A + x) return sz;
    }
    return 1;
}

// s is the sum of exactly two blocks (both powers of two).
// Returns the exact value of the larger of the two.
static inline ll pairMax(ll s) {
    if ((s & (s - 1)) == 0) return s >> 1;   // both blocks equal
    return 1LL << flog2(s);                  // the two distinct bits of s
}

struct Range {
    ll ub;
    int l, r;
    ll x, A;
};
struct Cmp {
    bool operator()(const Range& a, const Range& b) const { return a.ub < b.ub; }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    ll S = query(1, n);          // total sum, a power of two
    int K = flog2(S);
    ll E = S - n;                // total "excess" over all-ones
    int e_lo = max(0, K - flog2((ll)n));
    int e_hi = min(K, flog2(E + 1));
    if (e_lo >= e_hi) {          // answer is uniquely determined
        cout << "! " << (1LL << e_lo) << "\n" << flush;
        return 0;
    }

    ll best = 1LL << e_lo;       // guaranteed lower bound on the answer
    ll cap = 1LL << e_hi;        // guaranteed upper bound on the answer

    priority_queue<Range, vector<Range>, Cmp> pq;

    auto push = [&](int l, int r, ll x, ll A) {
        if (l > r) return;
        ll m = (ll)(r - l + 1);
        ll ub = min(x - (m - 1), alignedMax(A, x));
        ub = min(ub, cap);
        pq.push({ub, l, r, x, A});
    };

    push(1, n, S, 0);

    while (!pq.empty()) {
        if ((lll)2 * best > (lll)cap) break;  // answer must equal best
        Range cur = pq.top();
        pq.pop();
        int l = cur.l, r = cur.r;
        ll x = cur.x, A = cur.A;
        ll m = (ll)(r - l + 1);

        if (m == 1) {                        // single block: value is x
            if (x > best) best = x;
            continue;
        }
        if (m == 2) {                        // sum of two blocks determines the larger
            ll pm = pairMax(x);
            if (pm > best) best = pm;
            continue;
        }
        // Free resolutions from the binary representation of the sum.
        if ((ll)__builtin_popcountll((unsigned long long)x) == m) {
            // m powers of two with popcount m are exactly the set bits of x
            ll hi = 1LL << flog2(x);
            if (hi > best) best = hi;
            continue;
        }
        if (m == 3 && (x & (x - 1)) == 0) {
            // three powers of two summing to a power of two: x/2, x/4, x/4
            if ((x >> 1) > best) best = x >> 1;
            continue;
        }

        // pruning: can this range contain a block >= 2*best ?
        if (x - m + 1 < 2 * best) continue;              // not enough excess
        if (alignedMax(A, x) < 2 * best) continue;       // no aligned slot big enough

        bool peel = ((lll)x >= (lll)m * (lll)best);      // dense vs. concentrated
        if (peel) {
            ll s = query(l, l + 1);
            ll pm = pairMax(s);
            if (pm > best) best = pm;
            push(l + 2, r, x - s, A + s);
        } else {
            int mid = l + (r - l) / 2;
            ll left = query(l, mid);
            push(l, mid, left, A);
            push(mid + 1, r, x - left, A + left);
        }
    }

    cout << "! " << best << "\n" << flush;
    return 0;
}
