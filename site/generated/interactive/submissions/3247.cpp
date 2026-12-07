#include <bits/stdc++.h>
using namespace std;

int n;
vector<int> adjQ;
vector<int> origId, origDir;

int ask(int l, int r) {
    printf("? %d %d\n", l, r);
    fflush(stdout);
    int x;
    if (scanf("%d", &x) != 1 || x == -1) exit(0);
    return x;
}

struct Run {
    int L, R;
    int dir;
    vector<int> ord;
    vector<int> pref, suff;
};

Run makeMonotoneRun(int L, int R, int dir) {
    Run run;
    run.L = L;
    run.R = R;
    run.dir = dir;

    int len = R - L + 1;
    run.ord.resize(len);
    if (dir == 0) {
        for (int i = 0; i < len; ++i) run.ord[i] = L + i;
    } else {
        for (int i = 0; i < len; ++i) run.ord[i] = R - i;
    }

    run.pref.resize(len + 1);
    run.suff.resize(len + 1);
    for (int t = 0; t <= len; ++t) {
        int v = dir ? ((t * (t - 1) / 2) & 1) : 0;
        run.pref[t] = v;
        run.suff[len - t] = v;
    }
    return run;
}

Run makeMergedRun(int L, int R, vector<int>&& order) {
    Run run;
    run.L = L;
    run.R = R;
    run.dir = -1;
    run.ord = std::move(order);

    int len = R - L + 1;
    vector<int> rankAt(len);
    for (int i = 0; i < len; ++i) {
        rankAt[run.ord[i] - L] = i + 1;
    }

    vector<int> bit(len + 1, 0);
    auto add = [&](int x) {
        for (; x <= len; x += x & -x) ++bit[x];
    };
    auto sum = [&](int x) {
        int res = 0;
        for (; x > 0; x -= x & -x) res += bit[x];
        return res;
    };

    run.pref.assign(len + 1, 0);
    int parity = 0;
    for (int i = 0; i < len; ++i) {
        int r = rankAt[i];
        int greater = i - sum(r);
        parity ^= greater & 1;
        run.pref[i + 1] = parity;
        add(r);
    }

    fill(bit.begin(), bit.end(), 0);
    run.suff.assign(len + 1, 0);
    parity = 0;
    for (int i = len - 1; i >= 0; --i) {
        int r = rankAt[i];
        int smaller = sum(r - 1);
        parity ^= smaller & 1;
        run.suff[i] = parity;
        add(r);
    }

    return run;
}

int knownOriginalQ(int l, int r) {
    if (l >= r) return 0;
    if (r == l + 1 && adjQ[l] != -1) return adjQ[l];

    if (origId[l] == origId[r]) {
        int len = r - l + 1;
        if (origDir[origId[l]] == 0) return 0;
        return (len * (len - 1) / 2) & 1;
    }
    return -1;
}

