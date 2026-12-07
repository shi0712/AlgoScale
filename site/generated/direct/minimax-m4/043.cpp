#include <bits/stdc++.h>
using namespace std;

using PI = pair<int, int>;

struct Edge {
    int l, r;
};

static vector<PI> completeMatching(
    int p,
    const vector<PI>& forced,
    const vector<PI>& forbidden
) {
    vector<unsigned char> bad(p * p, 0);
    for (auto [a, b] : forbidden) bad[a * p + b] = 1;

    vector<char> usedL(p, 0), usedR(p, 0);
    for (auto [a, b] : forced) {
        assert(!usedL[a] && !usedR[b]);
        assert(!bad[a * p + b]);
        usedL[a] = usedR[b] = 1;
    }

    vector<int> matchR(p, -1), matchL(p, -1), seen(p, 0);
    int stamp = 0;

    auto dfs = [&](auto& self, int u) -> bool {
        for (int v = 0; v < p; ++v) {
            if (usedR[v] || bad[u * p + v] || seen[v] == stamp) continue;
            seen[v] = stamp;
            if (matchR[v] == -1 || self(self, matchR[v])) {
                matchR[v] = u;
                matchL[u] = v;
                return true;
            }
        }
        return false;
    };

    for (int u = 0; u < p; ++u) {
        if (usedL[u]) continue;
        ++stamp;
        bool ok = dfs(dfs, u);
        assert(ok);
    }

    vector<PI> result = forced;
    for (int u = 0; u < p; ++u) {
        if (!usedL[u]) result.emplace_back(u, matchL[u]);
    }
    assert((int)result.size() == p);
    return result;
}

/*
 * Factor a d-regular bipartite graph on p+p vertices into d perfect matchings.
 * The input graph is simple and every vertex has degree d.
 */
static void factorRegular(
    int p,
    vector<Edge> edges,
    int d,
    vector<vector<Edge>>& result
) {
    if (d == 0) return;
    if (d == 1) {
        result.push_back(std::move(edges));
        return;
    }

    const int E = (int)edges.size();

    if (d & 1) {
        // Find one perfect matching by Hopcroft-Karp.
        vector<int> start(p + 1, 0), rights(E), pos;
        for (const Edge& e : edges) ++start[e.l + 1];
        for (int i = 0; i < p; ++i) start[i + 1] += start[i];
        pos = start;
        for (const Edge& e : edges) rights[pos[e.l]++] = e.r;

        vector<int> pairU(p, -1), pairV(p, -1), dist(p), it;
        vector<int> que;
        que.reserve(p);

        auto bfs = [&]() -> bool {
            que.clear();
            for (int u = 0; u < p; ++u) {
                if (pairU[u] == -1) {
                    dist[u] = 0;
                    que.push_back(u);
                } else {
                    dist[u] = -1;
                }
            }

            bool found = false;
            for (size_t qi = 0; qi < que.size(); ++qi) {
                int u = que[qi];
                for (int k = start[u]; k < start[u + 1]; ++k) {
                    int v = rights[k];
                    int w = pairV[v];
                    if (w == -1) {
                        found = true;
                    } else if (dist[w] == -1) {
                        dist[w] = dist[u] + 1;
                        que.push_back(w);
                    }
                }
            }
            return found;
        };

        auto dfs = [&](auto& self, int u) -> bool {
            for (int& k = it[u]; k < start[u + 1]; ++k) {
                int v = rights[k];
                int w = pairV[v];
                if (w == -1 ||
                    (dist[w] == dist[u] + 1 && self(self, w))) {
                    pairU[u] = v;
                    pairV[v] = u;
                    return true;
                }
            }
            dist[u] = -1;
            return false;
        };

        while (bfs()) {
            it = start;
            for (int u = 0; u < p; ++u) {
                if (pairU[u] == -1) dfs(dfs, u);
            }
        }

        vector<Edge> matching, rest;
        matching.reserve(p);
        rest.reserve(E - p);
        for (const Edge& e : edges) {
            if (pairU[e.l] == e.r) matching.push_back(e);
            else rest.push_back(e);
        }
        assert((int)matching.size() == p);

        result.push_back(std::move(matching));
        vector<Edge>().swap(edges);
        factorRegular(p, std::move(rest), d - 1, result);
        return;
    }

    // Even degree: split into two (d/2)-regular graphs using Euler tours.
    vector<Edge> first, second;
    {
        const int V = 2 * p;
        vector<int> start(V + 1, 0);
        for (const Edge& e : edges) {
            ++start[e.l + 1];
            ++start[p + e.r + 1];
        }
        for (int v = 0; v < V; ++v) start[v + 1] += start[v];

        vector<int> adj(2 * E), eid(2 * E), pos = start, ptr = start;
        for (int i = 0; i < E; ++i) {
            const Edge& e = edges[i];
            int x = pos[e.l]++;
            adj[x] = p + e.r;
            eid[x] = i;
            x = pos[p + e.r]++;
            adj[x] = e.l;
            eid[x] = i;
        }

        vector<unsigned char> used(E, 0), side(E, 0);
        vector<int> stackV, stackE;
        stackV.reserve(E + 1);
        stackE.reserve(E + 1);

        for (int s = 0; s < V; ++s) {
            if (ptr[s] == start[s + 1]) continue;

            stackV.clear();
            stackE.clear();
            stackV.push_back(s);
            stackE.push_back(-1);
            int parity = 0;

            while (!stackV.empty()) {
                int v = stackV.back();
                if (ptr[v] < start[v + 1]) {
                    int k = ptr[v]++;
                    int id = eid[k];
                    if (used[id]) continue;
                    used[id] = 1;
                    stackV.push_back(adj[k]);
                    stackE.push_back(id);
                } else {
                    int id = stackE.back();
                    stackV.pop_back();
                    stackE.pop_back();
                    if (id != -1) {
                        side[id] = parity;
                        parity ^= 1;
                    }
                }
            }
        }

        first.reserve(E / 2);
        second.reserve(E / 2);
        for (int i = 0; i < E; ++i) {
            if (side[i]) second.push_back(edges[i]);
            else first.push_back(edges[i]);
        }
    }

    vector<Edge>().swap(edges);
    factorRegular(p, std::move(first), d / 2, result);
    factorRegular(p, std::move(second), d / 2, result);
}

