#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<array<int, 3>> adj(n + 1);
    vector<int> deg(n + 1, 0);
    vector<int> parent(n + 1, 0);
    vector<array<int, 2>> children(n + 1);
    vector<int> childCnt(n + 1, 0);

    for (int i = 2; i <= n; ++i) {
        int p;
        cin >> p;
        parent[i] = p;

        adj[p][deg[p]++] = i;
        adj[i][deg[i]++] = p;

        children[p][childCnt[p]++] = i;
    }

    vector<char> alive(n + 1, 1);
    vector<int> aliveList(n);
    iota(aliveList.begin(), aliveList.end(), 1);

    vector<int> distC(n + 1), distTmp(n + 1);
    vector<int> freq(n + 1, 0);
    vector<int> sub(n + 1, 0);
    vector<int> seen(n + 1, 0);
    vector<int> que(n + 1);

    int stamp = 0;
    uint64_t rngState = 0x9e3779b97f4a7c15ULL;

    auto nextRand = [&]() -> uint64_t {
        rngState ^= rngState << 7;
        rngState ^= rngState >> 9;
        rngState ^= rngState << 8;
        return rngState;
    };

    auto bfs = [&](int source, vector<int>& dist) {
        fill(dist.begin(), dist.end(), -1);
        int head = 0, tail = 0;
        que[tail++] = source;
        dist[source] = 0;

        while (head < tail) {
            int u = que[head++];
            int nd = dist[u] + 1;
            for (int j = 0; j < deg[u]; ++j) {
                int v = adj[u][j];
                if (dist[v] == -1) {
                    dist[v] = nd;
                    que[tail++] = v;
                }
            }
        }
    };

    if (n == 1) {
        cout << "! 1\n";
        cout.flush();
        return 0;
    }

    while (aliveList.size() > 1) {
        int m = static_cast<int>(aliveList.size());

        // Subtree sums of alive vertices.
        for (int v = 1; v <= n; ++v) {
            sub[v] = alive[v] ? 1 : 0;
        }
        for (int v = n; v >= 2; --v) {
            sub[parent[v]] += sub[v];
        }

        // Weighted centroid of alive vertices.
        int centroid = 1;
        int bestMaxComponent = n + 1;
        int secondCentroid = -1;
        int secondMaxComponent = n + 1;

        for (int v = 1; v <= n; ++v) {
            int mx = m - sub[v];
            for (int j = 0; j < childCnt[v]; ++j) {
                int c = children[v][j];
                mx = max(mx, sub[c]);
            }

            if (mx < bestMaxComponent) {
                secondMaxComponent = bestMaxComponent;
                secondCentroid = centroid;
                bestMaxComponent = mx;
                centroid = v;
            } else if (mx < secondMaxComponent) {
                secondMaxComponent = mx;
                secondCentroid = v;
            }
        }

        // Distances from the weighted centroid.
        bfs(centroid, distC);

        fill(freq.begin(), freq.end(), 0);
        int maxDistC = 0;
        for (int v : aliveList) {
            int d = distC[v];
            ++freq[d];
            maxDistC = max(maxDistC, d);
        }

        int cumulative = 0;
        int criticalDist = 0;
        for (int d = 0; d <= maxDistC; ++d) {
            cumulative += freq[d];
            if (2 * cumulative >= m) {
                criticalDist = d;
                break;
            }
        }

        vector<int> sphereVertices;
        sphereVertices.reserve(m);
        for (int v : aliveList) {
            if (distC[v] == criticalDist) sphereVertices.push_back(v);
        }

        // A farthest alive vertex from the centroid.
        int far1 = aliveList[0];
        int farDist = -1;
        for (int v : aliveList) {
            if (distC[v] > farDist) {
                farDist = distC[v];
                far1 = v;
            }
        }

        bfs(far1, distTmp);
        int far2 = aliveList[0];
        int far2Dist = -1;
        for (int v : aliveList) {
            if (distTmp[v] > far2Dist) {
                far2Dist = distTmp[v];
                far2 = v;
            }
        }

        ++stamp;
        vector<int> centers;
        centers.reserve(100);

        auto addCenter = [&](int v) {
            if (v < 1 || v > n) return;
            if (seen[v] != stamp) {
                seen[v] = stamp;
                centers.push_back(v);
            }
        };

        // Vertices near the weighted centroid.
        for (int v = 1; v <= n; ++v) {
            if (distC[v] <= 2) addCenter(v);
        }

        addCenter(1);
        addCenter(far1);
        addCenter(far2);
        if (secondCentroid != -1) addCenter(secondCentroid);

        auto addEvenly = [&](const vector<int>& vec, int wanted) {
            int sz = static_cast<int>(vec.size());
            if (sz == 0) return;
            int k = min(wanted, sz);
            for (int i = 0; i < k; ++i) {
                int idx = static_cast<int>((1LL * i * sz) / k);
                addCenter(vec[idx]);
            }
        };

        // Vertices from the critical sphere around the centroid.
        addEvenly(sphereVertices, 8);

        // A few alive vertices spread through the list and at random.
        {
            int k = min(8, m);
            for (int i = 0; i < k; ++i) {
                int idx = static_cast<int>((1LL * i * m) / k);
                addCenter(aliveList[idx]);
            }
            for (int i = 0; i < k; ++i) {
                int idx = static_cast<int>(nextRand() % static_cast<uint64_t>(m));
                addCenter(aliveList[idx]);
            }
        }

        // For small candidate sets, inspect every alive vertex as a center.
        if (m <= 40) {
            for (int v : aliveList) addCenter(v);
        }

        int bestBal = -1;
        int bestU = aliveList[0];
        int bestK = 0;

        auto evaluateRange = [&](int from, int to) {
            for (int ci = from; ci < to; ++ci) {
                int u = centers[ci];
                bfs(u, distTmp);

                fill(freq.begin(), freq.end(), 0);
                int maxD = 0;
                for (int v : aliveList) {
                    int d = distTmp[v];
                    ++freq[d];
                    if (d > maxD) maxD = d;
                }

                int inside = 0;
                int localBal = -1;
                int localK = 0;

                for (int d = 0; d <= maxD; ++d) {
                    inside += freq[d];
                    if (inside > 0 && inside < m) {
                        int bal = min(inside, m - inside);
                        if (bal > localBal) {
                            localBal = bal;
                            localK = d;
                        }
                    }
                }

                if (localBal > bestBal) {
                    bestBal = localBal;
                    bestU = u;
                    bestK = localK;
                }
            }
        };

        evaluateRange(0, static_cast<int>(centers.size()));

        // If the split is somewhat unbalanced, search a few more centers.
        if (m > 40 && 1LL * bestBal * 100 < 38LL * m) {
            int oldSize = static_cast<int>(centers.size());

            // A few more critical-sphere and random alive centers.
            addEvenly(sphereVertices, 20);
            {
                int k = min(10, m);
                for (int i = 0; i < k; ++i) {
                    int idx = static_cast<int>(nextRand() % static_cast<uint64_t>(m));
                    addCenter(aliveList[idx]);
                }
            }

            // One more layer around the weighted centroid.
            for (int v = 1; v <= n; ++v) {
                if (distC[v] <= 3) addCenter(v);
            }

            evaluateRange(oldSize, static_cast<int>(centers.size()));
        }

        // Send the chosen signal.
        cout << "? " << bestU << ' ' << bestK << '\n';
        cout.flush();

        int response;
        if (!(cin >> response)) return 0;
        if (response == -1) return 0;
        if (response != 0 && response != 1) return 0;

        // Keep only candidates consistent with the response.
        bfs(bestU, distTmp);
        int writePos = 0;

        for (int v : aliveList) {
            bool inside = (distTmp[v] <= bestK);
            bool keep = (response == 1) ? inside : !inside;

            if (keep) {
                aliveList[writePos++] = v;
            } else {
                alive[v] = 0;
            }
        }

        aliveList.resize(writePos);
        if (aliveList.empty()) return 0;
    }

    cout << "! " << aliveList[0] << '\n';
    cout.flush();
    return 0;
}
