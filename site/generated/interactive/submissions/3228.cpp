#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

struct Node {
    int l, r;
    int64 sum, lo, hi;
};

struct Compare {
    bool operator()(const Node& a, const Node& b) const {
        if (a.hi != b.hi) return a.hi < b.hi;
        if (a.lo != b.lo) return a.lo < b.lo;
        return (a.r - a.l) > (b.r - b.l);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    cout << "? 1 " << n << '\n' << flush;
    int64 total;
    if (!(cin >> total) || total == -1) return 0;

    constexpr int64 MAX_VALUE = (1LL << 30);

    auto bounds = [&](int64 sum, int len) -> pair<int64, int64> {
        int64 averageCeil = (sum + len - 1) / len;
        int64 lo = 1;
        while (lo < averageCeil) lo <<= 1;

        int64 x = sum - len + 1;
        int64 hi = 1LL << (63 - __builtin_clzll(static_cast<unsigned long long>(x)));
        if (hi > MAX_VALUE) hi = MAX_VALUE;
        return {lo, hi};
    };

    priority_queue<Node, vector<Node>, Compare> pq;
    int64 best = 0;

    auto addNode = [&](int l, int r, int64 sum) {
        int len = r - l + 1;
        auto [lo, hi] = bounds(sum, len);

        if (lo > best) best = lo;
        if (hi <= best) return;

        if (len <= 2 || lo == hi) {
            if (hi > best) best = hi;
            return;
        }

        pq.push({l, r, sum, lo, hi});
    };

    addNode(1, n, total);

    while (!pq.empty()) {
        Node cur = pq.top();
        pq.pop();

        if (cur.hi <= best) break;
        if (cur.lo > best) best = cur.lo;
        if (cur.hi <= best) continue;

        int mid = (cur.l + cur.r) / 2;

        cout << "? " << cur.l << ' ' << mid << '\n' << flush;
        int64 leftSum;
        if (!(cin >> leftSum) || leftSum == -1) return 0;

        int64 rightSum = cur.sum - leftSum;
        addNode(cur.l, mid, leftSum);
        addNode(mid + 1, cur.r, rightSum);
    }

    cout << "! " << best << '\n' << flush;
    return 0;
}
