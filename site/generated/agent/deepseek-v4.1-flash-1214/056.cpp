#include <bits/stdc++.h>
using namespace std;

// Maximum cardinality matching in a general graph.
// Multi-root batched Edmonds blossom (Micali-Vazirani style), O(E sqrt V).
struct FastMatching {
    int n = 0;
    vector<int> start, adj;
    vector<int> match;

    vector<char> used;
    vector<int> p, tree, level;
    vector<int> dsu, dsuSize, baseVert;
    vector<int> head, tail, nxt, prv;
    vector<int> bhead, bnext;
    priority_queue<int, vector<int>, greater<int>> lvlpq;
    vector<int> markLca, markBlos;
    int stampLca = 0, stampBlos = 0;
    vector<int> treeUsedStamp;
    vector<int> marked;

    struct CrossEdge { int len, u, v; };
    vector<CrossEdge> cross;

    FastMatching() {}

    void buildCSR(int n_, const vector<pair<int,int>>& edges) {
        n = n_;
        match.assign(n, -1);
        used.assign(n, 0);
        p.assign(n, -1);
        tree.assign(n, -1);
        level.assign(n, -1);
        dsu.resize(n); dsuSize.resize(n); baseVert.resize(n);
        head.resize(n); tail.resize(n); nxt.resize(n); prv.resize(n);
        bhead.assign(n + 2, -1); bnext.assign(n, -1);
        markLca.assign(n, 0); markBlos.assign(n, 0);
        treeUsedStamp.assign(n, 0);
        while (!lvlpq.empty()) lvlpq.pop();

        start.assign(n + 1, 0);
        for (auto &e : edges) { start[e.first + 1]++; start[e.second + 1]++; }
        for (int i = 0; i < n; i++) start[i + 1] += start[i];
        adj.resize(start[n]);
        vector<int> pos(start.begin(), start.end());
        for (auto &e : edges) {
            adj[pos[e.first]++] = e.second;
            adj[pos[e.second]++] = e.first;
        }
    }

    inline int find(int x) {
        int r = x;
        while (dsu[r] != r) r = dsu[r];
        while (dsu[x] != r) { int y = dsu[x]; dsu[x] = r; x = y; }
        return r;
    }
    inline int getBase(int x) { return baseVert[find(x)]; }

    inline void removeUnused(int x) {
        int r = find(x);
        int a = prv[x], b = nxt[x];
        if (a != -1) nxt[a] = b; else head[r] = b;
        if (b != -1) prv[b] = a; else tail[r] = a;
        prv[x] = nxt[x] = -2;
    }
    inline void pushEven(int x) {
        int lv = level[x];
        if (bhead[lv] == -1) lvlpq.push(lv);
        bnext[x] = bhead[lv];
        bhead[lv] = x;
    }
    inline void setUsed(int x, int tid, int lv) {
        used[x] = 1; tree[x] = tid; level[x] = lv;
        pushEven(x);
        removeUnused(x);
    }

    int lca(int a, int b) {
        ++stampLca;
        int x = a;
        while (true) {
            x = getBase(x);
            markLca[x] = stampLca;
            if (match[x] == -1) break;
            x = p[match[x]];
        }
        int y = b;
        while (true) {
            y = getBase(y);
            if (markLca[y] == stampLca) return y;
            y = p[match[y]];
        }
    }

    void markPath(int v, int b, int children) {
        while (true) {
            int bv = getBase(v);
            if (bv == b) break;
            int mv = match[v];
            int bm = getBase(mv);
            if (markBlos[bv] != stampBlos) { markBlos[bv] = stampBlos; marked.push_back(bv); }
            if (markBlos[bm] != stampBlos) { markBlos[bm] = stampBlos; marked.push_back(bm); }
            p[v] = children;
            children = mv;
            v = p[mv];
        }
    }

    // Flip alternating path from tree root to even vertex u; u becomes free.
    void flipEven(int u) {
        int cur = u;
        int oldOdd = match[cur];
        match[cur] = -1;
        while (oldOdd != -1) {
            int x = oldOdd;
            int qe = p[x];
            int qOld = match[qe];
            match[x] = qe; match[qe] = x;
            oldOdd = qOld;
        }
    }

