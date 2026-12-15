#include <bits/stdc++.h>
using namespace std;

static const int INF = 1e9;

struct Solver {
    int n;
    // original tree
    vector<vector<int>> adj, origChildren;
    vector<int> parOrig, depth;
    // P-tree nodes: P_v = v (1..n), leaf_v = n+v (n+1..2n)
    int N; // 2n
    vector<vector<int>> pch; // children of P-nodes (only v<=n)
    vector<int> parentP;

    // local order chains per P-node, indexed by child node id
    vector<int> dsuPar, tailC, succC, predC;
    vector<int> mCount, F, L;
    vector<char> activeE;
    vector<char> usedTarget;

    // heaps for min Q over chain heads at each P-node
    using PII = pair<int,int>;
    vector<priority_queue<PII, vector<PII>, greater<PII>>> heaps;

    // ETT implicit treap arrays (tokens 0..T-1)
    int T;
    vector<int> lc, rc, tpar, tsz, tval, tmn;
    vector<uint32_t> pri;
    vector<int> enterTok, exitTok;
    uint32_t rngState = 712367821u;

    uint32_t rng() {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        return rngState;
    }

    void pull(int x) {
        int sz = 1;
        int mn = tval[x];
        if (lc[x] != -1) { sz += tsz[lc[x]]; mn = min(mn, tmn[lc[x]]); }
        if (rc[x] != -1) { sz += tsz[rc[x]]; mn = min(mn, tmn[rc[x]]); }
        tsz[x] = sz;
        tmn[x] = mn;
    }

    int mergeTreap(int a, int b) {
        if (a == -1) { if (b != -1) tpar[b] = -1; return b; }
        if (b == -1) { tpar[a] = -1; return a; }
        if (pri[a] > pri[b]) {
            int nr = mergeTreap(rc[a], b);
            rc[a] = nr;
            if (nr != -1) tpar[nr] = a;
            tpar[a] = -1;
            pull(a);
            return a;
        } else {
            int nl = mergeTreap(a, lc[b]);
            lc[b] = nl;
            if (nl != -1) tpar[nl] = b;
            tpar[b] = -1;
            pull(b);
            return b;
        }
    }

    void splitTreap(int t, int k, int &a, int &b) {
        // first k nodes go to a
        if (t == -1) { a = b = -1; return; }
        int ls = (lc[t] == -1 ? 0 : tsz[lc[t]]);
        if (k <= ls) {
            int newLeft;
            splitTreap(lc[t], k, a, newLeft);
            lc[t] = newLeft;
            if (newLeft != -1) tpar[newLeft] = t;
            b = t;
            tpar[b] = -1;
            pull(b);
        } else {
            int newRight;
            splitTreap(rc[t], k - ls - 1, newRight, b);
            rc[t] = newRight;
            if (newRight != -1) tpar[newRight] = t;
            a = t;
            tpar[a] = -1;
            pull(a);
        }
    }

    pair<int,int> rootAndRank(int x) {
        int rank = (lc[x] == -1 ? 0 : tsz[lc[x]]);
        while (tpar[x] != -1) {
            int p = tpar[x];
            if (rc[p] == x) {
                rank += 1 + (lc[p] == -1 ? 0 : tsz[lc[p]]);
            }
            x = p;
        }
        return {x, rank};
    }

    int queryRange(int t, int l, int r) {
        // inclusive [l,r], valid within t
        if (t == -1 || l > r) return INF;
        if (l == 0 && r == tsz[t] - 1) return tmn[t];
        int ls = (lc[t] == -1 ? 0 : tsz[lc[t]]);
        int res = INF;
        if (l < ls) res = min(res, queryRange(lc[t], l, min(r, ls - 1)));
        if (l <= ls && ls <= r) res = min(res, tval[t]);
        if (r > ls) res = min(res, queryRange(rc[t], max(0, l - ls - 1), r - ls - 1));
        return res;
    }