/*
 * One-factorization of K_n for even n, with the given perfect matching
 * as factor 0.
 */
static vector<vector<PI>> factorEvenComplete(
    int n,
    const vector<PI>& first
) {
    assert(n % 2 == 0);
    const int q = n - 1;
    const int k = n / 2;
    assert((int)first.size() == k);

    vector<int> label(n);
    label[q] = first[0].first;
    label[0] = first[0].second;
    for (int i = 1; i < k; ++i) {
        label[i] = first[i].first;
        label[q - i] = first[i].second;
    }

    vector<vector<PI>> factors;
    factors.reserve(q);
    for (int t = 0; t < q; ++t) {
        vector<PI> f;
        f.reserve(k);
        f.emplace_back(label[q], label[t]);
        for (int i = 1; i < k; ++i) {
            int a = (t + i) % q;
            int b = (t - i + q) % q;
            f.emplace_back(label[a], label[b]);
        }
        factors.push_back(std::move(f));
    }
    return factors;
}

struct CompleteColoring {
    vector<vector<PI>> factors;
    vector<int> miss;
};

/*
 * Proper edge coloring of K_n.
 * Even n: n-1 perfect matchings.
 * Odd n: n near-perfect matchings. Factor 0 contains the given matching,
 *        and factor 0 misses forcedMiss.
 */
static CompleteColoring colorComplete(
    int n,
    const vector<PI>& matching,
    int forcedMiss = -1
) {
    vector<char> used(n, 0);
    vector<PI> first = matching;
    for (auto [u, v] : matching) used[u] = used[v] = 1;

    vector<int> rem;
    if (n % 2 == 1) {
        assert(forcedMiss >= 0 && forcedMiss < n && !used[forcedMiss]);
        used[forcedMiss] = 1;
        first.emplace_back(forcedMiss, n);
    }
    for (int v = 0; v < n; ++v) {
        if (!used[v]) rem.push_back(v);
    }
    assert(rem.size() % 2 == 0);
    for (size_t i = 0; i < rem.size(); i += 2) {
        first.emplace_back(rem[i], rem[i + 1]);
    }

    CompleteColoring answer;
    if (n % 2 == 0) {
        answer.factors = factorEvenComplete(n, first);
        return answer;
    }

    answer.factors = factorEvenComplete(n + 1, first);
    answer.miss.resize(n);
    for (int f = 0; f < n; ++f) {
        vector<PI> kept;
        kept.reserve((n - 1) / 2);
        for (auto [u, v] : answer.factors[f]) {
            if (u == n) {
                answer.miss[f] = v;
            } else if (v == n) {
                answer.miss[f] = u;
            } else {
                kept.emplace_back(u, v);
            }
        }
        answer.factors[f] = std::move(kept);
    }
    assert(answer.miss[0] == forcedMiss);
    return answer;
}

class FastOutput {
    static constexpr size_t SIZE = 1 << 20;
    char buffer[SIZE];
    size_t pos = 0;

public:
    ~FastOutput() { flush(); }

    void flush() {
        if (pos) {
            fwrite(buffer, 1, pos, stdout);
            pos = 0;
        }
    }

    void put(char c) {
        if (pos == SIZE) flush();
        buffer[pos++] = c;
    }