Run mergeRuns(Run A, Run B) {
    int a = A.R - A.L + 1;
    int b = B.R - B.L + 1;
    int stride = b + 2;

    vector<int8_t> cache((size_t)(a + 2) * stride, -1);

    auto getC = [&](int i, int j) -> int {
        if (i < 1 || j < 1 || i > a || j > b) return 0;

        size_t id = (size_t)i * stride + (size_t)j;
        if (cache[id] != -1) return cache[id];

        int l = A.L + i - 1;
        int r = B.L + j - 1;

        int q = knownOriginalQ(l, r);
        if (q < 0) q = ask(l, r);

        int c = q ^ A.suff[i - 1] ^ B.pref[j];
        cache[id] = (int8_t)c;
        return c;
    };

    auto compare = [&](int i, int j) -> int {
        int x = A.L + i - 1;
        int y = B.L + j - 1;

        if (origId[x] == origId[y]) {
            return origDir[origId[x]];
        }
        if (y == x + 1 && adjQ[x] != -1) {
            return adjQ[x];
        }

        int res = getC(i, j);
        res ^= getC(i + 1, j);
        res ^= getC(i, j - 1);
        res ^= getC(i + 1, j - 1);
        return res;
    };

    int smallSize = min(a, b);
    int largeSize = max(a, b);
    int lg = 0;
    while ((1LL << lg) < (long long)largeSize + 1) ++lg;

    bool useBinary = 4LL * smallSize * lg < 2LL * (a + b);
    vector<int> order;
    order.reserve(a + b);

    if (!useBinary) {
        int ia = 0, ib = 0;
        while (ia < a && ib < b) {
            int x = A.ord[ia];
            int y = B.ord[ib];
            int i = x - A.L + 1;
            int j = y - B.L + 1;

            if (compare(i, j)) {
                order.push_back(B.ord[ib++]);
            } else {
                order.push_back(A.ord[ia++]);
            }
        }
        while (ia < a) order.push_back(A.ord[ia++]);
        while (ib < b) order.push_back(B.ord[ib++]);
    } else {
        bool smallIsA = (a <= b);
        const Run& smallRun = smallIsA ? A : B;
        const Run& largeRun = smallIsA ? B : A;

        order = largeRun.ord;
        int start = 0;

        for (int x : smallRun.ord) {
            int lo = start;
            int hi = (int)order.size();

            while (lo < hi) {
                int mid = (lo + hi) >> 1;
                int y = order[mid];
                bool greater;

                if (smallIsA) {
                    greater = compare(x - A.L + 1, y - B.L + 1);
                } else {
                    greater = !compare(y - A.L + 1, x - B.L + 1);
                }

                if (greater) lo = mid + 1;
                else hi = mid;
            }

            order.insert(order.begin() + lo, x);
            start = lo + 1;
        }
    }

    return makeMergedRun(A.L, B.R, std::move(order));
}

vector<Run> buildInitialRuns() {
    vector<Run> runs;

    if (n == 1) {
        runs.push_back(makeMonotoneRun(1, 1, 0));
        return runs;
    }

    int first = ask(1, 2);
    adjQ[1] = first;

    int L = 1, R = 2;
    int dir = first;
    int threshold = (n >= 32 ? n / 4 : INT_MAX);

    for (int k = 3; k <= n; ++k) {
        int s = ask(k - 1, k);
        adjQ[k - 1] = s;

        if (s != dir) {
            runs.push_back(makeMonotoneRun(L, k - 2, dir));
            L = k - 1;
            R = k;
            dir = s;

            if ((int)runs.size() > threshold && k >= n / 2 && k < n) {
                runs.push_back(makeMonotoneRun(L, R, dir));

                int start = k + 1;
                for (int j = start; j + 1 <= n; j += 2) {
                    int sq = ask(j, j + 1);
                    adjQ[j] = sq;
                    runs.push_back(makeMonotoneRun(j, j + 1, sq));
                }
                if ((n - start + 1) & 1) {
                    runs.push_back(makeMonotoneRun(n, n, 0));
                }
                return runs;
            }
        } else {
            R = k;
        }
    }

    runs.push_back(makeMonotoneRun(L, R, dir));
    return runs;
}

int main() {
    if (scanf("%d", &n) != 1) return 0;

    adjQ.assign(n + 1, -1);
    vector<Run> runs = buildInitialRuns();

    int runCount = (int)runs.size();
    origId.assign(n + 1, -1);
    origDir.resize(runCount);

    for (int id = 0; id < runCount; ++id) {
        origDir[id] = runs[id].dir;
        for (int pos = runs[id].L; pos <= runs[id].R; ++pos) {
            origId[pos] = id;
        }
    }

    while (runs.size() > 1) {
        vector<Run> next;
        next.reserve((runs.size() + 1) / 2);

        for (size_t i = 0; i < runs.size(); i += 2) {
            if (i + 1 < runs.size()) {
                next.push_back(mergeRuns(std::move(runs[i]), std::move(runs[i + 1])));
            } else {
                next.push_back(std::move(runs[i]));
            }
        }
        runs.swap(next);
    }

    vector<int> answer(n + 1);
    const vector<int>& ord = runs[0].ord;
    for (int value = 1; value <= n; ++value) {
        answer[ord[value - 1]] = value;
    }

    printf("!");
    for (int i = 1; i <= n; ++i) printf(" %d", answer[i]);
    printf("\n");
    fflush(stdout);
    return 0;
}