    void cutEdge(int c) {
        if (!activeE[c]) return;
        activeE[c] = 0;
        int en = enterTok[c], ex = exitTok[c];
        auto [root, l] = rootAndRank(en);
        auto [root2, r] = rootAndRank(ex);
        (void)root2;
        // en before ex
        int A, BC, B, C;
        splitTreap(root, l, A, BC);
        splitTreap(BC, r - l + 1, B, C);
        mergeTreap(A, C);
        // B is now separate; ensure its parent pointer is -1 (split does that)
    }

    int queryFirst(int B) {
        if (B > n) {
            int lab = B - n;
            return usedTarget[lab] ? INF : lab;
        }
        int en = enterTok[B], ex = exitTok[B];
        auto [root, l] = rootAndRank(en);
        auto [root2, r] = rootAndRank(ex);
        (void)root2;
        return queryRange(root, l, r);
    }

    void markLeafUsed(int y) {
        int en = enterTok[n + y];
        tval[en] = INF;
        int x = en;
        while (x != -1) {
            pull(x);
            x = tpar[x];
        }
    }

    // local chain DSU ops
    int findC(int x) {
        int r = x;
        while (dsuPar[r] != r) r = dsuPar[r];
        while (dsuPar[x] != x) {
            int nx = dsuPar[x];
            dsuPar[x] = r;
            x = nx;
        }
        return r;
    }
    bool isHead(int c) { return findC(c) == c; }
    bool isTail(int c) { return tailC[findC(c)] == c; }
    bool sameC(int a, int b) { return findC(a) == findC(b); }

    bool canForceFirst(int v, int c) {
        if (F[v] != -1) return F[v] == c;
        if (findC(c) != c) return false;
        if (L[v] != -1 && mCount[v] > 1 && findC(c) == findC(L[v])) return false;
        return true;
    }
    bool canForceLast(int v, int c) {
        if (L[v] != -1) return L[v] == c;
        int r = findC(c);
        if (tailC[r] != c) return false;
        if (F[v] != -1 && mCount[v] > 1 && r == findC(F[v])) return false;
        return true;
    }

    void setF(int v, int c) {
        F[v] = c;
        for (int u : pch[v]) {
            if (u != c && activeE[u]) cutEdge(u);
        }
    }
    void setL(int v, int c) {
        L[v] = c;
        if (mCount[v] > 1) {
            int h = findC(c);
            if (activeE[h]) cutEdge(h);
        }
    }

    void addSucc(int v, int A, int B) {
        if (succC[A] != -1) {
            // already fixed (should equal B)
            return;
        }
        succC[A] = B;
        predC[B] = A;
        int ra = findC(A);
        int rb = findC(B); // B is head, rb==B
        dsuPar[rb] = ra;
        tailC[ra] = tailC[rb];
        mCount[v]--;
        if (activeE[B]) cutEdge(B);
        if (L[v] != -1 && mCount[v] > 1) {
            int h = findC(L[v]);
            if (activeE[h]) cutEdge(h);
        }
    }

    void forceFirstPath(int y, int w) {
        int v = y, child = n + v;
        while (true) {
            if (F[v] == -1) setF(v, child);
            if (v == w) break;
            child = v;
            v = parOrig[v];
        }
    }
    void forceLastPath(int x, int w) {
        int v = x, child = n + v;
        while (true) {
            if (L[v] == -1) setL(v, child);
            if (v == w) break;
            child = v;
            v = parOrig[v];
        }
    }

    int getQ(int c) {
        return queryFirst(c);
    }

    // query allowed outgoing child at P-node v given incoming child A
    PII queryAllowed(int v, int A) {
        if (succC[A] != -1) {
            int B = succC[A];
            return {getQ(B), B};
        }
        int ex2 = findC(A);
        bool special = (F[v] != -1 && L[v] != -1 && mCount[v] > 2 && sameC(A, F[v]));
        int ex3 = special ? findC(L[v]) : -1;
        auto &h = heaps[v];

        auto cleanTop = [&]() {
            while (!h.empty()) {
                auto [stored, c] = h.top();
                if (findC(c) != c || c == F[v]) {
                    h.pop();
                    continue;
                }
                int cur = getQ(c);
                if (cur != stored) {
                    h.pop();
                    if (cur < INF) h.push({cur, c});
                    continue;
                }
                break;
            }
        };

        vector<PII> saved;
        saved.reserve(4);
        int bestVal = INF, bestB = -1;
        while (true) {
            cleanTop();
            if (h.empty()) break;
            auto e = h.top();
            h.pop();
            saved.push_back(e);
            int c = e.second;
            if (c == ex2 || c == ex3) continue;
            // c != F already filtered
            bestVal = e.first;
            bestB = c;
            break;
        }
        for (auto &e : saved) h.push(e);
        return {bestVal, bestB};
    }

