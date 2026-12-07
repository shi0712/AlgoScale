#include <bits/stdc++.h>
using namespace std;

static constexpr int INF = 100000000;

struct Mat {
    int a00, a01, a10, a11;
};

static inline Mat multiply(const Mat& x, const Mat& y) {
    return {
        min(x.a00 + y.a00, x.a01 + y.a10),
        min(x.a00 + y.a01, x.a01 + y.a11),
        min(x.a10 + y.a00, x.a11 + y.a10),
        min(x.a10 + y.a01, x.a11 + y.a11)
    };
}

static int solveCase(int n, int m, const vector<int>& a) {
    int mn = a[1], mx = a[1];

    vector<int> delta(n + 1, 0);
    vector<int> same(n + 1, 0);
    vector<int> pref(n + 1, 0);

    for (int i = 1; i <= n; ++i) {
        mn = min(mn, a[i]);
        mx = max(mx, a[i]);
    }

    for (int i = 2; i <= n; ++i) {
        delta[i] = a[i - 1] - a[i];
        same[i] = max(0, delta[i]);
        pref[i] = pref[i - 1] + same[i];
    }

    // Minimum number of operations to make every value equal.
    int oneValue = mx - a[1] + pref[n];
    if (m == 1) {
        return oneValue;
    }

    vector<int> order(n);
    iota(order.begin(), order.end(), 1);
    sort(order.begin(), order.end(), [&](int i, int j) {
        return a[i] < a[j];
    });

    int distinct = 0;
    for (int k = 0; k < n; ++k) {
        if (k == 0 || a[order[k]] != a[order[k - 1]]) {
            ++distinct;
        }
    }
    if (distinct <= 2) {
        return 0;
    }

    int answer = oneValue;
    int valueRange = mx - mn;

    vector<unsigned char> active(n + 1, 0);
    vector<int> parent(n + 1, 0);
    vector<int> leftBound(n + 1, 0);
    vector<int> rightBound(n + 1, 0);
    vector<int> saving(n + 1, 0);
    vector<Mat> product(n + 1);
    vector<int> lowToHigh(n + 1, 0);
    vector<int> highToLow(n + 1, 0);

    auto findRoot = [&](int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    };

    for (int D = 0; D <= valueRange; ++D) {
        for (int i = 2; i <= n; ++i) {
            lowToHigh[i] = max(0, D + delta[i]);
            highToLow[i] = max(0, delta[i] - D);
        }

        fill(active.begin(), active.end(), 0);

        auto edge = [&](int i) -> Mat {
            return {
                same[i], lowToHigh[i],
                highToLow[i], same[i]
            };
        };

        // Saving relative to assigning the upper value to the whole component.
        auto componentSaving = [&](int L, int R, const Mat& p) -> int {
            int startLow, startHigh;
            if (L == 1) {
                startLow = 0;
                startHigh = D;
            } else {
                startLow = highToLow[L];
                startHigh = same[L];
            }

            int endLow, endHigh;
            if (R == n) {
                endLow = 0;
                endHigh = 0;
            } else {
                endLow = lowToHigh[R + 1];
                endHigh = same[R + 1];
            }

            int baseline = (L == 1 ? D : same[L]);
            baseline += pref[R] - pref[L];
            if (R < n) {
                baseline += same[R + 1];
            }

            int best = min(
                startLow + min(p.a00 + endLow, p.a01 + endHigh),
                startHigh + min(p.a10 + endLow, p.a11 + endHigh)
            );

            return baseline - best;
        };

        int totalSaving = 0;
        int allHighCost = D + pref[n];
        int ptr = 0;

        // x + D is the upper final value, so x + D >= mx.
        for (int x = mx - D; x <= mx; ++x) {
            while (ptr < n && a[order[ptr]] <= x) {
                int i = order[ptr++];

                int leftRoot = 0;
                int rightRoot = 0;

                if (i > 1 && active[i - 1]) {
                    leftRoot = findRoot(i - 1);
                }
                if (i < n && active[i + 1]) {
                    rightRoot = findRoot(i + 1);
                }

                int oldSaving = 0;
                if (leftRoot) oldSaving += saving[leftRoot];
                if (rightRoot) oldSaving += saving[rightRoot];

                int root;
                int newLeft;
                int newRight;
                Mat p;

                if (!leftRoot && !rightRoot) {
                    root = i;
                    parent[i] = i;
                    newLeft = newRight = i;
                    p = {0, INF, INF, 0};
                } else if (leftRoot && !rightRoot) {
                    root = leftRoot;
                    parent[i] = leftRoot;
                    newLeft = leftBound[leftRoot];
                    newRight = i;
                    p = multiply(product[leftRoot], edge(i));
                } else if (!leftRoot && rightRoot) {
                    root = rightRoot;
                    parent[i] = rightRoot;
                    newLeft = i;
                    newRight = rightBound[rightRoot];
                    p = multiply(edge(i + 1), product[rightRoot]);
                } else {
                    root = leftRoot;
                    parent[i] = leftRoot;
                    parent[rightRoot] = leftRoot;
                    newLeft = leftBound[leftRoot];
                    newRight = rightBound[rightRoot];

                    p = multiply(product[leftRoot], edge(i));
                    p = multiply(p, edge(i + 1));
                    p = multiply(p, product[rightRoot]);
                }

                active[i] = 1;
                leftBound[root] = newLeft;
                rightBound[root] = newRight;
                product[root] = p;
                saving[root] = componentSaving(newLeft, newRight, p);

                totalSaving += saving[root] - oldSaving;
            }

            int current = x - a[1] + allHighCost - totalSaving;
            answer = min(answer, current);

            if (answer == 0) {
                return 0;
            }
        }
    }

    return answer;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        int n, m;
        cin >> n >> m;

        vector<int> a(n + 1);
        for (int i = 1; i <= n; ++i) {
            cin >> a[i];
        }

        cout << solveCase(n, m, a) << '\n';
    }

    return 0;
}
