#include <bits/stdc++.h>
using namespace std;

struct SplitMix64 {
    static uint64_t splitmix64(uint64_t x) {
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }
    size_t operator()(uint64_t x) const {
        static const uint64_t FIXED_RANDOM =
            chrono::steady_clock::now().time_since_epoch().count();
        return splitmix64(x + FIXED_RANDOM);
    }
};

struct DSU {
    vector<int> p, sz;
    DSU(int n = 0) { init(n); }
    void init(int n) {
        p.resize(n + 1);
        sz.assign(n + 1, 1);
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) {
        while (p[x] != x) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    }
    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (sz[a] < sz[b]) swap(a, b);
        p[b] = a;
        sz[a] += sz[b];
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 2) {
        cout << "! 1 2\n";
        cout.flush();
        return 0;
    }

    vector<char> isSeed(n + 1, false);
    vector<char> isPeeled(n + 1, false);
    vector<int> outNonNeighbor(n + 1, 0);
    vector<int> eventOrder;
    eventOrder.reserve(n);
    vector<int> eventPosition(n + 1, -1);

    int remaining = n;
    long long upperRemainingEdges = n - 2;

    auto query = [&](int d) -> pair<int, int> {
        cout << "? " << d << '\n';
        cout.flush();
        int v, u;
        if (!(cin >> v >> u)) {
            return {-1, -1};
        }
        if (v < 0 || u < 0) return {-1, -1};
        return {v, u};
    };

    while (remaining > 1) {
        // Try to remove a vertex having current complement-degree at most 1.
        int d1 = max(0, remaining - 2);
        auto [v, u] = query(d1);
        if (v == -1) return 0;

        if (v != 0) {
            isPeeled[v] = true;
            outNonNeighbor[v] = u;
            eventPosition[v] = (int)eventOrder.size();
            eventOrder.push_back(v);

            if (u != 0) --upperRemainingEdges;
            if (upperRemainingEdges < 0) upperRemainingEdges = 0;

            --remaining;
            continue;
        }

        // No vertex has complement-degree <= 1. Pick a guaranteed low-degree one.
        long long Kll = (2 * upperRemainingEdges) / remaining;
        int K = (int)min<long long>(remaining - 1, max(0LL, Kll));
        int dK = remaining - 1 - K;
        if (dK < 0) dK = 0;

        auto [sv, su] = query(dK);
        if (sv == -1) return 0;

        if (sv == 0) {
            // Defensive fallback; the averaging bound guarantees success.
            sv = 0;
            auto [fv, fu] = query(0);
            if (fv == -1) return 0;
            if (fv == 0) return 0;
            sv = fv;
            su = fu;
        }

        isSeed[sv] = true;
        outNonNeighbor[sv] = 0;
        eventPosition[sv] = (int)eventOrder.size();
        eventOrder.push_back(sv);

        // At least one incident complement edge was removed.
        (void)su;
        --upperRemainingEdges;
        if (upperRemainingEdges < 0) upperRemainingEdges = 0;

        --remaining;
    }

    int lastVertex = -1;
    for (int i = 1; i <= n; ++i) {
        if (eventPosition[i] == -1) {
            lastVertex = i;
            break;
        }
    }
    isPeeled[lastVertex] = true;
    outNonNeighbor[lastVertex] = 0;
    eventPosition[lastVertex] = (int)eventOrder.size();
    eventOrder.push_back(lastVertex);

    auto edgeKey = [](int a, int b) -> uint64_t {
        if (a > b) swap(a, b);
        return (uint64_t(uint32_t(a)) << 32) | uint32_t(b);
    };

    unordered_set<uint64_t, SplitMix64> forbidden;
    forbidden.reserve(2 * n + 16);
    forbidden.max_load_factor(0.7f);

    // Known complement edges between peeled vertices.
    for (int v = 1; v <= n; ++v) {
        if (!isPeeled[v]) continue;
        int u = outNonNeighbor[v];
        if (u != 0 && isPeeled[u]) {
            forbidden.insert(edgeKey(v, u));
        }
    }

    auto compatible = [&](int a, int b) -> bool {
        return forbidden.find(edgeKey(a, b)) == forbidden.end();
    };

    // Assign two earlier peeled neighbors to every seed, forming disjoint paths.
    vector<array<int, 2>> seedAnchors(n + 1, array<int, 2>{0, 0});
    vector<vector<int>> anchorSeeds(n + 1);
    vector<int> capacity(n + 1, 0);

    DSU dsu(n);
    set<int> available;

    for (int v : eventOrder) {
        if (isPeeled[v]) {
            capacity[v] = 2;
            available.insert(v);
            continue;
        }

        // v is a seed.
        int first = -1, second = -1;
        int firstRoot = -1;

        for (int x : available) {
            if (outNonNeighbor[x] == v) continue;

            if (first == -1) {
                first = x;
                firstRoot = dsu.find(x);
            } else {
                if (dsu.find(x) != firstRoot) {
                    second = x;
                    break;
                }
            }
        }

        // The counting bounds guarantee that such a pair exists.
        if (first == -1 || second == -1) {
            return 0;
        }

        seedAnchors[v] = {first, second};
        anchorSeeds[first].push_back(v);
        anchorSeeds[second].push_back(v);

        if (--capacity[first] == 0) available.erase(first);
        if (--capacity[second] == 0) available.erase(second);

        dsu.unite(first, second);
    }

    // Build path components consisting of peeled-seed-peeled-...
    vector<vector<int>> baseBlocks;
    vector<char> visitedPeel(n + 1, false);
    vector<char> visitedSeed(n + 1, false);

    auto traverseFrom = [&](int start) {
        vector<int> seq;
        int cur = start;
        int prevSeed = -1;

        while (true) {
            seq.push_back(cur);
            visitedPeel[cur] = true;

            int nextSeed = -1;
            for (int s : anchorSeeds[cur]) {
                if (s != prevSeed && !visitedSeed[s]) {
                    nextSeed = s;
                    break;
                }
            }

            if (nextSeed == -1) break;

            visitedSeed[nextSeed] = true;
            seq.push_back(nextSeed);

            int a = seedAnchors[nextSeed][0];
            int b = seedAnchors[nextSeed][1];
            int nxt = (a == cur ? b : a);

            prevSeed = nextSeed;
            cur = nxt;
        }

        baseBlocks.push_back(std::move(seq));
    };

    // First start from all endpoints of the alternating components.
    for (int v = 1; v <= n; ++v) {
        if (!isPeeled[v] || visitedPeel[v]) continue;
        if (anchorSeeds[v].size() <= 1) {
            traverseFrom(v);
        }
    }

    // Any remaining component (defensive).
    for (int v = 1; v <= n; ++v) {
        if (!isPeeled[v] || visitedPeel[v]) continue;
        traverseFrom(v);
    }

    int M = (int)baseBlocks.size();

    auto concatenate = [&](const vector<int>& ord,
                           const vector<vector<int>>& blk) {
        vector<int> path;
        path.reserve(n);
        for (int id : ord) {
            for (int x : blk[id]) path.push_back(x);
        }
        return path;
    };

    auto verify = [&](const vector<int>& path) -> bool {
        if ((int)path.size() != n) return false;

        vector<char> seen(n + 1, false);
        for (int x : path) {
            if (x < 1 || x > n || seen[x]) return false;
            seen[x] = true;
        }

        for (int i = 0; i + 1 < n; ++i) {
            int a = path[i], b = path[i + 1];

            if (isSeed[a] && isSeed[b]) return false;

            if (isSeed[a] || isSeed[b]) {
                int s = isSeed[a] ? a : b;
                int p = isSeed[a] ? b : a;

                if (!isPeeled[p]) return false;
                if (eventPosition[p] >= eventPosition[s]) return false;
                if (outNonNeighbor[p] == s) return false;
            } else {
                if (!compatible(a, b)) return false;
            }
        }
        return true;
    };

    vector<int> answer;
    bool solved = false;

    int maxRetries = 80;

    for (int attempt = 0; attempt < maxRetries && !solved; ++attempt) {
        vector<vector<int>> blk = baseBlocks;

        vector<int> multi;
        for (int i = 0; i < M; ++i) {
            if ((int)blk[i].size() > 1) multi.push_back(i);
        }

        deque<int> ord;
        vector<int> pending;
        bool badStart = false;

        if (!multi.empty()) {
            int initial = multi[attempt % (int)multi.size()];
            ord.push_back(initial);
            for (int i = 0; i < M; ++i) {
                if (i != initial) pending.push_back(i);
            }
        } else {
            // All blocks are singletons. Choose two different complement components if possible.
            int initial = attempt % M;
            int partner = -1;

            for (int j = 0; j < M; ++j) {
                if (j == initial) continue;
                int a = blk[initial][0];
                int b = blk[j][0];
                if (compatible(a, b)) {
                    partner = j;
                    break;
                }
            }

            if (partner == -1) {
                badStart = true;
            } else {
                ord.push_back(initial);
                ord.push_back(partner);
                for (int i = 0; i < M; ++i) {
                    if (i != initial && i != partner) pending.push_back(i);
                }
            }
        }

        if (badStart) continue;

        if (attempt > 0) {
            mt19937 rng(712367821u + attempt * 998244353u);
            shuffle(pending.begin(), pending.end(), rng);
        }

        auto currentLeft = [&]() -> int {
            return blk[ord.front()].front();
        };
        auto currentRight = [&]() -> int {
            return blk[ord.back()].back();
        };

        auto tryAdd = [&](int id) -> bool {
            int L = currentLeft();
            int R = currentRight();
            int a = blk[id].front();
            int b = blk[id].back();

            // Append to the right.
            if (compatible(R, a)) {
                ord.push_back(id);
                return true;
            }
            if (a != b && compatible(R, b)) {
                reverse(blk[id].begin(), blk[id].end());
                ord.push_back(id);
                return true;
            }

            // Prepend to the left.
            if (compatible(b, L)) {
                ord.push_front(id);
                return true;
            }
            if (a != b && compatible(a, L)) {
                reverse(blk[id].begin(), blk[id].end());
                ord.push_front(id);
                return true;
            }

            return false;
        };

        int deferred = -1;
        bool failed = false;

        for (int id : pending) {
            if (deferred != -1) {
                if (tryAdd(deferred)) deferred = -1;
            }

            if (deferred == -1) {
                if (!tryAdd(id)) {
                    // Only a singleton can be deferred here.
                    if ((int)blk[id].size() != 1) {
                        failed = true;
                        break;
                    }
                    deferred = id;
                }
            } else {
                // Try adding the new block while one singleton is deferred.
                if (!tryAdd(id)) {
                    // Forest structure implies two distinct singletons cannot both fail.
                    failed = true;
                    break;
                }
            }
        }

        if (failed) continue;

        if (deferred != -1) {
            if (tryAdd(deferred)) {
                deferred = -1;
            }
        }

        vector<int> ordVec(ord.begin(), ord.end());

        if (deferred == -1) {
            vector<int> path = concatenate(ordVec, blk);
            if (verify(path)) {
                answer = std::move(path);
                solved = true;
            }
            continue;
        }

        // One singleton x remains and is incompatible with both global endpoints.
        int xId = deferred;
        int x = blk[xId][0];
        int curM = (int)ordVec.size();

        int L = blk[ordVec.front()].front();
        int R = blk[ordVec.back()].back();

        // 1) Insert x into an internal block boundary.
        bool repaired = false;
        for (int i = 0; i + 1 < curM && !repaired; ++i) {
            int u = blk[ordVec[i]].back();
            int v = blk[ordVec[i + 1]].front();

            if (compatible(u, x) && compatible(x, v)) {
                vector<int> newOrd;
                newOrd.reserve(curM + 1);
                for (int j = 0; j <= i; ++j) newOrd.push_back(ordVec[j]);
                newOrd.push_back(xId);
                for (int j = i + 1; j < curM; ++j) newOrd.push_back(ordVec[j]);

                vector<int> path = concatenate(newOrd, blk);
                if (verify(path)) {
                    answer = std::move(path);
                    solved = true;
                    repaired = true;
                }
            }
        }
        if (repaired) continue;

        // 2) Rotate at a boundary and put x at a global endpoint.
        for (int i = 0; i + 1 < curM && !repaired; ++i) {
            int u = blk[ordVec[i]].back();
            int v = blk[ordVec[i + 1]].front();

            // Attach x to v.
            if (compatible(v, x)) {
                if (compatible(R, L)) {
                    vector<int> newOrd;
                    newOrd.reserve(curM + 1);
                    newOrd.push_back(xId);
                    for (int j = i + 1; j < curM; ++j) newOrd.push_back(ordVec[j]);
                    for (int j = 0; j <= i; ++j) newOrd.push_back(ordVec[j]);

                    vector<int> path = concatenate(newOrd, blk);
                    if (verify(path)) {
                        answer = std::move(path);
                        solved = true;
                        repaired = true;
                        break;
                    }
                } else if (compatible(R, u)) {
                    vector<vector<int>> blk2 = blk;
                    vector<int> newOrd;
                    newOrd.reserve(curM + 1);
                    newOrd.push_back(xId);
                    for (int j = i + 1; j < curM; ++j) newOrd.push_back(ordVec[j]);
                    for (int j = i; j >= 0; --j) {
                        int id = ordVec[j];
                        reverse(blk2[id].begin(), blk2[id].end());
                        newOrd.push_back(id);
                    }

                    vector<int> path = concatenate(newOrd, blk2);
                    if (verify(path)) {
                        answer = std::move(path);
                        solved = true;
                        repaired = true;
                        break;
                    }
                }
            }

            // Attach x to u.
            if (compatible(u, x)) {
                if (compatible(L, v)) {
                    vector<vector<int>> blk2 = blk;
                    vector<int> newOrd;
                    newOrd.reserve(curM + 1);
                    newOrd.push_back(xId);
                    for (int j = i; j >= 0; --j) {
                        int id = ordVec[j];
                        reverse(blk2[id].begin(), blk2[id].end());
                        newOrd.push_back(id);
                    }
                    for (int j = i + 1; j < curM; ++j) newOrd.push_back(ordVec[j]);

                    vector<int> path = concatenate(newOrd, blk2);
                    if (verify(path)) {
                        answer = std::move(path);
                        solved = true;
                        repaired = true;
                        break;
                    }
                } else if (compatible(L, R)) {
                    vector<vector<int>> blk2 = blk;
                    vector<int> newOrd;
                    newOrd.reserve(curM + 1);
                    newOrd.push_back(xId);
                    for (int j = i; j >= 0; --j) {
                        int id = ordVec[j];
                        reverse(blk2[id].begin(), blk2[id].end());
                        newOrd.push_back(id);
                    }
                    for (int j = curM - 1; j >= i + 1; --j) {
                        int id = ordVec[j];
                        reverse(blk2[id].begin(), blk2[id].end());
                        newOrd.push_back(id);
                    }

                    vector<int> path = concatenate(newOrd, blk2);
                    if (verify(path)) {
                        answer = std::move(path);
                        solved = true;
                        repaired = true;
                        break;
                    }
                }
            }
        }
        if (repaired) continue;

        // 3) Break an internal anchor-seed link, make a seed a global endpoint,
        //    attach x to that internal anchor, and join the two global ends.
        if (compatible(L, R)) {
            for (int k = 0; k < curM && !repaired; ++k) {
                int id = ordVec[k];
                const vector<int>& seq = blk[id];

                for (int pos = 2; pos + 2 < (int)seq.size(); pos += 2) {
                    int y = seq[pos];
                    if (!isPeeled[y]) continue;
                    if (!compatible(y, x)) continue;

                    vector<int> path;
                    path.reserve(n);

                    // Start at the seed immediately left of y.
                    for (int t = pos - 1; t >= 0; --t) {
                        path.push_back(seq[t]);
                    }

                    // Previous blocks in reverse.
                    for (int j = k - 1; j >= 0; --j) {
                        int bid = ordVec[j];
                        for (int t = (int)blk[bid].size() - 1; t >= 0; --t) {
                            path.push_back(blk[bid][t]);
                        }
                    }

                    // Later blocks in reverse.
                    for (int j = curM - 1; j >= k + 1; --j) {
                        int bid = ordVec[j];
                        for (int t = (int)blk[bid].size() - 1; t >= 0; --t) {
                            path.push_back(blk[bid][t]);
                        }
                    }

                    // Right part of the split block, in reverse, ending at y.
                    for (int t = (int)seq.size() - 1; t >= pos; --t) {
                        path.push_back(seq[t]);
                    }

                    // x at the other global endpoint.
                    path.push_back(x);

                    if (verify(path)) {
                        answer = std::move(path);
                        solved = true;
                        repaired = true;
                        break;
                    }
                }
            }
        }
    }

    if (!solved) {
        // Should be unreachable under the counting guarantees.
        return 0;
    }

    cout << '!';
    for (int v : answer) {
        cout << ' ' << v;
    }
    cout << '\n';
    cout.flush();
    return 0;
}
