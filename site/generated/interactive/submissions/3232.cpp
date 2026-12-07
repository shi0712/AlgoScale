#include <bits/stdc++.h>
using namespace std;

int ceilLog2(int x) {
    int c = 0;
    while ((1 << c) < x) ++c;
    return c;
}

struct SegTree {
    static constexpr int NEG = -1000000000;
    int n;
    vector<int> mx, lazy;

    explicit SegTree(int n_) : n(n_), mx(4 * max(1, n_) + 4, NEG), lazy(4 * max(1, n_) + 4, 0) {}

    void apply(int v, int d) {
        if (mx[v] != NEG) {
            mx[v] += d;
            lazy[v] += d;
        }
    }

    void push(int v) {
        if (lazy[v] != 0) {
            apply(v << 1, lazy[v]);
            apply(v << 1 | 1, lazy[v]);
            lazy[v] = 0;
        }
    }

    void pull(int v) {
        mx[v] = max(mx[v << 1], mx[v << 1 | 1]);
    }

    void setPoint(int v, int l, int r, int pos, int val) {
        if (l == r) {
            mx[v] = val;
            lazy[v] = 0;
            return;
        }
        push(v);
        int mid = (l + r) >> 1;
        if (pos <= mid) setPoint(v << 1, l, mid, pos, val);
        else setPoint(v << 1 | 1, mid + 1, r, pos, val);
        pull(v);
    }

    void add(int v, int l, int r, int ql, int qr, int d) {
        if (ql <= l && r <= qr) {
            apply(v, d);
            return;
        }
        push(v);
        int mid = (l + r) >> 1;
        if (ql <= mid) add(v << 1, l, mid, ql, qr, d);
        if (qr > mid) add(v << 1 | 1, mid + 1, r, ql, qr, d);
        pull(v);
    }

    int get(int v, int l, int r, int pos) {
        if (l == r) return mx[v];
        push(v);
        int mid = (l + r) >> 1;
        if (pos <= mid) return get(v << 1, l, mid, pos);
        return get(v << 1 | 1, mid + 1, r, pos);
    }

    int firstAtLeast(int v, int l, int r, int k) {
        if (mx[v] < k) return -1;
        if (l == r) return l;
        push(v);
        int mid = (l + r) >> 1;
        int res = firstAtLeast(v << 1, l, mid, k);
        if (res != -1) return res;
        return firstAtLeast(v << 1 | 1, mid + 1, r, k);
    }

    int lastKnown(int v, int l, int r, int pos) {
        if (l > pos || mx[v] == NEG) return -1;
        if (l == r) return l;
        push(v);
        int mid = (l + r) >> 1;
        int res = lastKnown(v << 1 | 1, mid + 1, r, pos);
        if (res != -1) return res;
        return lastKnown(v << 1, l, mid, pos);
    }

    void setPoint(int pos, int val) {
        if (n > 0) setPoint(1, 1, n, pos, val);
    }

    void add(int l, int r, int d) {
        if (n > 0 && l <= r) add(1, 1, n, l, r, d);
    }

    int getValue(int pos) {
        return get(1, 1, n, pos);
    }

    int firstAtLeast(int k) {
        if (n == 0) return -1;
        return firstAtLeast(1, 1, n, k);
    }

