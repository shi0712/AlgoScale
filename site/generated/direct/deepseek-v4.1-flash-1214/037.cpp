#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using uint64 = unsigned long long;

struct Event {
    int64 pos;
    int col;
    int delta;

    bool operator<(const Event& other) const {
        return pos < other.pos;
    }
};

struct Segment {
    int64 len;
    int mask; // 0 = none, 1 = column 1, 2 = column 2, 3 = both
};

struct PathData {
    vector<int64> base;
    vector<int64> gap;
};

static uint64 splitmix64(uint64 x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

class PersistentMultiset {
private:
    struct Node {
        int left;
        int right;
        uint64 data; // internal node: hash; leaf: count
    };

    int coordCount;
    vector<uint64> rnd;
    vector<Node> tree;

    uint64 subtreeHash(int node, int l, int r) const {
        if (node == 0) return 0;
        if (l == r) return tree[node].data * rnd[l];
        return tree[node].data;
    }

public:
    PersistentMultiset(int coordCount_, vector<uint64> rnd_, size_t reserveNodes)
        : coordCount(coordCount_), rnd(std::move(rnd_)) {
        tree.reserve(reserveNodes);
        tree.push_back({0, 0, 0}); // null node
    }

    void reset() {
        tree.clear();
        tree.push_back({0, 0, 0});
    }

    int update(int prev, int pos, int l, int r) {
        if (l == r) {
            uint64 cnt = (prev ? tree[prev].data : 0ULL) + 1ULL;
            tree.push_back({0, 0, cnt});
            return (int)tree.size() - 1;
        }

        int mid = (l + r) >> 1;
        int oldLeft = prev ? tree[prev].left : 0;
        int oldRight = prev ? tree[prev].right : 0;

        int newLeft = oldLeft;
        int newRight = oldRight;

        if (pos <= mid) {
            newLeft = update(oldLeft, pos, l, mid);
        } else {
            newRight = update(oldRight, pos, mid + 1, r);
        }

        uint64 h = subtreeHash(newLeft, l, mid)
                 + subtreeHash(newRight, mid + 1, r);

        tree.push_back({newLeft, newRight, h});
        return (int)tree.size() - 1;
    }

    // Compares (rootA + one element at idxA) and (rootB + one element at idxB).
    // Returns positive if A is lexicographically larger as a descending multiset.
    int compareInserted(int rootA, int idxA, int rootB, int idxB) const {
        int a = rootA;
        int b = rootB;
        int l = 0;
        int r = coordCount - 1;

        bool insA = true;
        bool insB = true;

        while (l < r) {
            int mid = (l + r) >> 1;

            int ar = a ? tree[a].right : 0;
            int br = b ? tree[b].right : 0;

            uint64 hashA = subtreeHash(ar, mid + 1, r);
            uint64 hashB = subtreeHash(br, mid + 1, r);

            bool inRightA = insA && (idxA > mid);
            bool inRightB = insB && (idxB > mid);

            if (inRightA) hashA += rnd[idxA];
            if (inRightB) hashB += rnd[idxB];

            if (hashA != hashB) {
                // The highest differing coordinate is in the right half.
                a = ar;
                b = br;
                l = mid + 1;
                insA = inRightA;
                insB = inRightB;
            } else {
                int al = a ? tree[a].left : 0;
                int bl = b ? tree[b].left : 0;

                a = al;
                b = bl;
                r = mid;
                insA = insA && (idxA <= mid);
                insB = insB && (idxB <= mid);
            }
        }

        uint64 countA = (a ? tree[a].data : 0ULL) + (insA ? 1ULL : 0ULL);
        uint64 countB = (b ? tree[b].data : 0ULL) + (insB ? 1ULL : 0ULL);

        if (countA > countB) return 1;
        if (countA < countB) return -1;
        return 0;
    }
};

static void buildPathFromComponent(const vector<Segment>& comp,
                                   vector<PathData>& paths) {
    vector<int64> bases;
    vector<int> colors;
    vector<int64> gaps;

    int64 pendingFlexible = 0;

    for (const Segment& seg : comp) {
        if (seg.mask == 3) {
            pendingFlexible += seg.len;
            continue;
        }

        int color = seg.mask; // 1 or 2
        int64 len = seg.len;

        if (bases.empty()) {
            bases.push_back(pendingFlexible + len);
            colors.push_back(color);
            pendingFlexible = 0;
        } else if (colors.back() == color) {
            // Assigning the intermediate flexible part to this same color
            // merges the two runs and is always strictly better.
            bases.back() += pendingFlexible + len;
            pendingFlexible = 0;
        } else {
            gaps.push_back(pendingFlexible);
            bases.push_back(len);
            colors.push_back(color);
            pendingFlexible = 0;
        }
    }

    if (bases.empty()) {
        // The whole component is black in both columns.
        bases.push_back(pendingFlexible);
    } else {
        // Boundary flexible part is always assigned to the only neighboring run.
        bases.back() += pendingFlexible;
    }

    paths.push_back({std::move(bases), std::move(gaps)});
}

static vector<int64> solvePath(const PathData& path,
                               PersistentMultiset& pst,
                               const vector<int64>& coords) {
    const vector<int64>& a = path.base;
    const vector<int64>& w = path.gap;
    const int m = (int)a.size();
    const int C = (int)coords.size();

    if (m == 1) {
        return {a[0]};
    }

    auto getIndex = [&](int64 v) -> int {
        return (int)(lower_bound(coords.begin(), coords.end(), v) - coords.begin());
    };

    pst.reset();

    // z_i = 1 means edge i is assigned to its left endpoint;
    // z_i = 0 means it is assigned to its right endpoint.
    vector<array<int, 2>> parent(m);
    for (auto& x : parent) x = {-1, -1};

    int roots[2];
    roots[0] = pst.update(0, getIndex(a[0]), 0, C - 1);
    roots[1] = pst.update(0, getIndex(a[0] + w[0]), 0, C - 1);

    // Process vertices 1 .. m-2.
    for (int i = 1; i <= m - 2; ++i) {
        int newRoots[2];

        for (int b = 0; b <= 1; ++b) {
            // Previous state p = 0: left edge is assigned to vertex i.
            int64 val0 = a[i] + w[i - 1] + (b ? w[i] : 0);
            // Previous state p = 1: left edge is assigned to vertex i-1.
            int64 val1 = a[i] + (b ? w[i] : 0);

            int idx0 = getIndex(val0);
            int idx1 = getIndex(val1);

            int cmp = pst.compareInserted(roots[0], idx0, roots[1], idx1);
            int chosenPrev = (cmp >= 0 ? 0 : 1);
            parent[i][b] = chosenPrev;

            int64 chosenVal = (chosenPrev == 0 ? val0 : val1);
            newRoots[b] = pst.update(roots[chosenPrev],
                                     getIndex(chosenVal),
                                     0, C - 1);
        }

        roots[0] = newRoots[0];
        roots[1] = newRoots[1];
    }

    // Final vertex m-1.
    int last = m - 1;
    int64 finalVal0 = a[last] + w[m - 2]; // z_{m-2} = 0 assigns edge to last
    int64 finalVal1 = a[last];            // z_{m-2} = 1 assigns edge to previous

    int idxFinal0 = getIndex(finalVal0);
    int idxFinal1 = getIndex(finalVal1);

    int finalCmp = pst.compareInserted(roots[0], idxFinal0,
                                       roots[1], idxFinal1);
    int finalState = (finalCmp >= 0 ? 0 : 1);

    vector<int> z(m - 1);
    z[m - 2] = finalState;

    for (int i = m - 2; i >= 1; --i) {
        z[i - 1] = parent[i][z[i]];
    }

    vector<int64> loads(m);
    for (int i = 0; i < m; ++i) {
        int64 x = a[i];

        if (i > 0 && z[i - 1] == 0) {
            x += w[i - 1];
        }
        if (i + 1 < m && z[i] == 1) {
            x += w[i];
        }

        loads[i] = x;
    }

    return loads;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        int n, m;
        cin >> n >> m;

        vector<Event> events;
        events.reserve(2 * (n + m));

        for (int i = 0; i < n; ++i) {
            int64 l, r;
            cin >> l >> r;
            events.push_back({l, 0, +1});
            events.push_back({r + 1, 0, -1});
        }

        for (int i = 0; i < m; ++i) {
            int64 l, r;
            cin >> l >> r;
            events.push_back({l, 1, +1});
            events.push_back({r + 1, 1, -1});
        }

        sort(events.begin(), events.end());

        // Sweep line: build maximal constant-availability segments.
        vector<Segment> raw;
        raw.reserve(events.size() + 1);

        auto addRawSegment = [&](int mask, int64 len) {
            if (len <= 0) return;
            if (!raw.empty() && raw.back().mask == mask) {
                raw.back().len += len;
            } else {
                raw.push_back({len, mask});
            }
        };

        int cnt[2] = {0, 0};
        int mask = 0;
        int64 prev = events[0].pos;

        size_t ptr = 0;
        while (ptr < events.size()) {
            int64 pos = events[ptr].pos;

            if (pos > prev) {
                addRawSegment(mask, pos - prev);
            }

            while (ptr < events.size() && events[ptr].pos == pos) {
                cnt[events[ptr].col] += events[ptr].delta;
                ++ptr;
            }

            mask = (cnt[0] > 0 ? 1 : 0) | (cnt[1] > 0 ? 2 : 0);
            prev = pos;
        }

        // Split at empty rows and reduce every component to a path allocation problem.
        vector<PathData> paths;
        vector<Segment> currentComponent;

        for (const Segment& seg : raw) {
            if (seg.mask == 0) {
                if (!currentComponent.empty()) {
                    buildPathFromComponent(currentComponent, paths);
                    currentComponent.clear();
                }
            } else {
                currentComponent.push_back(seg);
            }
        }

        if (!currentComponent.empty()) {
            buildPathFromComponent(currentComponent, paths);
        }

        // Free memory before constructing the persistent segment tree.
        vector<Event>().swap(events);
        vector<Segment>().swap(raw);
        vector<Segment>().swap(currentComponent);

        int maxPathSize = 0;
        vector<int64> coordinates;

        for (const PathData& p : paths) {
            int sz = (int)p.base.size();
            if (sz >= 2) maxPathSize = max(maxPathSize, sz);

            if (sz == 1) {
                coordinates.push_back(p.base[0]);
            } else {
                for (int i = 0; i < sz; ++i) {
                    coordinates.push_back(p.base[i]);

                    if (i > 0) {
                        coordinates.push_back(p.base[i] + p.gap[i - 1]);
                    }
                    if (i + 1 < sz) {
                        coordinates.push_back(p.base[i] + p.gap[i]);
                    }
                    if (i > 0 && i + 1 < sz) {
                        coordinates.push_back(p.base[i] + p.gap[i - 1] + p.gap[i]);
                    }
                }
            }
        }

        vector<int64> answer;

        if (maxPathSize == 0) {
            for (const PathData& p : paths) {
                answer.push_back(p.base[0]);
            }
        } else {
            sort(coordinates.begin(), coordinates.end());
            coordinates.erase(unique(coordinates.begin(), coordinates.end()),
                              coordinates.end());

            int C = (int)coordinates.size();

            vector<uint64> rnd(C);
            uint64 seed = 0x123456789abcdef0ULL
                        ^ (uint64)chrono::steady_clock::now()
                              .time_since_epoch().count();
            for (int i = 0; i < C; ++i) {
                rnd[i] = splitmix64(seed + (uint64)i * 0x9e3779b97f4a7c15ULL);
            }

            int lg = 0;
            while ((1LL << lg) < C) ++lg;
            int levels = lg + 1;

            size_t reserveNodes =
                1 + (size_t)(2 * maxPathSize + 5) * (size_t)levels;

            PersistentMultiset pst(C, std::move(rnd), reserveNodes);

            answer.reserve(paths.size() + maxPathSize);

            for (const PathData& p : paths) {
                vector<int64> loads = solvePath(p, pst, coordinates);
                for (int64 x : loads) {
                    answer.push_back(x);
                }
            }
        }

        sort(answer.begin(), answer.end(), greater<int64>());

        cout << answer.size() << '\n';
        for (size_t i = 0; i < answer.size(); ++i) {
            if (i) cout << ' ';
            cout << answer[i];
        }
        cout << '\n';
    }

    return 0;
}
