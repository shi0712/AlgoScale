#include <bits/stdc++.h>
using namespace std;

static const int INF = 1e9;

struct DPNode {
    int a = INF;
    bool use = true;
};

static DPNode combineDP(const DPNode& left, const DPNode& right) {
    // left is closer to the root of the heavy chain
    DPNode res;
    res.a = min(left.a, left.use ? right.a : INF);
    res.use = left.use && right.use;
    return res;
}

struct DPSegTree {
    int size = 1;
    vector<DPNode> tree;

    void build(const vector<DPNode>& arr) {
        int n = (int)arr.size();
        size = 1;
        while (size < n) size <<= 1;
        tree.assign(2 * size, DPNode{INF, true});
        for (int i = 0; i < n; ++i) tree[size + i] = arr[i];
        for (int i = size - 1; i >= 1; --i) {
            tree[i] = combineDP(tree[i << 1], tree[i << 1 | 1]);
        }
    }

    void setPoint(int p, const DPNode& val) {
        int x = size + p;
        tree[x] = val;
        for (x >>= 1; x >= 1; x >>= 1) {
            tree[x] = combineDP(tree[x << 1], tree[x << 1 | 1]);
            if (x == 1) break;
        }
    }

    // Query composition on [l, r)
    DPNode query(int l, int r) const {
        DPNode leftAcc{INF, true};
        DPNode rightAcc{INF, true};
        l += size;
        r += size;
        while (l < r) {
            if (l & 1) leftAcc = combineDP(leftAcc, tree[l++]);
            if (r & 1) rightAcc = combineDP(tree[--r], rightAcc);
            l >>= 1;
            r >>= 1;
        }
        return combineDP(leftAcc, rightAcc);
    }
};

struct PathSegTree {
    int size = 1;
    vector<int> minSide;
    vector<int> falseCnt;

    void build(const vector<int>& side, const vector<char>& go) {
        int n = (int)side.size();
        size = 1;
        while (size < n) size <<= 1;
        minSide.assign(2 * size, INF);
        falseCnt.assign(2 * size, 0);

        for (int i = 0; i < n; ++i) {
            minSide[size + i] = side[i];
            falseCnt[size + i] = (go[i] ? 0 : 1);
        }
        for (int i = size - 1; i >= 1; --i) {
            minSide[i] = min(minSide[i << 1], minSide[i << 1 | 1]);
            falseCnt[i] = falseCnt[i << 1] + falseCnt[i << 1 | 1];
        }
    }

    void setPoint(int p, int sideVal, bool goVal) {
        int x = size + p;
        minSide[x] = sideVal;
        falseCnt[x] = (goVal ? 0 : 1);
        for (x >>= 1; x >= 1; x >>= 1) {
            minSide[x] = min(minSide[x << 1], minSide[x << 1 | 1]);
            falseCnt[x] = falseCnt[x << 1] + falseCnt[x << 1 | 1];
            if (x == 1) break;
        }
    }

    // Minimum on [l, r)
    int rangeMin(int l, int r) const {
        int res = INF;
        l += size;
        r += size;
        while (l < r) {
            if (l & 1) res = min(res, minSide[l++]);
            if (r & 1) res = min(res, minSide[--r]);
            l >>= 1;
            r >>= 1;
        }
        return res;
    }

    int findRightRec(int p, int nl, int nr, int ql, int qr) const {
        if (qr <= nl || nr <= ql || falseCnt[p] == 0) return -1;
        if (nr - nl == 1) return nl;
        int mid = (nl + nr) >> 1;

        int res = findRightRec(p << 1 | 1, mid, nr, ql, qr);
        if (res != -1) return res;
        return findRightRec(p << 1, nl, mid, ql, qr);
    }

    // Rightmost position with go == false on [l, r], inclusive
    int findRightmostFalse(int l, int r) const {
        if (l > r) return -1;
        return findRightRec(1, 0, size, l, r + 1);
    }
};

struct Solver {
    int n;
    int m; // number of incidences = 2 * (n - 1)

    vector<int> starts;
    vector<vector<pair<int, int>>> adj;
    vector<int> revInc;

