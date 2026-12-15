#include <bits/stdc++.h>
using namespace std;

struct Fenwick {
    int n;
    int topbit;
    vector<int> bit;

    explicit Fenwick(int n_) : n(n_), topbit(1), bit(n_ + 1, 0) {
        while ((topbit << 1) <= n) topbit <<= 1;
    }
    // Initially the represented array consists of all ones.
    void initOnes() {
        for (int i = 1; i <= n; ++i) bit[i] = i & -i;
    }
    void add(int idx, int val) {
        for (; idx <= n; idx += idx & -idx) bit[idx] += val;
    }
    int prefixSum(int idx) const {
        int res = 0;
        for (; idx > 0; idx -= idx & -idx) res += bit[idx];
        return res;
    }
    int rangeSum(int l, int r) const {
        if (l > r) return 0;
        return prefixSum(r) - prefixSum(l - 1);
    }
    // Smallest index with prefix sum >= target; 1 <= target <= total sum.
    int kth(int target) const {
        int idx = 0;
        for (int step = topbit; step; step >>= 1) {
            int nxt = idx + step;
            if (nxt <= n && bit[nxt] < target) {
                idx = nxt;
                target -= bit[nxt];
            }
        }
        return idx + 1;
    }
};

struct Node {
    int l, r;
    int lc, rc;
    int initZero;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, t;
    if (!(cin >> n >> t)) return 0;

    Fenwick nonflip(n);
    nonflip.initOnes();

    vector<Node> tree;
    tree.reserve(2 * n + 5);
    tree.push_back({1, n, -1, -1, 0});

    auto ask = [&](int l, int r) -> int {
        cout << "? " << l << ' ' << r << '\n';
        cout.flush();
        int res;
        if (!(cin >> res) || res < 0) exit(0);
        return res;
    };

    bool rootInitialized = false;

    // Recent k values are used to detect slowly moving/sequential targets,
    // where spatially balanced splits reuse more cached work.
    const int HIST = 8;
    const int CLOSE = 4;
    deque<int> history;

    auto findK = [&](int k, bool candidateMode) -> int {
        int u = 0;
        while (true) {
            int l = tree[u].l;
            int r = tree[u].r;
            int len = r - l + 1;
            int iz = tree[u].initZero;
            int U = len - iz; // number of initial ones in this interval

            if (U == 0) {
                // Entire interval was initially zero: current zeros are
                // exactly the not-yet-flipped positions.
                int base = nonflip.prefixSum(l - 1);
                return nonflip.kth(base + k);
            }

            if (tree[u].lc != -1) {
                int lc = tree[u].lc;
                int mid = tree[lc].r;
                int lenL = mid - l + 1;
                int nonflipL = nonflip.rangeSum(l, mid);
                int flipsL = lenL - nonflipL;
                int zL = tree[lc].initZero - flipsL;
                if (k <= zL) {
                    u = lc;
                } else {
                    k -= zL;
                    u = tree[u].rc;
                }
                continue;
            }

            int p;
            if (candidateMode) {
                // In the sequence of non-flipped positions, the target's
                // index is in [k, k+U]. Split near the midpoint of that range.
                int jmid = k + U / 2;
                int base = nonflip.prefixSum(l - 1);
                p = nonflip.kth(base + jmid);
            } else {
                p = l + len / 2 - 1;
            }
            if (p < l) p = l;
            if (p >= r) p = r - 1;
            if (l == r) return l; // unreachable for a valid query, safety only

            int lenL = p - l + 1;
            int sumL = ask(l, p);
            int nonflipL = nonflip.rangeSum(l, p);
            int flipsL = lenL - nonflipL;
            int initialOnesL = sumL - flipsL;
            int izL = lenL - initialOnesL;
            int izR = iz - izL;

            int lc = (int)tree.size();
            tree.push_back({l, p, -1, -1, izL});
            int rc = (int)tree.size();
            tree.push_back({p + 1, r, -1, -1, izR});
            tree[u].lc = lc;
            tree[u].rc = rc;

            int zL = lenL - sumL;
            if (k <= zL) {
                u = lc;
            } else {
                k -= zL;
                u = rc;
            }
        }
    };

    for (int round = 0; round < t; ++round) {
        int k;
        if (!(cin >> k)) return 0;

        if (!rootInitialized) {
            int totalOnes = ask(1, n);
            tree[0].initZero = n - totalOnes;
            rootInitialized = true;
        }

        bool sequential = false;
        for (int prev : history) {
            if (abs(prev - k) <= CLOSE) {
                sequential = true;
                break;
            }
        }
        bool candidateMode = !sequential;

        int x = findK(k, candidateMode);
        cout << "! " << x << '\n';
        cout.flush();

        nonflip.add(x, -1);

        history.push_back(k);
        if ((int)history.size() > HIST) history.pop_front();
    }

    return 0;
}
