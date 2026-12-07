#include <bits/stdc++.h>
using namespace std;

struct QueryResult {
    int cnt, x, y;
};

static QueryResult askQuery(int d) {
    cout << "? " << d << '\n' << flush;
    int cnt, x, y;
    if (!(cin >> cnt)) exit(0);
    if (cnt < 0) exit(0);
    if (!(cin >> x >> y)) exit(0);
    if (x < 0 || y < 0) exit(0);
    return {cnt, x, y};
}

struct DSU {
    vector<int> p, sz;
    explicit DSU(int n = 0) : p(n + 1), sz(n + 1, 1) {
        iota(p.begin(), p.end(), 0);
    }
    int find(int v) {
        while (p[v] != v) {
            p[v] = p[p[v]];
            v = p[v];
        }
        return v;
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

// Returns a cover of the complement of a tree by at most two paths.
static vector<vector<int>> forestCover(
    const vector<int>& verts,
    const vector<vector<int>>& adj,
    vector<int>& deg,
    vector<char>& peeled,
    vector<char>& added,
    vector<int>& nxt,
    vector<int>& prv
) {
    for (int v : verts) {
        deg[v] = 0;
        peeled[v] = 0;
        added[v] = 0;
        nxt[v] = -1;
        prv[v] = -1;
    }
    for (int v : verts) {
        for (int u : adj[v]) ++deg[v];
    }

    queue<int> q;
    for (int v : verts) {
        if (deg[v] <= 1) q.push(v);
    }

    vector<int> order;
    order.reserve(verts.size());
    while (!q.empty()) {
        int v = q.front();
        q.pop();
        if (peeled[v]) continue;
        peeled[v] = 1;
        order.push_back(v);
        for (int u : adj[v]) {
            if (peeled[u]) continue;
            if (--deg[u] == 1) q.push(u);
        }
    }

    vector<int> head(2, -1), tail(2, -1);
    int paths = 0;

    for (int i = (int)order.size() - 1; i >= 0; --i) {
        int v = order[i];
        added[v] = 1;

        int forbidden = -1;
        for (int u : adj[v]) {
            if (added[u]) {
                forbidden = u;
                break;
            }
        }

        int id = -1;
        bool prepend = false;
        for (int k = 0; k < paths; ++k) {
            if (forbidden == -1 || tail[k] != forbidden) {
                id = k;
                prepend = false;
                break;
            }
            if (forbidden == -1 || head[k] != forbidden) {
                id = k;
                prepend = true;
                break;
            }
        }

        if (id == -1) {
            id = paths++;
            head[id] = tail[id] = v;
            nxt[v] = prv[v] = -1;
        } else if (!prepend) {
            int a = tail[id];
            nxt[a] = v;
            prv[v] = a;
            nxt[v] = -1;
            tail[id] = v;
        } else {
            int a = head[id];
            prv[a] = v;
            nxt[v] = a;
            prv[v] = -1;
            head[id] = v;
        }
    }

    vector<vector<int>> result;
    for (int k = 0; k < paths; ++k) {
        vector<int> path;
        for (int v = head[k]; v != -1; v = nxt[v]) {
            path.push_back(v);
        }
        result.push_back(move(path));
    }
    return result;
}

// Hamiltonian path in the complement of a graph with at most N-2 edges.
static vector<int> hamiltonianComplement(
    int N,
    const vector<vector<int>>& missing
) {
    vector<int> compId(N, -1), parent(N, -1);
    vector<vector<int>> components;
    vector<vector<int>> treeAdj(N);

    for (int s = 0; s < N; ++s) {
        if (compId[s] != -1) continue;
        int id = (int)components.size();
        components.push_back({s});
        compId[s] = id;
        parent[s] = s;

        for (size_t i = 0; i < components.back().size(); ++i) {
            int v = components.back()[i];
            for (int u : missing[v]) {
                if (compId[u] != -1) continue;
                compId[u] = id;
                parent[u] = v;
                components.back().push_back(u);
                treeAdj[v].push_back(u);
                treeAdj[u].push_back(v);
            }
        }
    }

    vector<pair<int, int>> extraEdges;
    for (int v = 0; v < N; ++v) {
        for (int u : missing[v]) {
            if (v < u && parent[u] != v && parent[v] != u) {
                extraEdges.push_back({v, u});
            }
        }
    }

    vector<int> deg(N), nxt(N, -1), prv(N, -1);
    vector<char> peeled(N), added(N);

    for (const auto& component : components) {
        auto paths = forestCover(
            component, treeAdj, deg, peeled, added, nxt, prv
        );
        for (const auto& path : paths) {
            for (int i = 0; i < (int)path.size(); ++i) {
                int v = path[i];
                nxt[v] = (i + 1 < (int)path.size() ? path[i + 1] : -1);
                prv[v] = (i == 0 ? -1 : path[i - 1]);
            }
        }
    }

    for (auto [u, v] : extraEdges) {
        if (nxt[u] == v) {
            nxt[u] = -1;
            prv[v] = -1;
        } else if (nxt[v] == u) {
            nxt[v] = -1;
            prv[u] = -1;
        }
    }

    vector<vector<int>> segments;
    vector<int> segmentComp;
    for (int v = 0; v < N; ++v) {
        if (prv[v] != -1) continue;
        vector<int> segment;
        for (int cur = v; cur != -1; cur = nxt[cur]) {
            segment.push_back(cur);
        }
        segments.push_back(move(segment));
        segmentComp.push_back(compId[v]);
    }

    int C = (int)components.size();
    vector<vector<vector<int>>> grouped(C);
    for (int i = 0; i < (int)segments.size(); ++i) {
        grouped[segmentComp[i]].push_back(move(segments[i]));
    }

    vector<int> ptr(C, 0), cnt(C);
    priority_queue<pair<int, int>> pq;
    for (int c = 0; c < C; ++c) {
        cnt[c] = (int)grouped[c].size();
        if (cnt[c]) pq.push({cnt[c], c});
    }

    vector<int> result;
    result.reserve(N);
    int last = -1;
    int remaining = (int)segmentComp.size();

    while (remaining--) {
        auto top = pq.top();
        pq.pop();
        int c;

        if (top.second == last) {
            auto second = pq.top();
            pq.pop();
            c = second.second;
            pq.push(top);
        } else {
            c = top.second;
        }

        const auto& segment = grouped[c][ptr[c]++];
        result.insert(result.end(), segment.begin(), segment.end());

        --cnt[c];
        if (cnt[c]) pq.push({cnt[c], c});
        last = c;
    }

    return result;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> remTime(n + 1, -1);
    vector<int> vertexType(n + 1, 0); // 0 = good, 1 = bad
    vector<int> reportedY(n + 1, 0);
    vector<int> removalOrder;
    removalOrder.reserve(n);

    vector<pair<int, int>> reportedEdges;
    reportedEdges.reserve(n);

    int V = n;
    int edgeUpper = n - 2;
    int timerCounter = 0;

    while (V > 1 && edgeUpper > 0) {
        QueryResult q = askQuery(V - 2);

        if (q.x != 0) {
            int x = q.x, y = q.y;
            remTime[x] = timerCounter++;
            vertexType[x] = 0;
            reportedY[x] = y;
            removalOrder.push_back(x);

            if (y != 0) {
                reportedEdges.push_back({x, y});
                edgeUpper = max(0, edgeUpper - 1);
            }
            --V;
        } else {
            QueryResult r = askQuery(0);
            int x = r.x, y = r.y;

            remTime[x] = timerCounter++;
            vertexType[x] = 1;
            reportedY[x] = y;
            removalOrder.push_back(x);
            reportedEdges.push_back({x, y});

            edgeUpper = max(0, edgeUpper - 2);
            --V;
        }

        long long maxEdges = 1LL * V * (V - 1) / 2;
        if (edgeUpper > maxEdges) edgeUpper = (int)maxEdges;
    }

    for (int v = 1; v <= n; ++v) {
        if (remTime[v] == -1) {
            remTime[v] = timerCounter++;
            vertexType[v] = 0;
            removalOrder.push_back(v);
        }
    }

    vector<vector<int>> adjReported(n + 1);
    for (auto [u, v] : reportedEdges) {
        adjReported[u].push_back(v);
        adjReported[v].push_back(u);
    }

    DSU dsu(n + 1);
    vector<int> assignDegree(n + 1, 0);
    vector<vector<int>> assignAdj(n + 1);
    vector<int> mark(n + 1, -1);

    set<pair<int, int>> available;
    int badCounter = 0;

    for (int x : removalOrder) {
        if (vertexType[x] == 0) {
            available.insert({remTime[x], x});
            continue;
        }

        ++badCounter;
        for (int y : adjReported[x]) {
            if (vertexType[y] == 0 && remTime[y] < remTime[x]) {
                mark[y] = badCounter;
            }
        }

        int g1 = -1, g2 = -1, root1 = -1;
        for (auto it = available.begin(); it != available.end(); ++it) {
            int g = it->second;
            if (mark[g] == badCounter) continue;

            int root = dsu.find(g);
            if (g1 == -1) {
                g1 = g;
                root1 = root;
            } else if (root != root1) {
                g2 = g;
                break;
            }
        }

        // The counting invariant guarantees that such g1 and g2 exist.
        if (g2 == -1) return 0;

        ++assignDegree[g1];
        ++assignDegree[g2];
        if (assignDegree[g1] == 2) {
            available.erase({remTime[g1], g1});
        }
        if (assignDegree[g2] == 2) {
            available.erase({remTime[g2], g2});
        }

        dsu.unite(g1, g2);

        assignAdj[x].push_back(g1);
        assignAdj[g1].push_back(x);
        assignAdj[x].push_back(g2);
        assignAdj[g2].push_back(x);
    }

    vector<char> visited(n + 1, 0);
    vector<vector<int>> parts;

    for (int v = 1; v <= n; ++v) {
        if (visited[v]) continue;
        if (assignAdj[v].size() == 2) continue;

        vector<int> part;
        int prev = -1, cur = v;
        while (true) {
            visited[cur] = 1;
            part.push_back(cur);

            int next = -1;
            for (int u : assignAdj[cur]) {
                if (u != prev) {
                    next = u;
                    break;
                }
            }
            if (next == -1) break;
            prev = cur;
            cur = next;
        }
        parts.push_back(move(part));
    }

    int m = (int)parts.size();
    vector<int> partOf(n + 1, -1), partSize(m);
    for (int i = 0; i < m; ++i) {
        partSize[i] = (int)parts[i].size();
        for (int v : parts[i]) partOf[v] = i;
    }

    auto isEndpoint = [&](int part, int v) {
        return partSize[part] == 1 ||
               parts[part].front() == v ||
               parts[part].back() == v;
    };

    set<pair<int, int>> incompatibilities;
    for (auto [u, v] : reportedEdges) {
        if (vertexType[u] != 0 || vertexType[v] != 0) continue;
        int a = partOf[u], b = partOf[v];
        if (a == b) continue;
        if (!isEndpoint(a, u) || !isEndpoint(b, v)) continue;
        if (a > b) swap(a, b);
        incompatibilities.insert({a, b});
    }

    vector<vector<int>> missing(m);
    for (auto [a, b] : incompatibilities) {
        missing[a].push_back(b);
        missing[b].push_back(a);
    }

    vector<int> partOrder = hamiltonianComplement(m, missing);

    vector<int> answer;
    answer.reserve(n);
    for (int part : partOrder) {
        const auto& p = parts[part];
        answer.insert(answer.end(), p.begin(), p.end());
    }

    cout << '!';
    for (int v : answer) cout << ' ' << v;
    cout << '\n' << flush;
    return 0;
}
