#include <bits/stdc++.h>
using namespace std;

class FastScanner {
    static constexpr int BUFSIZE = 1 << 20;
    char buffer[BUFSIZE];
    int idx = 0, size = 0;

    inline char readChar() {
        if (idx >= size) {
            size = (int)fread(buffer, 1, BUFSIZE, stdin);
            idx = 0;
            if (size == 0) return 0;
        }
        return buffer[idx++];
    }

public:
    int nextInt() {
        char c = readChar();
        while (c != '-' && (c < '0' || c > '9')) {
            if (!c) return 0;
            c = readChar();
        }
        int sign = 1;
        if (c == '-') {
            sign = -1;
            c = readChar();
        }
        int x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = readChar();
        }
        return x * sign;
    }
};

struct Edge {
    int u, v, w;
};

struct Event {
    int w;
    int x;
    int y;
    // y >= 0 : town edge to town y at city x
    // y < 0  : original MST edge (x, -y-1)
};

template <class T, class GetWeight>
void radixSort(vector<T>& a, GetWeight getWeight) {
    if (a.size() <= 1) return;

    constexpr int BASE = 1 << 16;
    constexpr uint32_t MASK = BASE - 1;

    vector<T> tmp(a.size());
    vector<int> cnt(BASE, 0);

    for (const auto& e : a) {
        ++cnt[getWeight(e) & MASK];
    }
    int pref = 0;
    for (int i = 0; i < BASE; ++i) {
        int c = cnt[i];
        cnt[i] = pref;
        pref += c;
    }
    for (const auto& e : a) {
        tmp[cnt[getWeight(e) & MASK]++] = e;
    }

    fill(cnt.begin(), cnt.end(), 0);
    for (const auto& e : tmp) {
        ++cnt[(getWeight(e) >> 16) & MASK];
    }
    pref = 0;
    for (int i = 0; i < BASE; ++i) {
        int c = cnt[i];
        cnt[i] = pref;
        pref += c;
    }
    for (const auto& e : tmp) {
        a[cnt[(getWeight(e) >> 16) & MASK]++] = e;
    }
}

struct DSU {
    vector<int> parent, sz;

    DSU() = default;
    explicit DSU(int n) { init(n); }

    void init(int n) {
        parent.resize(n);
        sz.assign(n, 1);
        iota(parent.begin(), parent.end(), 0);
    }

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (sz[a] < sz[b]) swap(a, b);
        parent[b] = a;
        sz[a] += sz[b];
        return true;
    }
};

