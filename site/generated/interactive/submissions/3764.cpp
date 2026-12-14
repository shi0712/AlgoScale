#include <bits/stdc++.h>
using namespace std;

static int n;

static long long askQuery(const vector<int>& nodes) {
    cout << "? 1 " << nodes.size();
    for (int u : nodes) cout << ' ' << u;
    cout << '\n' << flush;

    long long answer;
    if (!(cin >> answer)) exit(0);
    return answer;
}

static void toggleNode(int u) {
    cout << "? 2 " << u << '\n' << flush;
}

static void printAnswer(const vector<int>& value) {
    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << value[i];
    }
    cout << '\n' << flush;
}

static long long minimumWeightSum(int count, int cap) {
    long long full = count / cap;
    long long rem = count % cap;
    return 1LL * cap * full * (full - 1) / 2 + rem * full;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
    }

    vector<int> value(n + 1, 0);
    vector<int> bit(n + 1, 0);

    // Query f(1). It is odd iff the root is node 1.
    long long first = askQuery(vector<int>{1});
    bool rootIsOne = (first % 2 != 0);

    long long base;
    if (rootIsOne) {
        // f(u) = v_1 + v_u = (v_1 - 1) + 2 * t_u, where v_u = 2*t_u - 1.
        base = first - 1;
    } else {
        long long c = first; // c = v_root + v_1
        // For every leaf u, f(u) = (c - 1) + 2 * t_u.
        base = c - 1;
    }

    // Largest number of bits whose superincreasing weights fit in n.
    int blockBits = 0;
    while ((1LL << (blockBits + 1)) - 1 <= n) {
        ++blockBits;
    }

    // Recover the binary t-vector for all leaves 2..n.
    for (int start = 2; start <= n; start += blockBits) {
        int len = min(blockBits, n - start + 1);

        vector<int> nodes;
        long long totalWeight = 0;

        for (int j = 0; j < len; ++j) {
            int w = 1 << j;
            totalWeight += w;
            int u = start + j;
            for (int rep = 0; rep < w; ++rep) {
                nodes.push_back(u);
            }
        }

        long long response = askQuery(nodes);
        long long packed = (response - base * totalWeight) / 2;

        for (int j = 0; j < len; ++j) {
            bit[start + j] = int((packed >> j) & 1LL);
        }
    }

    if (rootIsOne) {
        value[1] = int(first);
        for (int u = 2; u <= n; ++u) {
            value[u] = bit[u] ? 1 : -1;
        }
        printAnswer(value);
        return 0;
    }

    long long c = first; // v_root + v_1

    if (c == 0) {
        // Every leaf's value is directly h_u in {-1,+1}.
        for (int u = 2; u <= n; ++u) {
            value[u] = bit[u] ? 1 : -1;
        }

        bool allZero = true, allOne = true;
        for (int u = 2; u <= n; ++u) {
            if (bit[u] == 0) allOne = false;
            else allZero = false;
        }

        if (allZero || allOne) {
            // The root's value is known regardless of its location.
            int rootValue = allOne ? 1 : -1;
            value[1] = -rootValue;
        } else {
            // Toggling node 1 makes f(1) equal to twice node 1's final value.
            toggleNode(1);
            long long after = askQuery(vector<int>{1});
            value[1] = int(after / 2);
        }

        printAnswer(value);
        return 0;
    }

    // Here c is +2 or -2, so v_root = v_1 = c/2 initially.
    int rootValue = int(c / 2);
    int initialNodeOneValue = rootValue;

    // Every non-root leaf has value 2*t_u - 1.
    for (int u = 2; u <= n; ++u) {
        value[u] = bit[u] ? 1 : -1;
    }

    // At the root, f(root) = v_root = c/2.
    // f(u) = (c - 1) + 2*t_u, so the root satisfies:
    // c == 2 => t_root = 0; c == -2 => t_root = 1.
    int rootBit = (c == 2 ? 0 : 1);

    vector<int> candidates;
    for (int u = 2; u <= n; ++u) {
        if (bit[u] == rootBit) candidates.push_back(u);
    }

    if (candidates.size() == 1) {
        int root = candidates[0];
        value[root] = rootValue;
        value[1] = initialNodeOneValue;
        printAnswer(value);
        return 0;
    }

    // Toggle node 1. Afterwards, all non-root leaves' root-path sums shift
    // by -2*v_1, while the root's root-path sum remains unchanged.
    toggleNode(1);

    while (candidates.size() > 1) {
        int count = int(candidates.size());

        // Find the smallest possible maximum multiplicity of an assigned weight.
        int lo = 1, hi = count;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (minimumWeightSum(count, mid) <= n) {
                hi = mid;
            } else {
                lo = mid + 1;
            }
        }
        int cap = lo;

        vector<int> weight(count);
        vector<int> nodes;
        long long totalWeight = 0;

        for (int i = 0; i < count; ++i) {
            weight[i] = i / cap;
            totalWeight += weight[i];

            int u = candidates[i];
            for (int rep = 0; rep < weight[i]; ++rep) {
                nodes.push_back(u);
            }
        }

        // Original f(u) equals rootValue for every remaining candidate.
        long long before = 1LL * rootValue * totalWeight;
        long long after = askQuery(nodes);
        long long delta = after - before;

        // delta = -2*v_1*(totalWeight - weightOfRoot).
        long long rootWeight = totalWeight + delta / (2LL * initialNodeOneValue);

        vector<int> nextCandidates;
        for (int i = 0; i < count; ++i) {
            if (weight[i] == rootWeight) {
                nextCandidates.push_back(candidates[i]);
            }
        }
        candidates.swap(nextCandidates);
    }

    int root = candidates[0];
    value[root] = rootValue;

    // Node 1 was toggled once.
    value[1] = -initialNodeOneValue;

    printAnswer(value);
    return 0;
}