    bool phase() {
        for (int i = 0; i < n; i++) {
            used[i] = 0; p[i] = -1; tree[i] = -1; level[i] = -1;
            dsu[i] = i; dsuSize[i] = 1; baseVert[i] = i;
            head[i] = tail[i] = i; nxt[i] = prv[i] = -1;
        }
        fill(bhead.begin(), bhead.end(), -1);
        while (!lvlpq.empty()) lvlpq.pop();

        for (int i = 0; i < n; i++) {
            if (match[i] == -1) {
                used[i] = 1; tree[i] = i; level[i] = 0;
                head[i] = tail[i] = -1; prv[i] = nxt[i] = -2;
                if (bhead[0] == -1) lvlpq.push(0);
                bnext[i] = bhead[0];
                bhead[0] = i;
            }
        }
        if (lvlpq.empty()) return false;

        cross.clear();
        int bestLen = INT_MAX;

        while (!lvlpq.empty()) {
            while (!lvlpq.empty() && bhead[lvlpq.top()] == -1) lvlpq.pop();
            if (lvlpq.empty()) break;
            int lev = lvlpq.top();
            int v = bhead[lev];
            bhead[lev] = bnext[v];
            if (bhead[lev] == -1) lvlpq.pop();

            int bv = getBase(v);
            int lv = level[v];
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = adj[ei];
                int bt = getBase(to);
                if (bv == bt || match[v] == to) continue;

                if (used[to]) {
                    if (tree[v] != tree[to]) {
                        int len = lv + level[to] + 1;
                        if (len < bestLen) { bestLen = len; cross.clear(); }
                        if (len == bestLen) cross.push_back({len, v, to});
                    } else {
                        int v0 = v, t0 = to;
                        int lv0 = level[v0], lt0 = level[t0];
                        int curbase = lca(v, to);
                        ++stampBlos;
                        marked.clear();
                        markPath(v, curbase, to);
                        markPath(to, curbase, v);

                        int rootCur = find(curbase);
                        int tid = tree[v0];
                        for (int bmark : marked) {
                            int rep = find(bmark);
                            if (rep == rootCur) continue;
                            int x = head[rep];
                            head[rep] = tail[rep] = -1;
                            while (x != -1) {
                                int nx = nxt[x];
                                prv[x] = nxt[x] = -2;
                                int w = match[x];
                                int nl = lv0 + lt0 - level[w] + 1;
                                used[x] = 1; tree[x] = tid; level[x] = nl;
                                pushEven(x);
                                x = nx;
                            }
                            if (dsuSize[rep] > dsuSize[rootCur]) {
                                dsu[rootCur] = rep; dsuSize[rep] += dsuSize[rootCur];
                                baseVert[rep] = curbase;
                                rootCur = rep;
                            } else {
                                dsu[rep] = rootCur; dsuSize[rootCur] += dsuSize[rep];
                                baseVert[rootCur] = curbase;
                            }
                        }
                        baseVert[find(curbase)] = curbase;
                        bv = getBase(v);
                    }
                } else if (p[to] != -1) {
                    // odd vertex, ignore
                } else {
                    p[to] = v;
                    int w = match[to];
                    if (w != -1) setUsed(w, tree[v], lv + 1);
                }
            }
        }

        if (cross.empty()) return false;

        ++stampLca;
        int st = stampLca;
        for (auto &e : cross) {
            int tu = tree[e.u], tv = tree[e.v];
            if (treeUsedStamp[tu] == st || treeUsedStamp[tv] == st) continue;
            treeUsedStamp[tu] = st; treeUsedStamp[tv] = st;
            flipEven(e.u);
            flipEven(e.v);
            match[e.u] = e.v; match[e.v] = e.u;
        }
        return true;
    }

    void solveWithInitial(const vector<pair<int,int>>& initPairs) {
        for (auto &pr : initPairs) {
            match[pr.first] = pr.second;
            match[pr.second] = pr.first;
        }
        while (phase()) {}
    }
};

