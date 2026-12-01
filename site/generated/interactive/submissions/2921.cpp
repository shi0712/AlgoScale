#include <bits/stdc++.h>
using namespace std;

static int n, m;
static vector<int> eu, ev;
static vector<signed char> state;
static vector<char> inBaseTree;
static vector<int> baseTree, candidates;
static vector<int> royalDSU, localDSU;

static int royalCount = 0;
static int decidedCount = 0;
static int unknownBaseEdges = 0;
static int baseAnswer = 0;
static bool baseAnswerKnown = false;

static int findRoyal(int x) {
    while (royalDSU[x] != x) {
        royalDSU[x] = royalDSU[royalDSU[x]];
        x = royalDSU[x];
    }
    return x;
}

static int findLocal(int x) {
    while (localDSU[x] != x) {
        localDSU[x] = localDSU[localDSU[x]];
        x = localDSU[x];
    }
    return x;
}

[[noreturn]] static void finish() {
    cout << "!";
    for (int e = 0; e < m; ++e) {
        if (state[e] == 1) cout << ' ' << e;
    }
    cout << endl;
    exit(0);
}

static int ask(const vector<int>& edges) {
    cout << "?";
    for (int e : edges) cout << ' ' << e;
    cout << endl;

    int answer;
    if (!(cin >> answer) || answer < 0) exit(0);
    return answer;
}

static void setNonRoyal(int e) {
    if (state[e] != 0) return;
    state[e] = 2;
    ++decidedCount;
    if (inBaseTree[e]) --unknownBaseEdges;
}

static void setRoyal(int e) {
    if (state[e] != 0) return;

    state[e] = 1;
    ++royalCount;
    ++decidedCount;
    if (inBaseTree[e]) --unknownBaseEdges;

    int a = findRoyal(eu[e]);
    int b = findRoyal(ev[e]);
    if (a != b) royalDSU[a] = b;

    if (royalCount == n - 1) finish();
}

static void compactCandidates() {
    size_t write = 0;

    for (int e : candidates) {
        if (state[e] != 0) continue;

        if (findRoyal(eu[e]) == findRoyal(ev[e])) {
            setNonRoyal(e);
        } else {
            candidates[write++] = e;
        }
    }

    candidates.resize(write);
}

static vector<int> head, nxt, to, edgeId;
static vector<int> tin, low, componentIndex, bridges;
static int timerValue;

static void bridgeDFS(int v, int parentArc) {
    tin[v] = low[v] = timerValue++;

    for (int arc = head[v]; arc != -1; arc = nxt[arc]) {
        if (parentArc != -1 && arc == (parentArc ^ 1)) continue;

        int u = to[arc];
        if (tin[u] != 0) {
            low[v] = min(low[v], tin[u]);
        } else {
            bridgeDFS(u, arc);
            low[v] = min(low[v], low[u]);

            if (low[u] > tin[v]) {
                bridges.push_back(edgeId[arc]);
            }
        }
    }
}

static void inferBridges() {
    compactCandidates();

    componentIndex.assign(n, -1);
    int componentCount = 0;

    for (int v = 0; v < n; ++v) {
        int root = findRoyal(v);
        if (componentIndex[root] == -1) {
            componentIndex[root] = componentCount++;
        }
    }

    head.assign(componentCount, -1);
    nxt.assign(2 * candidates.size(), -1);
    to.assign(2 * candidates.size(), 0);
    edgeId.assign(2 * candidates.size(), 0);

    int arcCount = 0;
    for (int e : candidates) {
        int a = componentIndex[findRoyal(eu[e])];
        int b = componentIndex[findRoyal(ev[e])];

        to[arcCount] = b;
        edgeId[arcCount] = e;
        nxt[arcCount] = head[a];
        head[a] = arcCount++;

        to[arcCount] = a;
        edgeId[arcCount] = e;
        nxt[arcCount] = head[b];
        head[b] = arcCount++;
    }

    tin.assign(componentCount, 0);
    low.assign(componentCount, 0);
    bridges.clear();
    timerValue = 1;

    for (int v = 0; v < componentCount; ++v) {
        if (tin[v] == 0) bridgeDFS(v, -1);
    }

    for (int e : bridges) {
        if (state[e] == 0) setRoyal(e);
    }

    compactCandidates();
}