    void writeInt(int x) {
        if (x < 0) {
            put('-');
            x = -x;
        }
        if (x == 0) {
            put('0');
            return;
        }
        char digits[16];
        int len = 0;
        while (x) {
            digits[len++] = char('0' + x % 10);
            x /= 10;
        }
        while (len) put(digits[--len]);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    cin >> N;
    vector<string> S(N);
    for (string& row : S) cin >> row;

    // Complement of the input graph: every original vertex has degree 2.
    vector<vector<int>> missing(N);
    for (int i = 0; i < N; ++i) {
        for (int j = i + 1; j < N; ++j) {
            if (S[i][j] == '0') {
                missing[i].push_back(j);
                missing[j].push_back(i);
            }
        }
    }

    // Decompose the complement into cycles.
    vector<vector<int>> cycles;
    vector<char> visited(N, 0);
    for (int s = 0; s < N; ++s) {
        if (visited[s]) continue;
        vector<int> cyc;
        int prev = -1, cur = s;
        while (!visited[cur]) {
            visited[cur] = 1;
            cyc.push_back(cur);
            int nxt = missing[cur][0];
            if (nxt == prev) nxt = missing[cur][1];
            prev = cur;
            cur = nxt;
        }
        cycles.push_back(std::move(cyc));
    }

    // For odd N, add one dummy vertex so that the working graph has even order.
    const int M = N + (N & 1);
    const int p = M / 2;
    vector<int> side(M, 0);

    vector<int> oddCycles;
    for (int c = 0; c < (int)cycles.size(); ++c) {
        if (cycles[c].size() & 1) oddCycles.push_back(c);
    }

    const int extrasInA = (N & 1) ? ((int)oddCycles.size() + 1) / 2
                                  : (int)oddCycles.size() / 2;
    int oddIndex = 0;
    for (int c = 0; c < (int)cycles.size(); ++c) {
        bool flip = false;
        if (cycles[c].size() & 1) {
            if (oddIndex >= extrasInA) flip = true;
            ++oddIndex;
        }
        for (int k = 0; k < (int)cycles[c].size(); ++k) {
            int color = k & 1;
            if (flip) color ^= 1;
            side[cycles[c][k]] = color;
        }
    }
    if (N & 1) side[N] = 1;

    vector<int> A, B, index(M, -1);
    for (int v = 0; v < M; ++v) {
        if (side[v] == 0) {
            index[v] = (int)A.size();
            A.push_back(v);
        } else {
            index[v] = (int)B.size();
            B.push_back(v);
        }
    }
    assert((int)A.size() == p && (int)B.size() == p);

    // Cover edges inside A/B are matchings; cross cover edges are
    // a bipartite graph of paths and even cycles.
    vector<PI> coverA, coverB;
    vector<Edge> crossCover;
    vector<unsigned char> isCover(p * p, 0);

    for (int i = 0; i < N; ++i) {
        for (int j : missing[i]) {
            if (i >= j) continue;
            if (side[i] == side[j]) {
                if (side[i] == 0) coverA.emplace_back(index[i], index[j]);
                else coverB.emplace_back(index[i], index[j]);
            } else {
                int a = index[i], b = index[j];
                if (side[i] == 1) swap(a, b);
                crossCover.push_back({a, b});
                isCover[a * p + b] = 1;
            }
        }
    }

    // Two-color the cross cover edges.
    vector<vector<PI>> crossAdj(2 * p);
    for (int i = 0; i < (int)crossCover.size(); ++i) {
        int a = crossCover[i].l, b = crossCover[i].r;
        crossAdj[a].emplace_back(p + b, i);
        crossAdj[p + b].emplace_back(a, i);
    }

    vector<int> edgeColor(crossCover.size(), -1);
    vector<PI> stack;
    for (int e = 0; e < (int)crossCover.size(); ++e) {
        if (edgeColor[e] != -1) continue;
        edgeColor[e] = 0;
        stack.clear();
        stack.emplace_back(crossCover[e].l, 0);
        stack.emplace_back(p + crossCover[e].r, 0);
        while (!stack.empty()) {
            auto [v, incoming] = stack.back();
            stack.pop_back();
            for (auto [to, id] : crossAdj[v]) {
                if (edgeColor[id] != -1) continue;
                edgeColor[id] = 1 - incoming;
                stack.emplace_back(to, 1 - incoming);
            }
        }
    }

    vector<PI> M1, M2;
    for (int e = 0; e < (int)crossCover.size(); ++e) {
        if (edgeColor[e] == 0) {
            M1.emplace_back(crossCover[e].l, crossCover[e].r);
        } else {
            M2.emplace_back(crossCover[e].l, crossCover[e].r);
        }
    }

    const bool oddP = p & 1;
    int missA = -1, missB = -1;
    PI specialEdge{-1, -1};

    if (oddP) {
        vector<char> usedA(p, 0), usedB(p, 0);
        for (auto [u, v] : coverA) usedA[u] = usedA[v] = 1;
        for (auto [u, v] : coverB) usedB[u] = usedB[v] = 1;

        vector<int> availA, availB;
        for (int i = 0; i < p; ++i) {
            if (!usedA[i]) availA.push_back(i);
            if (!usedB[i]) availB.push_back(i);
        }

        bool found = false;
        for (int a : availA) {
            for (int b : availB) {
                if (!isCover[a * p + b]) {
                    missA = a;
                    missB = b;
                    specialEdge = {a, b};
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
        assert(found);
    }

    CompleteColoring colorA = colorComplete(p, coverA, missA);
    CompleteColoring colorB = colorComplete(p, coverB, missB);

    // Two disjoint cross perfect matchings containing the two cover classes.
    vector<PI> forbidden = M2;
    if (oddP) forbidden.push_back(specialEdge);
    vector<PI> P1 = completeMatching(p, M1, forbidden);

    forbidden = P1;
    if (oddP) forbidden.push_back(specialEdge);
    vector<PI> P2 = completeMatching(p, M2, forbidden);

    vector<int> p1Right(p), p2Right(p), specialRight(p, -1);
    for (auto [a, b] : P1) p1Right[a] = b;
    for (auto [a, b] : P2) p2Right[a] = b;

    vector<PI> E;
    if (oddP) {
        vector<PI> forced{specialEdge};
        vector<PI> avoid = P1;
        avoid.insert(avoid.end(), P2.begin(), P2.end());
        E = completeMatching(p, forced, avoid);
        for (auto [a, b] : E) specialRight[a] = b;
    }

    // Remaining regular bipartite graph.
    vector<Edge> remaining;
    remaining.reserve(p * p);
    for (int a = 0; a < p; ++a) {
        for (int b = 0; b < p; ++b) {
            if (b == p1Right[a] || b == p2Right[a]) continue;
            if (oddP && b == specialRight[a]) continue;
            remaining.push_back({a, b});
        }
    }

    vector<vector<Edge>> crossFactors;
    factorRegular(
        p,
        std::move(remaining),
        oddP ? p - 3 : p - 2,
        crossFactors
    );

    // Build a one-factorization of K_M.
    // Factors 0,1,2 are the three factors covering all missing edges.
    vector<int> factor(M * M, -1);
    auto setEdge = [&](int u, int v, int id) {
        factor[u * M + v] = id;
        factor[v * M + u] = id;
    };
    auto assignCross = [&](int id, const vector<PI>& edges) {
        for (auto [a, b] : edges) setEdge(A[a], B[b], id);
    };
    auto assignCrossEdges = [&](int id, const vector<Edge>& edges) {
        for (const Edge& e : edges) setEdge(A[e.l], B[e.r], id);
    };
    auto assignA = [&](int id, const vector<PI>& edges) {
        for (auto [u, v] : edges) setEdge(A[u], A[v], id);
    };
    auto assignB = [&](int id, const vector<PI>& edges) {
        for (auto [u, v] : edges) setEdge(B[u], B[v], id);
    };

    assignCross(0, P1);
    assignCross(1, P2);

    int nextFactor = 3;
    for (const vector<Edge>& f : crossFactors) {
        assignCrossEdges(nextFactor++, f);
    }

    if (!oddP) {
        for (int f = 0; f < p - 1; ++f) {
            int id = (f == 0 ? 2 : nextFactor++);
            assignA(id, colorA.factors[f]);
            assignB(id, colorB.factors[f]);
        }
    } else {
        vector<int> factorOfMissA(p), factorOfMissB(p);
        for (int f = 0; f < p; ++f) {
            factorOfMissA[colorA.miss[f]] = f;
            factorOfMissB[colorB.miss[f]] = f;
        }

        for (int a = 0; a < p; ++a) {
            int b = specialRight[a];
            int fa = factorOfMissA[a];
            int fb = factorOfMissB[b];
            int id;
            if (fa == 0) {
                assert(fb == 0);
                id = 2;
            } else {
                id = nextFactor++;
            }
            assignA(id, colorA.factors[fa]);
            assignB(id, colorB.factors[fb]);
            setEdge(A[a], B[b], id);
        }
    }
    assert(nextFactor == M - 1);

    const int C = (N & 1) ? N - 2 : N - 3;

    FastOutput out;
    out.writeInt(C);
    out.put('\n');
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            int value = -1;
            if (i != j && S[i][j] == '1') {
                int f = factor[i * M + j];
                assert(f >= 0);
                value = (f <= 2 ? 1 : f - 1);
            }
            out.writeInt(value);
            out.put(j + 1 == N ? '\n' : ' ');
        }
    }
    return 0;
}