    int lastKnown(int pos) {
        if (n == 0) return -1;
        return lastKnown(1, 1, n, pos);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, t;
    if (!(cin >> n >> t)) return 0;

    int B = n;
    long long bestScore = LLONG_MAX;

    for (int b = 1; b <= n; ++b) {
        int m = (n + b - 1) / b;
        int c = ceilLog2(b);
        long long topBound = min<long long>(m - 1, 1LL * t * ceilLog2(m));
        long long innerBound = min<long long>(1LL * t * c, n - m);
        long long score = topBound + innerBound;
        if (score < bestScore) {
            bestScore = score;
            B = b;
        }
    }

    int m = (n + B - 1) / B;
    vector<int> endPos(m + 1, 0);
    for (int i = 1; i <= m; ++i) endPos[i] = min(n, i * B);

    vector<vector<int>> pref(m);
    for (int i = 1; i <= m; ++i) {
        int l = (i - 1) * B + 1;
        int len = min(B, n - l + 1);
        pref[i - 1].assign(len + 1, -1);
        pref[i - 1][0] = 0;
    }

    auto ask = [&](int l, int r) -> int {
        cout << "? " << l << ' ' << r << '\n' << flush;
        int x;
        if (!(cin >> x) || x < 0) exit(0);
        return x;
    };

    auto normalize = [&](vector<int>& p) {
        int last = 0;
        int len = (int)p.size() - 1;
        for (int j = 1; j <= len; ++j) {
            if (p[j] == -1) continue;
            int diff = p[j] - p[last];
            if (diff == 0) {
                for (int k = last + 1; k < j; ++k) p[k] = p[last];
            } else if (diff == j - last) {
                for (int k = last + 1; k < j; ++k) p[k] = p[last] + (k - last);
            }
            last = j;
        }
    };

    SegTree st(m - 1);
    set<int> knownTop;

    auto tryFillTop = [&](int a, int b) {
        if (b <= a) return;
        int za = (a == 0 ? 0 : st.getValue(a));
        int zb = st.getValue(b);
        int dist = endPos[b] - endPos[a];

        if (zb - za == dist) {
            for (int c = a + 1; c < b; ++c) {
                st.setPoint(c, za);
                knownTop.insert(c);
            }
        } else if (zb == za) {
            for (int c = a + 1; c < b; ++c) {
                int z = za + (endPos[c] - endPos[a]);
                st.setPoint(c, z);
                knownTop.insert(c);
            }
        }
    };

    auto solveBlock = [&](vector<int>& p, int len, int kk, int zeroCount, int l) -> int {
        if (zeroCount == len) return kk;

        int lo = 0, hi = len;
        for (int j = 1; j <= len; ++j) {
            if (p[j] == -1) continue;
            int z = j - p[j];
            if (z < kk) lo = j;
            else {
                hi = j;
                break;
            }
        }

        if (hi - lo <= 1) return hi;

        if (zeroCount >= 0) {
            int zerosBeforeLo = lo - p[lo];
            int need = kk - zerosBeforeLo;
            int zerosThroughHi = hi - p[hi];
            int zerosGap = zerosThroughHi - zerosBeforeLo;
            int onesGap = (hi - lo) - zerosGap;

            int leftCost = need + onesGap;
            int rightCost = (zerosGap - need + 1) + onesGap;

            if (min(leftCost, rightCost) < ceilLog2(hi - lo)) {
                if (leftCost <= rightCost) {
                    int cnt = 0;
                    for (int pos = lo + 1; pos <= hi; ++pos) {
                        if (p[pos] == -1) {
                            int bit = ask(l + pos - 1, l + pos - 1);
                            p[pos] = p[pos - 1] + bit;
                            normalize(p);
                        }
                        if (p[pos] == p[pos - 1]) {
                            if (++cnt == need) return pos;
                        }
                    }
                } else {
                    int target = zerosGap - need + 1;
                    int cnt = 0;
                    for (int pos = hi; pos > lo; --pos) {
                        if (pos == hi) {
                            if (p[pos - 1] == -1) {
                                int bit = ask(l + pos - 1, l + pos - 1);
                                p[pos - 1] = p[pos] - bit;
                                normalize(p);
                            }
                        } else {
                            if (p[pos] == -1) {
                                int bit = ask(l + pos - 1, l + pos - 1);
                                p[pos] = p[pos + 1] - bit;
                                normalize(p);
                            }
                        }

                        int bit = (pos == hi ? p[pos] - p[pos - 1]
                                             : p[pos + 1] - p[pos]);
                        if (bit == 0) {
                            if (++cnt == target) return pos;
                        }
                    }
                }
            }
        }

        while (true) {
            lo = 0;
            hi = len;
            for (int j = 1; j <= len; ++j) {
                if (p[j] == -1) continue;
                int z = j - p[j];
                if (z < kk) lo = j;
                else {
                    hi = j;
                    break;
                }
            }

            if (hi - lo <= 1) return hi;

            int mid = (lo + hi) >> 1;
            int sum = ask(l, l + mid - 1);
            p[mid] = sum;
            normalize(p);
        }
    };

    for (int round = 0; round < t; ++round) {
        int k;
        if (!(cin >> k) || k < 0) return 0;

        int lo = 0, hi = 0;
        while (true) {
            int first = st.firstAtLeast(k);
            if (first == -1) {
                hi = m;
                lo = st.lastKnown(m - 1);
                if (lo == -1) lo = 0;
            } else {
                hi = first;
                lo = st.lastKnown(hi - 1);
                if (lo == -1) lo = 0;
            }

            if (hi - lo <= 1) break;

            int mid = (lo + hi) >> 1;
            int sum = ask(1, endPos[mid]);
            st.setPoint(mid, endPos[mid] - sum);

            knownTop.insert(mid);
            auto it = knownTop.find(mid);

            if (it == knownTop.begin()) tryFillTop(0, mid);
            else tryFillTop(*prev(it), mid);

            auto nit = next(it);
            if (nit != knownTop.end()) tryFillTop(mid, *nit);
        }

        int block = hi;
        int zerosBefore = (lo == 0 ? 0 : st.getValue(lo));
        int l = (block - 1) * B + 1;
        int len = min(B, n - l + 1);
        vector<int>& p = pref[block - 1];

        int zeroCount = -1;
        if (block < m) {
            int zerosThrough = st.getValue(block);
            zeroCount = zerosThrough - zerosBefore;
            p[len] = len - zeroCount;
            normalize(p);
        } else if (p[len] != -1) {
            zeroCount = len - p[len];
        }

        int kk = k - zerosBefore;
        int offset = solveBlock(p, len, kk, zeroCount, l);
        int answer = l + offset - 1;

        if (p[offset] == -1) p[offset] = p[offset - 1];
        for (int j = offset; j <= len; ++j) {
            if (p[j] != -1) ++p[j];
        }
        normalize(p);

        if (block < m) {
            st.add(block, m - 1, -1);

            auto it = knownTop.lower_bound(block);
            if (it != knownTop.end()) {
                int b = *it;
                int a = 0;
                if (it != knownTop.begin()) a = *prev(it);
                tryFillTop(a, b);
            }
        }

        cout << "! " << answer << '\n' << flush;
    }

    return 0;
}