    vector<int> parentNode, depth, order;
    vector<int> upInc, downInc; // upInc[v]: incidence at v toward parent; downInc[v]: incidence at parent toward v
    vector<int> incChild;       // child vertex if this incidence is located at a parent toward a child, else -1

    vector<int> subSize, heavyChild, subMin;
    vector<int> head, pos, chainEnd;
    int timer = 0;

    // Local permutation constraints at each vertex.
    // Incident edges are represented by incidence ids.
    vector<int> predItem, succItem;
    vector<int> dsu, compHead, compSize;
    vector<int> firstItem, lastItem;
    vector<int> deg;
    vector<multiset<pair<int, int>>> lightSet;

    vector<int> chainVal; // valid for HLD chain heads (down value of the head)
    vector<int> sideStored; // maybe not required globally, kept in path segment tree

    DPSegTree dpSeg;
    PathSegTree pathSeg;

    Solver(int n_, const vector<int>& starts_, const vector<pair<int, int>>& edges)
        : n(n_), starts(starts_) {

        adj.assign(n + 1, {});
        m = 2 * (n - 1);
        revInc.assign(m, -1);

        for (int e = 0; e < n - 1; ++e) {
            int x = edges[e].first;
            int y = edges[e].second;
            int ix = 2 * e;
            int iy = 2 * e + 1;
            revInc[ix] = iy;
            revInc[iy] = ix;
            adj[x].push_back({y, ix});
            adj[y].push_back({x, iy});
        }

        deg.assign(n + 1, 0);
        for (int v = 1; v <= n; ++v) deg[v] = (int)adj[v].size();

        parentNode.assign(n + 1, 0);
        depth.assign(n + 1, 0);
        upInc.assign(n + 1, -1);
        downInc.assign(n + 1, -1);
        incChild.assign(m, -1);

        // Root at 1.
        order.reserve(n);
        order.push_back(1);
        for (int idx = 0; idx < (int)order.size(); ++idx) {
            int v = order[idx];
            for (auto [to, incV] : adj[v]) {
                if (to == parentNode[v]) continue;
                parentNode[to] = v;
                depth[to] = depth[v] + 1;
                downInc[to] = incV;            // incidence at v toward child to
                upInc[to] = revInc[incV];      // incidence at child to toward v
                incChild[incV] = to;
                order.push_back(to);
            }
        }

        subSize.assign(n + 1, 1);
        heavyChild.assign(n + 1, -1);
        subMin.assign(n + 1, INF);

        for (int i = n - 1; i >= 0; --i) {
            int v = order[i];
            subSize[v] = 1;
            subMin[v] = v;
            int bestSize = 0;
            for (auto [to, incV] : adj[v]) {
                if (parentNode[to] != v) continue;
                subSize[v] += subSize[to];
                subMin[v] = min(subMin[v], subMin[to]);
                if (subSize[to] > bestSize) {
                    bestSize = subSize[to];
                    heavyChild[v] = to;
                }
            }
        }

        // Heavy-light decomposition.
        head.assign(n + 1, 0);
        pos.assign(n + 1, 0);
        chainEnd.assign(n + 1, 0);
        timer = 0;

        for (int v : order) {
            if (v == 1 || heavyChild[parentNode[v]] != v) {
                int x = v;
                while (x != -1) {
                    head[x] = v;
                    pos[x] = timer++;
                    if (heavyChild[x] == -1) {
                        chainEnd[v] = timer - 1;
                        break;
                    }
                    x = heavyChild[x];
                }
            }
        }

        // Initialize local chain DSU.
        predItem.assign(m, -1);
        succItem.assign(m, -1);
        dsu.resize(m);
        compHead.resize(m);
        compSize.assign(m, 1);
        for (int i = 0; i < m; ++i) {
            dsu[i] = i;
            compHead[i] = i;
        }

        firstItem.assign(n + 1, -1);
        lastItem.assign(n + 1, -1);

        lightSet.assign(n + 1, {});
        for (int c = 2; c <= n; ++c) {
            int v = parentNode[c];
            if (c != heavyChild[v]) {
                lightSet[v].insert({subMin[c], downInc[c]});
            }
        }

        // Build downward DP segment tree.
        vector<DPNode> dpArr(n, DPNode{INF, true});
        for (int v = 1; v <= n; ++v) {
            if (v == 1) {
                dpArr[pos[v]] = DPNode{INF, false};
            } else {
                int a = INF;
                if (!lightSet[v].empty()) a = lightSet[v].begin()->first;
                int A = min(v, a);
                bool useHeavy = (heavyChild[v] != -1);
                dpArr[pos[v]] = DPNode{A, useHeavy};
            }
        }
        dpSeg.build(dpArr);

        // Initial values for HLD chain heads.
        chainVal.assign(n + 1, INF);
        for (int v = 1; v <= n; ++v) {
            if (v == 1) chainVal[v] = INF;
            else if (v == head[v]) chainVal[v] = subMin[v];
        }

        // Build path query segment tree.
        vector<int> sideArr(n, INF);
        vector<char> goArr(n, 1);

        for (int c = 2; c <= n; ++c) {
            if (head[c] != c) { // c is a heavy child
                int p = parentNode[c];
                int sideVal = computeSide(p, downInc[c]);
                bool goVal = (p == 1) ? true : canContinue(p, downInc[c], upInc[p]);
                sideArr[pos[c]] = sideVal;
                goArr[pos[c]] = goVal;
            }
        }
        pathSeg.build(sideArr, goArr);
    }

