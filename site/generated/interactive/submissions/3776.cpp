#include <bits/stdc++.h>
using namespace std;

struct Fenwick {
    int n;
    vector<int> bit;

    Fenwick(int n = 0) : n(n), bit(n + 1, 0) {}

    void add(int idx, int val) {
        for (; idx <= n; idx += idx & -idx) bit[idx] += val;
    }

    int sumPrefix(int idx) const {
        int res = 0;
        for (; idx > 0; idx -= idx & -idx) res += bit[idx];
        return res;
    }

    int rangeSum(int l, int r) const {
        if (l > r) return 0;
        return sumPrefix(r) - sumPrefix(l - 1);
    }

    int kth(int k) const {
        int idx = 0;
        int step = 1;
        while ((step << 1) <= n) step <<= 1;
        for (; step > 0; step >>= 1) {
            int nxt = idx + step;
            if (nxt <= n && bit[nxt] < k) {
                idx = nxt;
                k -= bit[nxt];
            }
        }
        return idx + 1;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int m;
    if (!(cin >> m)) return 0;

    int queryCount = 0;

    auto ask = [&](int parent, int edge) -> int {
        ++queryCount;
        cout << "? " << parent << ' ' << edge << '\n' << flush;
        int ans;
        if (!(cin >> ans)) exit(0);
        if (ans == -1) exit(0);
        return ans;
    };

    vector<int> repEdge(m + 1, 0);
    vector<int> repCount(m + 1, 0);
    vector<char> isBig(m + 1, false);

    vector<int> edgeGroup(m + 1, 0);

    vector<int> prefixQuery(1, 0);
    int repTotal = 0;

    Fenwick activeSmall(m + 2);

    vector<int> pendingBig;
    vector<int> bigChain(1, 0);
    int totalBig = 0;

    int bigHot = 0;
    int bridgeHot = 0;
    int topHot = 0;
    bool lastWasNew = false;

    auto appendNewRep = [&](int edge, int queryId) {
        ++repTotal;
        repEdge[repTotal] = edge;
        repCount[repTotal] = 1;
        isBig[repTotal] = false;
        prefixQuery.push_back(queryId);
        activeSmall.add(repTotal, 1);
        edgeGroup[edge] = repTotal;
        bridgeHot = 0;
        if (bigHot > 0) --bigHot;
        topHot = 0;
        lastWasNew = true;
    };

    auto markBridge = [&](int edge) {
        edgeGroup[edge] = 0;
        bridgeHot = 6;
        if (bigHot > 0) --bigHot;
        lastWasNew = false;
    };

    auto markExistingBig = [&](int edge) {
        edgeGroup[edge] = -2;
        bigHot = 6;
        bridgeHot = 0;
        lastWasNew = false;
    };

    auto handleRepMatch = [&](int j, int edge) {
        if (isBig[j]) {
            markExistingBig(edge);
            return;
        }

        edgeGroup[edge] = j;
        ++repCount[j];
        bridgeHot = 0;
        if (bigHot > 0) --bigHot;
        lastWasNew = false;

        if (repCount[j] == 15) {
            isBig[j] = true;
            activeSmall.add(j, -1);
            ++totalBig;
            pendingBig.push_back(j);
        }
    };

    auto ensureBigChain = [&]() {
        for (int idx : pendingBig) {
            int ans = ask(bigChain.back(), repEdge[idx]);
            (void)ans; // Always 1 for distinct cycle representatives.
            bigChain.push_back(queryCount);
        }
        pendingBig.clear();
    };

    auto classifyAmongSmall = [&](int edge) {
        int s = activeSmall.sumPrefix(repTotal);
        if (s <= 0) {
            markExistingBig(edge);
            return;
        }
        if (s == 1) {
            int idx = activeSmall.kth(1);
            handleRepMatch(idx, edge);
            return;
        }

        int lo = 0;
        int hi = s;
        while (hi - lo > 1) {
            int mid = (lo + hi) / 2;
            int idx = activeSmall.kth(mid);
            int ans = ask(prefixQuery[idx], edge);
            if (ans == 0) hi = mid;
            else lo = mid;
        }

        int idx = activeSmall.kth(hi);
        handleRepMatch(idx, edge);
    };

    auto directSearch = [&](int edge, int lo, int hi) {
        while (hi - lo > 1) {
            if (lo >= 0) {
                int left = lo + 1;
                if (activeSmall.rangeSum(left, hi) == 0) {
                    markExistingBig(edge);
                    return;
                }
            }

            int mid = (lo + hi) / 2;
            int ans = ask(prefixQuery[mid], edge);
            if (ans == 0) hi = mid;
            else lo = mid;
        }

        int j = hi;
        if (j == 0) markBridge(edge);
        else handleRepMatch(j, edge);
    };

    for (int edge = 1; edge <= m; ++edge) {
        int fullAns = ask(prefixQuery[repTotal], edge);
        int fullQueryId = queryCount;

        if (fullAns == 1) {
            appendNewRep(edge, fullQueryId);
            continue;
        }

        // The full prefix plus this edge is disconnected.
        int knownBadHi = repTotal;
        bool finished = false;

        // Favor the most recently added representative.
        if (repTotal >= 1 && (lastWasNew || topHot > 0)) {
            int topAns = ask(prefixQuery[repTotal - 1], edge);
            if (topAns == 1) {
                handleRepMatch(repTotal, edge);
                if (!isBig[repTotal]) topHot = 6;
                else topHot = 0;
                finished = true;
            } else {
                knownBadHi = repTotal - 1;
                topHot = 0;
            }
        }

        lastWasNew = false;
        if (finished) continue;

        if (knownBadHi == 0) {
            markBridge(edge);
            continue;
        }

        int smallCount = activeSmall.sumPrefix(repTotal);

        // Use membership testing against all already-big cycles when useful.
        if (totalBig > 0 && (bigHot > 0 || totalBig * 2 >= repTotal)) {
            ensureBigChain();

            int bigAns = ask(bigChain.back(), edge);
            if (bigAns == 0) {
                int singleAns = ask(0, edge);
                if (singleAns == 0) {
                    markBridge(edge);
                } else {
                    markExistingBig(edge);
                }
            } else {
                if (bigHot > 0) --bigHot;
                bridgeHot = 0;
                classifyAmongSmall(edge);
            }
            continue;
        }

        // Rapidly handle consecutive bridges after one bridge was found.
        if (bridgeHot > 0) {
            int singleAns = ask(0, edge);
            if (singleAns == 0) {
                markBridge(edge);
            } else {
                if (bridgeHot > 0) --bridgeHot;
                directSearch(edge, 0, knownBadHi);
            }
            continue;
        }

        (void)smallCount;
        directSearch(edge, -1, knownBadHi);
    }

    cout << '!';
    for (int e = 1; e <= m; ++e) {
        int g = edgeGroup[e];
        int value;
        if (g == 0) {
            value = -1;
        } else if (g == -2) {
            value = 0;
        } else if (g > 0) {
            if (isBig[g] || repCount[g] > 14) value = 0;
            else value = repCount[g];
        } else {
            value = -1;
        }
        cout << ' ' << value;
    }
    cout << '\n' << flush;

    int confirmation;
    if (!(cin >> confirmation)) return 0;
    if (confirmation == -1) return 0;
    return 0;
}