static bool deduceBaseExtremes() {
    if (!baseAnswerKnown || unknownBaseEdges == 0) return false;

    int knownRoyal = 0;
    vector<int> unknown;

    for (int e : baseTree) {
        if (state[e] == 1) ++knownRoyal;
        else if (state[e] == 0) unknown.push_back(e);
    }

    int remainingRoyal = baseAnswer - knownRoyal;
    if (remainingRoyal == 0) {
        for (int e : unknown) setNonRoyal(e);
        return !unknown.empty();
    }

    if (remainingRoyal == static_cast<int>(unknown.size())) {
        for (int e : unknown) setRoyal(e);
        return !unknown.empty();
    }

    return false;
}

static void propagate() {
    while (true) {
        inferBridges();
        if (!deduceBaseExtremes()) break;
    }
}

static int askSwap(int removedEdge, int addedEdge) {
    vector<int> query;
    query.reserve(n - 1);

    for (int e : baseTree) {
        if (e != removedEdge) query.push_back(e);
    }
    query.push_back(addedEdge);

    return ask(query);
}

static int queryForest(const vector<int>& forest) {
    localDSU.resize(n);
    iota(localDSU.begin(), localDSU.end(), 0);

    vector<int> query;
    query.reserve(n - 1);

    for (int e : forest) {
        int a = findLocal(eu[e]);
        int b = findLocal(ev[e]);
        if (a != b) {
            localDSU[a] = b;
            query.push_back(e);
        }
    }

    int knownRoyalFiller = 0;

    for (int e : baseTree) {
        int a = findLocal(eu[e]);
        int b = findLocal(ev[e]);
        if (a != b) {
            localDSU[a] = b;
            query.push_back(e);
            if (state[e] == 1) ++knownRoyalFiller;
        }
    }

    return ask(query) - knownRoyalFiller;
}