    int findComp(int x) {
        int r = x;
        while (dsu[r] != r) r = dsu[r];
        while (dsu[x] != x) {
            int y = dsu[x];
            dsu[x] = r;
            x = y;
        }
        return r;
    }

    bool isHead(int inc) const {
        return predItem[inc] == -1;
    }

    bool isTail(int inc) const {
        return succItem[inc] == -1;
    }

    bool canContinue(int v, int a, int b) {
        if (a == b) return false;
        if (succItem[a] != -1) return false; // a must be a chain tail
        if (a == lastItem[v]) return false;

        if (predItem[b] != -1) return false; // b must be a chain head
        if (b == firstItem[v]) return false;

        int ra = findComp(a);
        int rb = findComp(b);
        if (ra == rb) return false;

        if (firstItem[v] != -1 && lastItem[v] != -1) {
            int rf = findComp(firstItem[v]);
            int rl = findComp(lastItem[v]);
            if (rf == ra && rl == rb && compSize[ra] + compSize[rb] < deg[v]) {
                return false;
            }
        }
        return true;
    }

    bool canTerminate(int v, int a) {
        if (lastItem[v] != -1) return false;
        if (succItem[a] != -1) return false;

        if (firstItem[v] != -1) {
            int ra = findComp(a);
            int rf = findComp(firstItem[v]);
            if (ra == rf && compSize[ra] < deg[v]) return false;
        }
        return true;
    }

    bool canStart(int v, int b) {
        if (firstItem[v] != -1) return false;
        if (predItem[b] != -1) return false;

        if (lastItem[v] != -1) {
            int rb = findComp(b);
            int rl = findComp(lastItem[v]);
            if (rb == rl && compSize[rb] < deg[v]) return false;
        }
        return true;
    }

    int minExcluding(int v, int ex1, int ex2) {
        auto& s = lightSet[v];
        for (auto it = s.begin(); it != s.end(); ++it) {
            int inc = it->second;
            if (inc == ex1 || inc == ex2) continue;
            return it->first;
        }
        return INF;
    }

    // For an incoming incidence a that is already known to be a valid tail,
    // returns the minimum among light-child outgoing candidates and tells
    // whether the heavy-child edge is an allowed outgoing candidate.
    void getLightAndHeavyAllowed(int v, int a, int& lightMin, bool& useHeavy) {
        int ra = findComp(a);
        int headA = compHead[ra];
        int sizeA = compSize[ra];

        int exLast = -1;
        if (firstItem[v] != -1 && lastItem[v] != -1) {
            if (findComp(firstItem[v]) == ra) {
                int rl = findComp(lastItem[v]);
                if (rl != ra && sizeA + compSize[rl] < deg[v]) {
                    exLast = compHead[rl];
                }
            }
        }

        lightMin = minExcluding(v, headA, exLast);
        useHeavy = false;

        int h = heavyChild[v];
        if (h != -1) {
            int incH = downInc[h];
            if (predItem[incH] == -1 && incH != firstItem[v]) {
                if (incH != headA && (exLast == -1 || incH != exLast)) {
                    useHeavy = true;
                }
            }
        }
    }

