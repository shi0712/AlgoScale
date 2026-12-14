#include <bits/stdc++.h>
using namespace std;

class SegmentTree {
    static constexpr int NEG = -1000000000;
    int n;
    vector<int> mx, lazy;

    void apply(int node, int delta) {
        mx[node] += delta;
        lazy[node] += delta;
    }

    void push(int node) {
        if (lazy[node] != 0) {
            apply(node * 2, lazy[node]);
            apply(node * 2 + 1, lazy[node]);
            lazy[node] = 0;
        }
    }

    void pointSet(int node, int l, int r, int pos, int value) {
        if (l == r) {
            mx[node] = value;
            lazy[node] = 0;
            return;
        }
        push(node);
        int mid = (l + r) / 2;
        if (pos <= mid) {
            pointSet(node * 2, l, mid, pos, value);
        } else {
            pointSet(node * 2 + 1, mid + 1, r, pos, value);
        }
        mx[node] = max(mx[node * 2], mx[node * 2 + 1]);
    }

    void rangeAdd(int node, int l, int r, int ql, int qr, int delta) {
        if (qr < l || r < ql) return;
        if (ql <= l && r <= qr) {
            apply(node, delta);
            return;
        }
        push(node);
        int mid = (l + r) / 2;
        rangeAdd(node * 2, l, mid, ql, qr, delta);
        rangeAdd(node * 2 + 1, mid + 1, r, ql, qr, delta);
        mx[node] = max(mx[node * 2], mx[node * 2 + 1]);
    }

    int queryPoint(int node, int l, int r, int pos) {
        if (l == r) return mx[node];
        push(node);
        int mid = (l + r) / 2;
        if (pos <= mid) return queryPoint(node * 2, l, mid, pos);
        return queryPoint(node * 2 + 1, mid + 1, r, pos);
    }

    int findFirst(int node, int l, int r, int value) {
        if (mx[node] < value) return -1;
        if (l == r) return l;
        push(node);
        int mid = (l + r) / 2;
        if (mx[node * 2] >= value) {
            return findFirst(node * 2, l, mid, value);
        }
        return findFirst(node * 2 + 1, mid + 1, r, value);
    }

public:
    explicit SegmentTree(int n_) : n(n_) {
        mx.assign(4 * (n + 1) + 5, NEG);
        lazy.assign(4 * (n + 1) + 5, 0);
    }

    void pointSet(int pos, int value) {
        pointSet(1, 0, n, pos, value);
    }

    void rangeAdd(int l, int r, int delta) {
        if (l > r) return;
        rangeAdd(1, 0, n, l, r, delta);
    }

    int queryPoint(int pos) {
        return queryPoint(1, 0, n, pos);
    }

    int findFirst(int value) {
        return findFirst(1, 0, n, value);
    }
};

class Fenwick {
    int n;
    vector<int> bit;

public:
    explicit Fenwick(int n_) : n(n_), bit(n_ + 1, 0) {
        // Initially every position is available, so every array value is 1.
        for (int i = 1; i <= n; ++i) {
            bit[i] = i & -i;
        }
    }

    void add(int index, int delta) {
        for (int i = index; i <= n; i += i & -i) {
            bit[i] += delta;
        }
    }

    int sum(int index) const {
        int result = 0;
        for (int i = index; i > 0; i -= i & -i) {
            result += bit[i];
        }
        return result;
    }

    // Returns the smallest position whose prefix sum is at least k.
    int kth(int k) const {
        int index = 0;
        int highestPower = 1;
        while ((highestPower << 1) <= n) highestPower <<= 1;

        for (int step = highestPower; step > 0; step >>= 1) {
            int next = index + step;
            if (next <= n && bit[next] < k) {
                index = next;
                k -= bit[next];
            }
        }
        return index + 1;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, t;
    if (!(cin >> n >> t)) return 0;

    SegmentTree seg(n);
    Fenwick available(n);

    set<int> knownPivots;
    knownPivots.insert(0);
    seg.pointSet(0, 0);

    for (int round = 0; round < t; ++round) {
        int k;
        cin >> k;
        if (k < 0) return 0;

        int answer = -1;

        while (true) {
            int hiPivot = seg.findFirst(k);

            int lo;
            int hi;
            bool hiKnown;

            if (hiPivot != -1) {
                auto it = knownPivots.lower_bound(hiPivot);
                --it;
                lo = *it;
                hi = hiPivot;
                hiKnown = true;
            } else {
                lo = *knownPivots.rbegin();
                hi = n;
                hiKnown = false;
            }

            int prefixLo = seg.queryPoint(lo);
            int needed = k - prefixLo;
            int availableBeforeLo = available.sum(lo);

            long long lowRank = static_cast<long long>(availableBeforeLo) + needed;
            long long highRank;

            if (hiKnown) {
                int prefixHi = seg.queryPoint(hi);
                int zerosInInterval = prefixHi - prefixLo;
                int availableToHi = available.sum(hi);
                highRank = static_cast<long long>(availableToHi)
                         - (zerosInInterval - needed);
            } else {
                highRank = available.sum(n);
            }

            if (lowRank == highRank) {
                answer = available.kth(static_cast<int>(lowRank));
                break;
            }

            int middleRank = static_cast<int>((lowRank + highRank) / 2);
            int probe = available.kth(middleRank);

            cout << "? 1 " << probe << '\n';
            cout.flush();

            int ones;
            cin >> ones;
            if (ones < 0) return 0;

            int currentZerosPrefix = probe - ones;

            seg.pointSet(probe, currentZerosPrefix);
            knownPivots.insert(probe);
        }

        // At the answer position, the current prefix zero count is exactly k.
        seg.pointSet(answer, k);
        knownPivots.insert(answer);

        // The position immediately before the answer has prefix count k - 1.
        if (answer - 1 >= 0) {
            seg.pointSet(answer - 1, k - 1);
            knownPivots.insert(answer - 1);
        }

        cout << "! " << answer << '\n';
        cout.flush();

        // Delete the guessed zero and update all cached prefix counts.
        available.add(answer, -1);
        seg.rangeAdd(answer, n, -1);
    }

    return 0;
}