static void resolveForest(const vector<int>& edges, int totalRoyal) {
    vector<int> unknown;
    unknown.reserve(edges.size());

    for (int e : edges) {
        if (state[e] == 0) {
            unknown.push_back(e);
        } else if (state[e] == 1) {
            --totalRoyal;
        }
    }

    if (unknown.empty()) return;

    if (totalRoyal == 0) {
        for (int e : unknown) setNonRoyal(e);
        return;
    }

    if (totalRoyal == static_cast<int>(unknown.size())) {
        for (int e : unknown) setRoyal(e);
        return;
    }

    size_t middle = unknown.size() / 2;
    vector<int> left(unknown.begin(), unknown.begin() + middle);
    vector<int> right(unknown.begin() + middle, unknown.end());

    int minimumLeft =
        max(0, totalRoyal - static_cast<int>(right.size()));
    int maximumLeft =
        min(totalRoyal, static_cast<int>(left.size()));

    int leftRoyal;
    if (minimumLeft == maximumLeft) {
        leftRoyal = minimumLeft;
    } else {
        leftRoyal = queryForest(left);
    }

    resolveForest(left, leftRoyal);
    resolveForest(right, totalRoyal - leftRoyal);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n >> m)) return 0;

    eu.resize(m);
    ev.resize(m);

    vector<vector<pair<int, int>>> adjacency(n);

    for (int e = 0; e < m; ++e) {
        cin >> eu[e] >> ev[e];
        adjacency[eu[e]].push_back({ev[e], e});
        adjacency[ev[e]].push_back({eu[e], e});
    }

    state.assign(m, 0);
    inBaseTree.assign(m, 0);

    royalDSU.resize(n);
    iota(royalDSU.begin(), royalDSU.end(), 0);

    candidates.resize(m);
    iota(candidates.begin(), candidates.end(), 0);

    vector<int> parentVertex(n, -1);
    vector<int> parentEdge(n, -1);
    vector<int> depth(n, 0);
    vector<size_t> nextEdge(n, 0);
    vector<char> visited(n, 0);
    vector<int> stack;

    visited[0] = 1;
    stack.push_back(0);

    while (!stack.empty()) {
        int v = stack.back();

        if (nextEdge[v] == adjacency[v].size()) {
            stack.pop_back();
            continue;
        }

        auto [u, e] = adjacency[v][nextEdge[v]++];
        if (visited[u]) continue;

        visited[u] = 1;
        parentVertex[u] = v;
        parentEdge[u] = e;
        depth[u] = depth[v] + 1;
        stack.push_back(u);
    }

    for (int v = 0; v < n; ++v) {
        if (parentEdge[v] != -1) {
            baseTree.push_back(parentEdge[v]);
            inBaseTree[parentEdge[v]] = 1;
        }
    }

    unknownBaseEdges = static_cast<int>(baseTree.size());

    propagate();

    if (unknownBaseEdges > 0) {
        vector<pair<int, int>> nonTreeEdges;
        nonTreeEdges.reserve(m - (n - 1));

        for (int e = 0; e < m; ++e) {
            if (!inBaseTree[e]) {
                int length = abs(depth[eu[e]] - depth[ev[e]]);
                nonTreeEdges.push_back({-length, e});
            }
        }

        sort(nonTreeEdges.begin(), nonTreeEdges.end());

        baseAnswer = ask(baseTree);
        baseAnswerKnown = true;
        propagate();

        for (auto [negLength, e] : nonTreeEdges) {
            (void)negLength;
            if (unknownBaseEdges == 0) break;

            vector<int> path;
            int u = eu[e];
            int v = ev[e];

            while (u != v) {
                if (depth[u] < depth[v]) swap(u, v);
                path.push_back(parentEdge[u]);
                u = parentVertex[u];
            }

            bool hasUnknown = false;
            int knownAnchor = -1;

            for (int f : path) {
                if (state[f] == 0) {
                    hasUnknown = true;
                } else if (knownAnchor == -1) {
                    knownAnchor = f;
                }
            }

            if (!hasUnknown) continue;

            int royalE = -1;

            if (state[e] != 0) {
                royalE = (state[e] == 1);
            } else if (knownAnchor != -1) {
                int response = askSwap(knownAnchor, e);
                royalE =
                    response - baseAnswer + (state[knownAnchor] == 1);

                if (royalE == 1) setRoyal(e);
                else setNonRoyal(e);

                propagate();
            }

            if (royalE != -1) {
                for (int f : path) {
                    if (state[f] != 0) continue;

                    if (findRoyal(eu[f]) == findRoyal(ev[f])) {
                        setNonRoyal(f);
                        continue;
                    }

                    int response = askSwap(f, e);
                    int royalF = royalE - (response - baseAnswer);

                    if (royalF == 1) setRoyal(f);
                    else setNonRoyal(f);

                    propagate();
                }
            } else {
                vector<int> differences(path.size(), 2);
                int discoveredRoyalE = -1;

                for (size_t i = 0; i < path.size(); ++i) {
                    int f = path[i];
                    if (state[f] != 0) continue;

                    if (discoveredRoyalE != -1) {
                        if (findRoyal(eu[f]) == findRoyal(ev[f])) {
                            setNonRoyal(f);
                            continue;
                        }

                        int response = askSwap(f, e);
                        int royalF =
                            discoveredRoyalE - (response - baseAnswer);

                        if (royalF == 1) setRoyal(f);
                        else setNonRoyal(f);

                        propagate();
                        continue;
                    }

                    int response = askSwap(f, e);
                    int difference = response - baseAnswer;
                    differences[i] = difference;

                    if (difference != 0) {
                        discoveredRoyalE = (difference == 1);

                        if (discoveredRoyalE == 1) setRoyal(e);
                        else setNonRoyal(e);

                        for (size_t j = 0; j <= i; ++j) {
                            if (differences[j] == 2) continue;

                            int royalF =
                                discoveredRoyalE - differences[j];

                            if (royalF == 1) setRoyal(path[j]);
                            else setNonRoyal(path[j]);
                        }

                        propagate();
                    }
                }

                if (discoveredRoyalE == -1) {
                    setNonRoyal(e);
                    for (size_t i = 0; i < path.size(); ++i) {
                        if (differences[i] != 2) {
                            setNonRoyal(path[i]);
                        }
                    }
                    propagate();
                }
            }
        }
    }

    while (royalCount < n - 1) {
        propagate();

        localDSU.resize(n);
        iota(localDSU.begin(), localDSU.end(), 0);

        vector<int> batch;
        batch.reserve(n - 1);

        for (int e : candidates) {
            if (state[e] != 0) continue;

            int a = findLocal(eu[e]);
            int b = findLocal(ev[e]);

            if (a != b) {
                localDSU[a] = b;
                batch.push_back(e);
                if (static_cast<int>(batch.size()) == n - 1) break;
            }
        }

        if (batch.empty()) exit(0);

        int totalRoyal = queryForest(batch);
        resolveForest(batch, totalRoyal);
    }

    finish();
}