    int getDownValue(int node) {
        int h = head[node];
        DPNode q = dpSeg.query(pos[node], chainEnd[h] + 1);
        return q.a;
    }

    int getHeavyDownValue(int v) {
        int h = heavyChild[v];
        if (h == -1) return INF;
        return getDownValue(h);
    }

    DPNode calcDPLeaf(int v) {
        if (v == 1) return DPNode{INF, false};

        int a = upInc[v];
        if (succItem[a] != -1 || a == lastItem[v]) {
            return DPNode{INF, false};
        }

        int term = canTerminate(v, a) ? v : INF;
        int lightMin;
        bool useHeavy;
        getLightAndHeavyAllowed(v, a, lightMin, useHeavy);

        int A = min(term, lightMin);
        return DPNode{A, useHeavy};
    }

    int computeSide(int v, int a) {
        if (succItem[a] != -1 || a == lastItem[v]) return INF;

        int res = canTerminate(v, a) ? v : INF;
        int lightMin;
        bool useHeavy;
        getLightAndHeavyAllowed(v, a, lightMin, useHeavy);

        res = min(res, lightMin);
        if (useHeavy) res = min(res, getHeavyDownValue(v));
        return res;
    }

    void updateAux(int v) {
        int h = heavyChild[v];
        if (h == -1) return;

        int sideVal = computeSide(v, downInc[h]);
        bool goVal = (v == 1) ? true : canContinue(v, downInc[h], upInc[v]);
        pathSeg.setPoint(pos[h], sideVal, goVal);
    }

    // Recompute leaf at v, then propagate changes through light edges.
    void propagateDP(int start) {
        int cur = start;
        bool first = true;

        while (true) {
            if (cur == 1) {
                if (!first) updateAux(cur);
                break;
            }

            DPNode nd = calcDPLeaf(cur);
            dpSeg.setPoint(pos[cur], nd);

            if (!first) updateAux(cur);

            int h = head[cur];
            int newVal = dpSeg.query(pos[h], chainEnd[h] + 1).a;
            int oldVal = chainVal[h];

            if (newVal == oldVal) break;

            chainVal[h] = newVal;
            if (h == 1) break;

            int p = parentNode[h];
            int inc = downInc[h];

            bool eligible = (predItem[inc] == -1 && firstItem[p] != inc);
            if (!eligible) break;

            auto it = lightSet[p].find({oldVal, inc});
            if (it != lightSet[p].end()) lightSet[p].erase(it);
            lightSet[p].insert({newVal, inc});

            cur = p;
            first = false;
        }
    }

    void refreshLocal(int v) {
        updateAux(v);
        if (v != 1) propagateDP(v);
    }

    void removeHeadEntryIfPresent(int v, int inc) {
        int c = incChild[inc];
        if (c == -1) return;
        if (c == heavyChild[v]) return;
        if (predItem[inc] != -1) return;
        if (firstItem[v] == inc) return;

        auto it = lightSet[v].find({chainVal[c], inc});
        if (it != lightSet[v].end()) lightSet[v].erase(it);
    }

    void rawSetFirst(int v, int b) {
        removeHeadEntryIfPresent(v, b);
        firstItem[v] = b;
    }

    void rawSetLast(int v, int a) {
        lastItem[v] = a;
    }

    void rawLink(int v, int a, int b) {
        removeHeadEntryIfPresent(v, b);

        succItem[a] = b;
        predItem[b] = a;

        int ra = findComp(a);
        int rb = findComp(b);
        int newHead = compHead[ra];
        int newSize = compSize[ra] + compSize[rb];

        if (compSize[ra] < compSize[rb]) {
            dsu[ra] = rb;
            compHead[rb] = newHead;
            compSize[rb] = newSize;
        } else {
            dsu[rb] = ra;
            compHead[ra] = newHead;
            compSize[ra] = newSize;
        }
    }

