#include <bits/stdc++.h>
using namespace std;

struct Node {
    long long val;
    int mnOps, mxOps;
};

static Node mergeNode(const Node& a, const Node& b) {
    if (a.val != b.val) return (a.val > b.val ? a : b);
    return {a.val, min(a.mnOps, b.mnOps), max(a.mxOps, b.mxOps)};
}

struct Solver {
    string s;
    int n, K;
    int maxSingle = 0;

    // tile[end][len-3]:
    // bit 0: the tile needs the character on its left to be absorbed first
    // bit 1: the tile needs the character on its right to be absorbed first
    vector<array<int8_t, 3>> tile;

    // Aggregates used by the penalty DP.
    vector<Node> allState, skipState, stateOne;

    void precompute() {
        tile.assign(n + 1, array<int8_t, 3>{-1, -1, -1});

        for (int i = 0; i < n; ++i) {
            for (int len = 3; len <= 5; ++len) {
                if (i + len > n) continue;

                // In a valid absorbed interval, exactly one character differs
                // from the letter produced by the edit.
                char c;
                if (s[i] == s[i + 1] || s[i] == s[i + 2])
                    c = s[i];
                else
                    c = s[i + 1];

                int diff = 0;
                for (int j = 0; j < len; ++j)
                    if (s[i + j] != c) ++diff;

                if (diff != 1) continue;

                bool needLeft = (i > 0 && s[i - 1] == c);
                bool needRight = (i + len < n && s[i + len] == c);

                int code = (needLeft ? 1 : 0) | (needRight ? 2 : 0);
                tile[i + len][len - 3] = static_cast<int8_t>(code);

                // If performed alone, the adjacent equal letters would also
                // be absorbed.
                int closedLen = len + (needLeft ? 1 : 0) + (needRight ? 1 : 0);
                maxSingle = max(maxSingle, min(5, closedLen));
            }
        }
    }

    // Maximizes score - lambda * operations.
    // Among optimal paths, returns the minimum and maximum operation counts.
    Node runPenalty(int lambda) {
        const Node NEG{-(1LL << 60), INT_MAX, -1};

        allState.assign(n + 1, NEG);
        skipState.assign(n + 1, NEG);
        stateOne.assign(n + 1, NEG);

        // Boundary state 0 before processing any character.
        skipState[0] = allState[0] = Node{0, 0, 0};

        for (int pos = 1; pos <= n; ++pos) {
            // State 0: skip character pos-1. This is allowed only after
            // state 0 or state 1, never after state 2.
            Node cur0 = skipState[pos - 1];
            Node cur1 = NEG;
            Node cur2 = NEG;

            for (int idx = 0; idx < 3; ++idx) {
                int len = idx + 3;
                if (pos < len) continue;

                int code = tile[pos][idx];
                if (code < 0) continue;

                int start = pos - len;

                // needLeft -> predecessor must be state 1.
                // Otherwise any predecessor state is allowed.
                const Node& pred = (code & 1) ? stateOne[start] : allState[start];
                if (pred.val == NEG.val) continue;

                Node cand{
                    pred.val + len - lambda,
                    pred.mnOps + 1,
                    pred.mxOps + 1
                };

                if (code & 2)
                    cur2 = mergeNode(cur2, cand);
                else
                    cur1 = mergeNode(cur1, cand);
            }

            // Best among states 0 and 1.
            skipState[pos] = mergeNode(cur0, cur1);
            stateOne[pos] = cur1;

            // Best among all three states.
            allState[pos] = mergeNode(skipState[pos], cur2);
        }

        // State 2 is invalid at the end: it would require another character.
        return skipState[n];
    }

    long long solve() {
        precompute();

        if (K == 1) return maxSingle;

        array<Node, 6> cache{};
        array<bool, 6> cached{};

        auto get = [&](int lambda) -> Node {
            if (cached[lambda]) return cache[lambda];
            cache[lambda] = runPenalty(lambda);
            cached[lambda] = true;
            return cache[lambda];
        };

        Node unconstrained = get(0);

        // The unconstrained optimum already uses at most K operations.
        if (unconstrained.mnOps <= K)
            return unconstrained.val;

        // Every operation absorbs exactly three characters in this case.
        if (maxSingle == 3)
            return 3LL * K;

        // For lambda = maxSingle, every operation has non-positive adjusted
        // value, so doing nothing is optimal.
        cache[maxSingle] = Node{0, 0, n};
        cached[maxSingle] = true;

        // The optimal covered length is concave in the number of operations
        // (standard exchange property for these interval tilings). Therefore
        // an integer Lagrange multiplier in [1,5] suffices.
        int lo = 1, hi = maxSingle;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            Node cur = get(mid);

            // Penalty is still too small: every optimum uses > K operations.
            if (cur.mnOps > K)
                lo = mid + 1;
            else
                hi = mid;
        }

        Node cur = get(lo);
        return cur.val + 1LL * lo * K;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        string s;
        int K;
        cin >> s >> K;

        Solver solver;
        solver.s = s;
        solver.n = static_cast<int>(s.size());
        solver.K = K;

        cout << solver.solve() << '\n';
    }

    return 0;
}