    void solveCase(int n_, vector<int> pos, vector<pair<int,int>> edges, vector<int> &ans) {
        n = n_;
        N = 2 * n;
        adj.assign(n + 1, {});
        for (auto [u, v] : edges) {
            adj[u].push_back(v);
            adj[v].push_back(u);
        }
        parOrig.assign(n + 1, 0);
        depth.assign(n + 1, 0);
        origChildren.assign(n + 1, {});
        // root at 1, iterative BFS/DFS
        vector<int> order;
        order.reserve(n);
        vector<int> st;
        st.push_back(1);
        parOrig[1] = 0;
        while (!st.empty()) {
            int v = st.back(); st.pop_back();
            order.push_back(v);
            for (int w : adj[v]) {
                if (w == parOrig[v]) continue;
                parOrig[w] = v;
                depth[w] = depth[v] + 1;
                origChildren[v].push_back(w);
                st.push_back(w);
            }
        }
        // subtree min labels
        vector<int> subMin(n + 1);
        for (int i = n - 1; i >= 0; --i) {
            int v = order[i];
            int mn = v;
            for (int w : origChildren[v]) mn = min(mn, subMin[w]);
            subMin[v] = mn;
        }

        pch.assign(N + 1, {});
        parentP.assign(N + 1, 0);
        for (int v = 1; v <= n; ++v) {
            pch[v].push_back(n + v);
            for (int w : origChildren[v]) pch[v].push_back(w);
        }
        for (int v = 1; v <= n; ++v) {
            for (int c : pch[v]) parentP[c] = v;
        }

        // local state
        dsuPar.resize(N + 1);
        tailC.resize(N + 1);
        succC.assign(N + 1, -1);
        predC.assign(N + 1, -1);
        mCount.assign(n + 1, 0);
        F.assign(n + 1, -1);
        L.assign(n + 1, -1);
        activeE.assign(N + 1, 1);
        usedTarget.assign(n + 1, 0);
        for (int u = 1; u <= N; ++u) {
            dsuPar[u] = u;
            tailC[u] = u;
        }
        for (int v = 1; v <= n; ++v) mCount[v] = (int)pch[v].size();
        // root first child fixed to leaf_1
        F[1] = n + 1;
        for (int c : pch[1]) if (c != F[1]) activeE[c] = 0;

        // build treap tokens via iterative Euler tour of P-tree rooted at P_1
        T = 4 * n;
        enterTok.assign(N + 1, -1);
        exitTok.assign(N + 1, -1);
        lc.assign(T, -1); rc.assign(T, -1); tpar.assign(T, -1);
        tsz.assign(T, 1); tval.assign(T, INF); tmn.assign(T, INF);
        pri.assign(T, 0);

        struct Frame { int u; int idx; };
        vector<Frame> dfsStack;
        dfsStack.reserve(N + 1);
        int timer = 0;
        enterTok[1] = timer++;
        tval[enterTok[1]] = INF;
        dfsStack.push_back({1, 0});
        while (!dfsStack.empty()) {
            Frame &fr = dfsStack.back();
            int u = fr.u;
            int cnt = (u <= n ? (int)pch[u].size() : 0);
            if (fr.idx < cnt) {
                int c = pch[u][fr.idx++];
                enterTok[c] = timer++;
                if (c > n) tval[enterTok[c]] = c - n;
                else tval[enterTok[c]] = INF;
                dfsStack.push_back({c, 0});
            } else {
                exitTok[u] = timer++;
                tval[exitTok[u]] = INF;
                dfsStack.pop_back();
            }
        }

        // Cartesian treap build
        vector<int> cartStack;
        cartStack.reserve(T);
        for (int i = 0; i < T; ++i) {
            pri[i] = rng();
            if (pri[i] == 0) pri[i] = 1;
            int last = -1;
            while (!cartStack.empty() && pri[cartStack.back()] < pri[i]) {
                last = cartStack.back();
                cartStack.pop_back();
            }
            lc[i] = last;
            if (last != -1) tpar[last] = i;
            if (!cartStack.empty()) {
                rc[cartStack.back()] = i;
                tpar[i] = cartStack.back();
            } else {
                tpar[i] = -1;
            }
            cartStack.push_back(i);
        }
        int treapRoot = cartStack.front();
        // compute tsz/tmn
        {
            vector<int> ord;
            ord.reserve(T);
            vector<int> s2;
            s2.push_back(treapRoot);
            while (!s2.empty()) {
                int u = s2.back(); s2.pop_back();
                ord.push_back(u);
                if (lc[u] != -1) s2.push_back(lc[u]);
                if (rc[u] != -1) s2.push_back(rc[u]);
            }
            for (int i = (int)ord.size() - 1; i >= 0; --i) {
                int u = ord[i];
                tsz[u] = 1;
                tmn[u] = tval[u];
                if (lc[u] != -1) { tsz[u] += tsz[lc[u]]; tmn[u] = min(tmn[u], tmn[lc[u]]); }
                if (rc[u] != -1) { tsz[u] += tsz[rc[u]]; tmn[u] = min(tmn[u], tmn[rc[u]]); }
            }
        }

        // initialize heaps
        heaps.assign(n + 1, {});
        for (int v = 1; v <= n; ++v) {
            for (int c : pch[v]) {
                int q;
                if (c > n) q = c - n;
                else q = subMin[c];
                heaps[v].push({q, c});
            }
        }

        ans.assign(n + 1, 0);
        for (int i = 1; i <= n; ++i) {
            int x = pos[i];
            int v = x;
            int A = n + x;
            int bestY = INF;
            int bestKind = 0; // 1 normal, 2 wrap
            int bestZ = -1, bestA = -1, bestB = -1;
            while (true) {
                PII cand = queryAllowed(v, A);
                if (cand.first < bestY) {
                    bestY = cand.first;
                    bestKind = 1;
                    bestZ = v;
                    bestA = A;
                    bestB = cand.second;
                }
                if (v == 1) {
                    if (!usedTarget[1] && canForceLast(1, A)) {
                        if (1 < bestY) {
                            bestY = 1;
                            bestKind = 2;
                            bestZ = 1;
                            bestA = A;
                            bestB = -1;
                        }
                    }
                    break;
                }
                if (!canForceLast(v, A)) break;
                int oldv = v;
                v = parOrig[v];
                A = oldv;
            }

            if (bestKind == 2) {
                forceLastPath(x, 1);
                usedTarget[1] = 1;
                markLeafUsed(1);
                ans[i] = 1;
            } else {
                int y = bestY;
                int z = bestZ;
                int Ac = bestA, Bc = bestB;
                if (Ac <= n) forceLastPath(x, Ac);
                if (Bc <= n) forceFirstPath(y, Bc);
                addSucc(z, Ac, Bc);
                usedTarget[y] = 1;
                markLeafUsed(y);
                ans[i] = y;
            }
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int T;
    cin >> T;
    Solver solver;
    while (T--) {
        int n;
        cin >> n;
        vector<int> pos(n + 1);
        for (int i = 1; i <= n; ++i) cin >> pos[i];
        vector<pair<int,int>> edges;
        edges.reserve(max(0, n - 1));
        for (int i = 0; i < n - 1; ++i) {
            int x, y;
            cin >> x >> y;
            edges.push_back({x, y});
        }
        vector<int> ans;
        solver.solveCase(n, pos, edges, ans);
        for (int i = 1; i <= n; ++i) {
            if (i > 1) cout << ' ';
            cout << ans[i];
        }
        cout << '\n';
    }
    return 0;
}