    int queryStartDown(int v) {
        int exLast = -1;
        if (lastItem[v] != -1) {
            int rl = findComp(lastItem[v]);
            if (compSize[rl] < deg[v]) {
                exLast = compHead[rl];
            }
        }

        int ans = minExcluding(v, exLast, -1);

        int h = heavyChild[v];
        if (h != -1) {
            int incH = downInc[h];
            if (predItem[incH] == -1 && incH != exLast && incH != firstItem[v]) {
                ans = min(ans, getHeavyDownValue(v));
            }
        }
        return ans;
    }

    int queryUp(int s) {
        if (s == 1) return INF;
        if (!canStart(s, upInc[s])) return INF;

        int ans = INF;
        int x = s;

        while (true) {
            int h = head[x];

            if (pos[x] > pos[h]) {
                int L = pos[h] + 1;
                int R = pos[x];

                int z = pathSeg.findRightmostFalse(L, R);
                if (z != -1) {
                    ans = min(ans, pathSeg.rangeMin(z, R + 1));
                    break;
                } else {
                    ans = min(ans, pathSeg.rangeMin(L, R + 1));
                }
            }

            // Now the contribution of chain head h at its parent.
            if (h == 1) break;

            int p = parentNode[h];
            ans = min(ans, computeSide(p, downInc[h]));

            if (p == 1) break;

            if (!canContinue(p, downInc[h], upInc[p])) break;

            x = p;
        }

        return ans;
    }

    int lca(int u, int v) {
        while (head[u] != head[v]) {
            if (depth[head[u]] > depth[head[v]]) {
                u = parentNode[head[u]];
            } else {
                v = parentNode[head[v]];
            }
        }
        return depth[u] < depth[v] ? u : v;
    }

    int incidenceBetween(int v, int nei) {
        if (parentNode[v] == nei) return upInc[v];
        // Then nei must be a child of v.
        return downInc[nei];
    }

    void commitPath(int s, int t) {
        int w = lca(s, t);

        vector<int> path;
        for (int u = s; u != w; u = parentNode[u]) path.push_back(u);
        path.push_back(w);

        vector<int> tail;
        for (int u = t; u != w; u = parentNode[u]) tail.push_back(u);
        reverse(tail.begin(), tail.end());
        for (int u : tail) path.push_back(u);

        int k = (int)path.size() - 1; // >= 1

        rawSetFirst(path[0], incidenceBetween(path[0], path[1]));

        for (int i = 1; i < k; ++i) {
            int v = path[i];
            int a = incidenceBetween(v, path[i - 1]);
            int b = incidenceBetween(v, path[i + 1]);
            rawLink(v, a, b);
        }

        rawSetLast(path[k], incidenceBetween(path[k], path[k - 1]));

        for (int v : path) {
            refreshLocal(v);
        }
    }

    vector<int> run() {
        vector<int> result(n + 1, 0);

        for (int token = 1; token <= n; ++token) {
            int s = starts[token];

            int bestDown = queryStartDown(s);
            int bestUp = queryUp(s);
            int target = min(bestDown, bestUp);

            result[token] = target;
            commitPath(s, target);
        }

        return result;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        int n;
        cin >> n;

        vector<int> starts(n + 1);
        for (int i = 1; i <= n; ++i) {
            cin >> starts[i];
        }

        if (n == 1) {
            cout << 1 << '\n';
            continue;
        }

        vector<pair<int, int>> edges(n - 1);
        for (int i = 0; i < n - 1; ++i) {
            int x, y;
            cin >> x >> y;
            edges[i] = {x, y};
        }

        Solver solver(n, starts, edges);
        vector<int> ans = solver.run();

        for (int i = 1; i <= n; ++i) {
            if (i > 1) cout << ' ';
            cout << ans[i];
        }
        cout << '\n';
    }

    return 0;
}