int main() {
    FastScanner fs;

    int n = fs.nextInt();
    int m = fs.nextInt();
    int k = fs.nextInt();

    vector<Edge> edges(m);
    for (int i = 0; i < m; ++i) {
        int u = fs.nextInt() - 1;
        int v = fs.nextInt() - 1;
        int w = fs.nextInt();
        edges[i] = {u, v, w};
    }

    radixSort(edges, [](const Edge& e) -> uint32_t {
        return (uint32_t)e.w;
    });

    DSU dsu0(n);
    vector<Edge> treeEdges;
    treeEdges.reserve(max(0, n - 1));

    long long originalMST = 0;
    for (const Edge& e : edges) {
        if (dsu0.unite(e.u, e.v)) {
            treeEdges.push_back(e);
            originalMST += e.w;
            if ((int)treeEdges.size() == n - 1) break;
        }
    }

    // No optional towns.
    if (k == 0) {
        printf("%lld\n", originalMST);
        return 0;
    }

    vector<Edge>().swap(edges);

    vector<long long> activationCost(k);
    vector<Event> events;
    events.reserve((size_t)treeEdges.size() + (size_t)n * k);

    for (const Edge& e : treeEdges) {
        events.push_back({e.w, e.u, -(e.v + 1)});
    }

    for (int j = 0; j < k; ++j) {
        activationCost[j] = fs.nextInt();
        for (int i = 0; i < n; ++i) {
            int a = fs.nextInt();
            events.push_back({a, i, j});
        }
    }

    radixSort(events, [](const Event& e) -> uint32_t {
        return (uint32_t)e.w;
    });

    const int MASKS = 1 << k;
    const uint32_t ALL = (uint32_t)(MASKS - 1);

    vector<long long> cnt(MASKS, 0);
    vector<long long> lastTime(MASKS, 0);
    vector<long long> duration(MASKS, 0);

    // At threshold below all weights, all n cities are isolated with mask 0.
    cnt[0] = n;

    auto changeCount = [&](int mask, int delta, int t) {
        duration[mask] += cnt[mask] * ((long long)t - lastTime[mask]);
        lastTime[mask] = t;
        cnt[mask] += delta;
    };

    // b[j][l] = earliest threshold when towns j and l touch the same
    // component of original-MST edges.
    int b[16][16] = {};

    uint32_t need[16] = {};
    for (int j = 0; j < k; ++j) {
        need[j] = ALL & ~(1u << j);
    }
    int remainingPairs = k * (k - 1) / 2;

    auto updatePairs = [&](uint32_t mask, int t) {
        if (remainingPairs == 0) return;

        uint32_t temp = mask;
        while (temp) {
            int j = __builtin_ctz(temp);
            temp &= temp - 1;

            uint32_t candidates = need[j] & mask;
            while (candidates) {
                int l = __builtin_ctz(candidates);
                candidates &= candidates - 1;

                b[j][l] = b[l][j] = t;
                need[j] &= ~(1u << l);
                need[l] &= ~(1u << j);
                --remainingPairs;
            }
        }
    };

    DSU dsu(n);
    vector<uint32_t> componentMask(n, 0);

    int components = n;
    bool finished = false;

    for (const Event& ev : events) {
        int t = ev.w;

        if (ev.y >= 0) {
            // Town edge: add its bit to the containing original component.
            int j = ev.y;
            int root = dsu.find(ev.x);
            uint32_t oldMask = componentMask[root];
            uint32_t bit = 1u << j;

            if ((oldMask & bit) == 0) {
                uint32_t newMask = oldMask | bit;

                changeCount((int)oldMask, -1, t);
                changeCount((int)newMask, +1, t);

                componentMask[root] = newMask;
                updatePairs(newMask, t);

                if (components == 1 && newMask == ALL) {
                    finished = true;
                }
            }
        } else {
            // Original MST edge: merge two original components.
            int u = ev.x;
            int v = -ev.y - 1;

            int ru = dsu.find(u);
            int rv = dsu.find(v);

            if (ru != rv) {
                uint32_t m1 = componentMask[ru];
                uint32_t m2 = componentMask[rv];
                uint32_t newMask = m1 | m2;

                changeCount((int)m1, -1, t);
                changeCount((int)m2, -1, t);
                changeCount((int)newMask, +1, t);

                if (dsu.sz[ru] < dsu.sz[rv]) swap(ru, rv);
                dsu.parent[rv] = ru;
                dsu.sz[ru] += dsu.sz[rv];
                componentMask[ru] = newMask;

                --components;
                updatePairs(newMask, t);

                if (components == 1 && newMask == ALL) {
                    finished = true;
                }
            }
        }

        if (finished) break;
    }

    // zeta[X] = sum of duration[M] over all M subset of X
    vector<long long> zeta = duration;
    for (int bit = 0; bit < k; ++bit) {
        int bm = 1 << bit;
        for (int mask = 0; mask < MASKS; ++mask) {
            if (mask & bm) {
                zeta[mask] += zeta[mask ^ bm];
            }
        }
    }

    vector<long long> activationSum(MASKS, 0);
    for (int mask = 1; mask < MASKS; ++mask) {
        int bit = __builtin_ctz(mask);
        activationSum[mask] =
            activationSum[mask ^ (1 << bit)] + activationCost[bit];
    }

    long long answer = originalMST;

    for (int S = 1; S < MASKS; ++S) {
        // MST cost of complete graph on S with edge weights b[j][l].
        long long hubMST = 0;

        if ((S & (S - 1)) != 0) {
            int root = __builtin_ctz(S);
            int remaining = S ^ (1 << root);

            long long dist[16];
            for (int j = 0; j < k; ++j) {
                if (remaining & (1 << j)) {
                    dist[j] = b[root][j];
                }
            }

            while (remaining) {
                int bestVertex = -1;
                long long bestDist = LLONG_MAX;

                int tmp = remaining;
                while (tmp) {
                    int u = __builtin_ctz(tmp);
                    tmp &= tmp - 1;
                    if (dist[u] < bestDist) {
                        bestDist = dist[u];
                        bestVertex = u;
                    }
                }

                hubMST += bestDist;
                remaining ^= (1 << bestVertex);

                tmp = remaining;
                while (tmp) {
                    int u = __builtin_ctz(tmp);
                    tmp &= tmp - 1;
                    if (b[bestVertex][u] < dist[u]) {
                        dist[u] = b[bestVertex][u];
                    }
                }
            }
        }

        // Masks disjoint from S are exactly subsets of ALL ^ S.
        long long untouchedIntegral = zeta[(int)(ALL ^ (uint32_t)S)];

        long long total =
            activationSum[S] + untouchedIntegral + hubMST;

        answer = min(answer, total);
    }

    printf("%lld\n", answer);
    return 0;
}
