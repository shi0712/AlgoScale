#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto ask = [&](const vector<int>& seq) -> int {
        cout << '?' << ' ' << seq.size();
        for (int x : seq) cout << ' ' << x;
        cout << '\n';
        cout.flush();

        int res;
        if (!(cin >> res) || res < 0) exit(0);
        return res;
    };

    vector<int> knownA = {0};
    vector<int> knownB;

    const int CAP = min(n - 1, 800);
    vector<vector<int>> dp(CAP + 2, vector<int>(CAP + 2, 0));
    vector<vector<unsigned char>> doProbe(CAP + 2,
                                           vector<unsigned char>(CAP + 2, 0));

    auto ceilDiv = [](int x, int y) -> int {
        if (x <= 0) return 0;
        return (x + y - 1) / y;
    };

    for (int q = CAP; q >= 0; --q) {
        for (int cA = 1; cA <= q + 1; ++cA) {
            int cB = q + 1 - cA;
            int remaining = (n - 1) - q;
            int bestAnchor = max(cA, cB);

            int stopCost = ceilDiv(remaining, bestAnchor);

            if (q >= CAP || q >= n - 1) {
                dp[q][cA] = stopCost;
                doProbe[q][cA] = 0;
            } else {
                int nextA = dp[q + 1][cA + 1];
                int nextB = dp[q + 1][cA];
                int probeCost = 1 + max(nextA, nextB);

                if (probeCost < stopCost) {
                    dp[q][cA] = probeCost;
                    doProbe[q][cA] = 1;
                } else {
                    dp[q][cA] = stopCost;
                    doProbe[q][cA] = 0;
                }
            }
        }
    }

    int countA = 1;
    int q = 0;
    int cA = 1;
    int cB = 0;
    int nextMushroom = 1;

    while (q < n - 1 && doProbe[q][cA]) {
        int idx = nextMushroom++;
        int ans = ask({0, idx});

        if (ans == 0) {
            ++cA;
            ++countA;
            knownA.push_back(idx);
        } else if (ans == 1) {
            ++cB;
            knownB.push_back(idx);
        } else {
            return 0;
        }
        ++q;
    }

    while (nextMushroom < n) {
        int remaining = n - nextMushroom;

        bool useA = knownA.size() >= knownB.size();
        vector<int>& anchors = useA ? knownA : knownB;
        int anchorSpecies = useA ? 0 : 1;
        int capacity = (int)anchors.size();

        // For the final capacity + 1 mushrooms, both endpoints can be
        // unanchored. If the result is odd it is immediately exact;
        // otherwise one two-mushroom query resolves it, never using
        // more queries than the ordinary method.
        if (remaining == capacity + 1) {
            int m = remaining;
            vector<int> seq;
            seq.reserve(2 * m - 1);

            for (int i = 0; i < capacity; ++i) {
                seq.push_back(nextMushroom + i);   // unknown
                seq.push_back(anchors[i]);         // known anchor
            }
            seq.push_back(nextMushroom + capacity); // final unknown

            int t = ask(seq);
            int differing;

            if (t & 1) {
                differing = (t + 1) / 2;
            } else {
                int y = ask({anchors[0], nextMushroom});
                differing = t / 2 + y;
            }

            if (anchorSpecies == 0) {
                countA += m - differing;
            } else {
                countA += differing;
            }

            nextMushroom += m;
            break;
        }

        int m = min(capacity, remaining);
        vector<int> seq;
        seq.reserve(2 * m);

        for (int i = 0; i < m; ++i) {
            seq.push_back(anchors[i]);
            seq.push_back(nextMushroom + i);
        }

        int t = ask(seq);

        // t = 2 * sum(first m-1 differences) + last difference.
        int lastDiff = t & 1;
        int differing = (t + lastDiff) / 2;

        if (anchorSpecies == 0) {
            countA += m - differing;
        } else {
            countA += differing;
        }

        if (differing == 0) {
            for (int i = 0; i < m; ++i) {
                if (anchorSpecies == 0)
                    knownA.push_back(nextMushroom + i);
                else
                    knownB.push_back(nextMushroom + i);
            }
        } else if (differing == m) {
            for (int i = 0; i < m; ++i) {
                if (anchorSpecies == 0)
                    knownB.push_back(nextMushroom + i);
                else
                    knownA.push_back(nextMushroom + i);
            }
        }

        nextMushroom += m;
    }

    cout << "! " << countA << '\n';
    cout.flush();
    return 0;
}