static const int DR[4] = {-1, 1, 0, 0};
static const int DC[4] = {0, 0, -1, 1};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;
    vector<string> board(n);
    for (auto &s : board) cin >> s;

    auto isDot = [&](int r, int c) -> bool {
        return r >= 0 && r < n && c >= 0 && c < m && board[r][c] == '.';
    };

    vector<array<int,3>> trominoes; // cell indices: center, dot1, dot2

    for (int parity = 0; parity < 2; ++parity) {
        struct Center { int r, c; bool plus; };
        vector<Center> kept;
        kept.reserve(n * m / 4);
        for (int r = 0; r < n; r++) {
            for (int c = 0; c < m; c++) {
                if (((r + c) & 1) != parity) continue;
                char ch = board[r][c];
                if (ch == '*') {
                    bool h = isDot(r, c - 1) || isDot(r, c + 1);
                    bool v = isDot(r - 1, c) || isDot(r + 1, c);
                    if (h && v) kept.push_back({r, c, false});
                } else if (ch == '+') {
                    int cnt = 0;
                    for (int d = 0; d < 4; d++)
                        if (isDot(r + DR[d], c + DC[d])) cnt++;
                    if (cnt >= 2) kept.push_back({r, c, true});
                }
            }
        }
        if (kept.empty()) continue;

        int C = (int)kept.size();
        vector<int> dotId(n * m, -1);
        vector<int> dotCell;
        dotCell.reserve(n * m / 4);

        auto getDot = [&](int r, int c) -> int {
            if (!isDot(r, c)) return -1;
            int cell = r * m + c;
            if (dotId[cell] == -1) {
                dotId[cell] = (int)dotCell.size();
                dotCell.push_back(cell);
            }
            return dotId[cell];
        };

        vector<pair<int,int>> edges;
        edges.reserve((size_t)C * 9);
        vector<pair<int,int>> init;
        init.reserve(C);

        for (int i = 0; i < C; i++) {
            int r = kept[i].r, c = kept[i].c;
            int s0 = 2 * i, s1 = 2 * i + 1;
            init.push_back({s0, s1});
            edges.push_back({s0, s1});
            if (!kept[i].plus) {
                int d;
                if ((d = getDot(r, c - 1)) != -1) edges.push_back({s0, 2 * C + d});
                if ((d = getDot(r, c + 1)) != -1) edges.push_back({s0, 2 * C + d});
                if ((d = getDot(r - 1, c)) != -1) edges.push_back({s1, 2 * C + d});
                if ((d = getDot(r + 1, c)) != -1) edges.push_back({s1, 2 * C + d});
            } else {
                for (int dir = 0; dir < 4; dir++) {
                    int d = getDot(r + DR[dir], c + DC[dir]);
                    if (d != -1) {
                        edges.push_back({s0, 2 * C + d});
                        edges.push_back({s1, 2 * C + d});
                    }
                }
            }
        }

        int D = (int)dotCell.size();
        int V = 2 * C + D;
        FastMatching fm;
        fm.buildCSR(V, edges);
        vector<pair<int,int>>().swap(edges);
        fm.solveWithInitial(init);

        for (int i = 0; i < C; i++) {
            int s0 = 2 * i, s1 = 2 * i + 1;
            int m0 = fm.match[s0], m1 = fm.match[s1];
            if (m0 >= 2 * C && m1 >= 2 * C) {
                int cell0 = dotCell[m0 - 2 * C];
                int cell1 = dotCell[m1 - 2 * C];
                int cen = kept[i].r * m + kept[i].c;
                trominoes.push_back({cen, cell0, cell1});
            }
        }
    }

    int T = (int)trominoes.size();
    vector<int> cellTrom(n * m, -1);
    for (int t = 0; t < T; t++)
        for (int k = 0; k < 3; k++)
            cellTrom[trominoes[t][k]] = t;

    vector<int> label(T, 0);
    for (int t = 0; t < T; t++) {
        unsigned int forbid = 0;
        for (int k = 0; k < 3; k++) {
            int cell = trominoes[t][k];
            int r = cell / m, c = cell % m;
            for (int d = 0; d < 4; d++) {
                int nr = r + DR[d], nc = c + DC[d];
                if (nr < 0 || nr >= n || nc < 0 || nc >= m) continue;
                int nt = cellTrom[nr * m + nc];
                if (nt != -1 && nt < t) forbid |= (1u << label[nt]);
            }
        }
        int ch = 0;
        while (forbid & (1u << ch)) ch++;
        label[t] = ch;
    }

    vector<string> out = board;
    for (int t = 0; t < T; t++) {
        char ch = char('a' + label[t]);
        for (int k = 0; k < 3; k++) {
            int cell = trominoes[t][k];
            out[cell / m][cell % m] = ch;
        }
    }
    for (auto &s : out) cout << s << '\n';
    return 0;
}
