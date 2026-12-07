#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    map<tuple<int, int, int>, int> cache;

    auto ask = [&](int l, int r, int k) -> int {
        auto key = make_tuple(l, r, k);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;

        cout << "? " << l << ' ' << r << ' ' << k << endl;
        int x;
        if (!(cin >> x) || x == -1) std::exit(0);
        cache.emplace(key, x);
        return x;
    };

    auto ask2 = [&](int l, int r) -> int {
        if (l == r) return 1;
        return ask(l, r, 2);
    };

    const int INF = 1e9;
    int W = n + 1;

    vector<int> costKnown(W * W, INF), costUnknown(W * W, INF);
    vector<int> cutKnown(W * W, -1), cutUnknown(W * W, -1);

    auto id = [&](int l, int r) {
        return l * W + r;
    };

    for (int l = 1; l <= n; ++l) {
        costKnown[id(l, l)] = 0;
        costUnknown[id(l, l)] = 0;
    }

    auto q2Cost = [&](int m) {
        return (m == 1 ? 0 : 1) + (m == n - 1 ? 0 : 1);
    };

    auto nTestCost = [&](int m) {
        return m == 1 ? 2 : 1;
    };

    vector<int> cuts;
    cuts.reserve(200);

    for (int len = 2; len <= n; ++len) {
        for (int l = 1; l + len - 1 <= n; ++l) {
            int r = l + len - 1;
            cuts.clear();

            auto addCut = [&](int m) {
                if (m >= l && m < r) cuts.push_back(m);
            };

            if (len <= 96) {
                for (int m = l; m < r; ++m) cuts.push_back(m);
            } else {
                int mid = (l + r) / 2;
                for (int d = -32; d <= 32; ++d) addCut(mid + d);
                addCut(l + (r - l) / 3);
                addCut(l + 2 * (r - l) / 3);
                addCut(l);
                addCut(r - 1);
                addCut(1);
                addCut(n - 1);
            }

            sort(cuts.begin(), cuts.end());
            cuts.erase(unique(cuts.begin(), cuts.end()), cuts.end());

            int bestKnown = INF, bestUnknown = INF;
            int bestCutKnown = -1, bestCutUnknown = -1;

            for (int m : cuts) {
                int c = q2Cost(m);

                int known = c + max(costKnown[id(l, m)],
                                    costKnown[id(m + 1, r)]);

                int same = c + max(costUnknown[id(l, m)],
                                   costUnknown[id(m + 1, r)]);

                int split = c + nTestCost(m) +
                            max(costKnown[id(l, m)],
                                costKnown[id(m + 1, r)]);

                int unknown = max(same, split);

                if (known < bestKnown) {
                    bestKnown = known;
                    bestCutKnown = m;
                }
                if (unknown < bestUnknown) {
                    bestUnknown = unknown;
                    bestCutUnknown = m;
                }
            }

            costKnown[id(l, r)] = bestKnown;
            cutKnown[id(l, r)] = bestCutKnown;
            costUnknown[id(l, r)] = bestUnknown;
            cutUnknown[id(l, r)] = bestCutUnknown;
        }
    }

    auto containsNInPrefix = [&](int m) -> bool {
        if (m >= 2) {
            return ask(1, m, n) == 2;
        }
        int a = ask(1, 2, n);
        int b = ask(2, 3, n);
        return a == 2 && b == 1;
    };

    int L = 1, R = n;
    int nSide = 0;

    while (L < R) {
        bool unknown = (n % 2 == 0 && nSide == 0);
        int m = unknown ? cutUnknown[id(L, R)] : cutKnown[id(L, R)];
        if (m < L || m >= R) m = (L + R) / 2;

        int qLeft = ask2(1, m);
        int qRight = ask2(m + 1, n);

        int diff = (2 * qLeft - m) - (2 * qRight - (n - m));

        if (n % 2 == 1) {
            if (diff > 0) R = m;
            else L = m + 1;
        } else if (unknown) {
            if (diff > 0) {
                R = m;
            } else if (diff < 0) {
                L = m + 1;
            } else {
                bool nInPrefix = containsNInPrefix(m);
                if (nInPrefix) {
                    nSide = -1;
                    L = m + 1;
                } else {
                    nSide = 1;
                    R = m;
                }
            }
        } else {
            int nSign = (nSide == -1 ? 1 : -1);
            int oneSign = diff - nSign;
            if (oneSign > 0) R = m;
            else L = m + 1;
        }
    }

    cout << "! " << L << endl;
    return 0;
}
