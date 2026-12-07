#include <bits/stdc++.h>
using namespace std;

struct DSU {
    vector<int> p, sz;
    DSU(int n = 0) : p(n), sz(n, 1) {
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) {
        if (p[x] == x) return x;
        return p[x] = find(p[x]);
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

struct TreeCtx {
    vector<int> tree;
    vector<vector<pair<int, int>>> adj;
    vector<char> in;
    vector<int> parV, parE;
};

int n, m;
vector<int> U, V;
vector<char> alive;
vector<int> state;
vector<int> forced;

DSU dsu;

vector<int> eqParent;
vector<vector<int>> eqMembers;
vector<int> eqState;
vector<int> pending;

vector<vector<pair<int, int>>> adj;
vector<int> curU, curV;
vector<int> edgeList;
vector<int> active;
int N;

vector<int> activePos;
mt19937_64 rng;

int eqFind(int x) {
    if (eqParent[x] == x) return x;
    return eqParent[x] = eqFind(eqParent[x]);
}

void setState(int e, int s) {
    int r = eqFind(e);
    if (eqState[r] != -1) return;
    eqState[r] = s;
    for (int x : eqMembers[r]) {
        if (state[x] == -1) {
            state[x] = s;
            pending.push_back(x);
        }
    }
}

void eqUnion(int a, int b) {
    int ra = eqFind(a), rb = eqFind(b);
    if (ra == rb) return;
    if (eqMembers[ra].size() < eqMembers[rb].size()) swap(ra, rb);
    eqParent[rb] = ra;

    if (eqState[ra] == -1) {
        eqState[ra] = eqState[rb];
    }

    eqMembers[ra].insert(eqMembers[ra].end(), eqMembers[rb].begin(), eqMembers[rb].end());
    vector<int>().swap(eqMembers[rb]);

    if (eqState[ra] != -1) {
        for (int x : eqMembers[ra]) {
            if (state[x] == -1) {
                state[x] = eqState[ra];
                pending.push_back(x);
            }
        }
    }
}

void contractEdge(int e) {
    int a = dsu.find(U[e]);
    int b = dsu.find(V[e]);
    if (a == b) {
        alive[e] = 0;
        return;
    }
    dsu.unite(a, b);
    alive[e] = 0;
    forced.push_back(e);
}

void applyPending() {
    while (!pending.empty()) {
        vector<int> q;
        q.swap(pending);
        for (int e : q) {
            if (!alive[e]) continue;
            if (state[e] == 1) {
                contractEdge(e);
            } else if (state[e] == 0) {
                alive[e] = 0;
            }
        }
    }
}

void rebuildGraph() {
    for (auto &v : adj) v.clear();
    active.clear();
    edgeList.clear();

    for (int v = 0; v < n; v++) {
        if (dsu.find(v) == v) active.push_back(v);
    }

    for (int e = 0; e < m; e++) {
        if (!alive[e]) continue;
        int a = dsu.find(U[e]);
        int b = dsu.find(V[e]);
        if (a == b) {
            alive[e] = 0;
            setState(e, 0);
            continue;
        }
        curU[e] = a;
        curV[e] = b;
        adj[a].push_back({b, e});
        adj[b].push_back({a, e});
        edgeList.push_back(e);
    }

    N = (int)active.size();
}

vector<int> findBridges() {
    vector<int> bridges;
    vector<int> tin(n, -1), low(n, -1);
    int timer = 0;

    function<void(int, int)> dfs = [&](int v, int pe) {
        tin[v] = low[v] = timer++;
        for (auto [to, e] : adj[v]) {
            if (e == pe) continue;
            if (tin[to] != -1) {
                low[v] = min(low[v], tin[to]);
            } else {
                dfs(to, e);
                low[v] = min(low[v], low[to]);
                if (low[to] > tin[v]) bridges.push_back(e);
            }
        }
    };

    for (int v : active) {
        if (tin[v] == -1) dfs(v, -1);
    }
    return bridges;
}

void normalize() {
    while (true) {
        applyPending();
        rebuildGraph();
        if (!pending.empty()) continue;

        vector<int> bridges = findBridges();
        if (!bridges.empty()) {
            for (int e : bridges) setState(e, 1);
            continue;
        }
        break;
    }
}

void printAnswer(const vector<int> &remaining) {
    cout << '!';
    for (int e : forced) cout << ' ' << e;
    for (int e : remaining) cout << ' ' << e;
    cout << '\n';
    cout.flush();
    exit(0);
}

int ask(const vector<int> &tree) {
    string out;
    out.reserve(2 + 8 * (forced.size() + tree.size()));
    out.push_back('?');
    for (int e : forced) {
        out.push_back(' ');
        out += to_string(e);
    }
    for (int e : tree) {
        out.push_back(' ');
        out += to_string(e);
    }
    out.push_back('\n');
    cout << out;
    cout.flush();

    int response;
    if (!(cin >> response) || response < 0) exit(0);
    return response;
}

int handleScore(const vector<int> &tree, int response) {
    int q = response - (int)forced.size();
    if (q == 0) {
        for (int e : tree) setState(e, 0);
        normalize();
        return 1;
    }
    if (q == N - 1) {
        printAnswer(tree);
        return 2;
    }
    return 0;
}

void classify(int added, int removed, int delta) {
    if (delta > 0) {
        setState(added, 1);
        setState(removed, 0);
    } else {
        setState(added, 0);
        setState(removed, 1);
    }
    normalize();
}

bool randomTree(vector<int> &tree) {
    tree.clear();
    if (N <= 1) return true;

    vector<char> vis(n, 0);
    vector<int> act;

    auto addActive = [&](int e) {
        if (activePos[e] != -1) return;
        activePos[e] = (int)act.size();
        act.push_back(e);
    };

    auto removeActive = [&](int e) {
        int p = activePos[e];
        if (p == -1) return;
        int last = act.back();
        act[p] = last;
        activePos[last] = p;
        act.pop_back();
        activePos[e] = -1;
    };

    int root = active[rng() % active.size()];
    vis[root] = 1;
    for (auto [to, e] : adj[root]) addActive(e);

    while ((int)tree.size() < N - 1) {
        if (act.empty()) {
            for (int e : act) activePos[e] = -1;
            return false;
        }
        int e = act[rng() % act.size()];
        removeActive(e);

        int a = curU[e], b = curV[e];
        int w = !vis[a] ? a : b;
        vis[w] = 1;
        tree.push_back(e);

        for (auto [to, ee] : adj[w]) {
            if (vis[to]) removeActive(ee);
            else addActive(ee);
        }
    }

    for (int e : act) activePos[e] = -1;
    return true;
}

bool dfsTree(vector<int> &tree) {
    tree.clear();
    if (N <= 1) return true;
    vector<char> vis(n, 0);
    vector<int> st;
    int root = active[0];
    vis[root] = 1;
    st.push_back(root);
    while (!st.empty()) {
        int v = st.back();
        st.pop_back();
        for (auto [to, e] : adj[v]) {
            if (vis[to]) continue;
            vis[to] = 1;
            tree.push_back(e);
            st.push_back(to);
        }
    }
    return (int)tree.size() == N - 1;
}

void buildCtx(TreeCtx &c, const vector<int> &tree) {
    c.tree = tree;
    c.adj.assign(n, {});
    c.in.assign(m, 0);
    c.parV.assign(n, -1);
    c.parE.assign(n, -1);
    for (int e : tree) {
        c.in[e] = 1;
        c.adj[curU[e]].push_back({curV[e], e});
        c.adj[curV[e]].push_back({curU[e], e});
    }
}

bool getPath(TreeCtx &c, int e, vector<int> &path) {
    path.clear();
    int s = curU[e], t = curV[e];
    fill(c.parV.begin(), c.parV.end(), -1);
    fill(c.parE.begin(), c.parE.end(), -1);

    vector<int> q;
    q.push_back(s);
    c.parV[s] = s;
    for (size_t qi = 0; qi < q.size(); qi++) {
        int v = q[qi];
        if (v == t) break;
        for (auto [to, ee] : c.adj[v]) {
            if (c.parV[to] != -1) continue;
            c.parV[to] = v;
            c.parE[to] = ee;
            q.push_back(to);
        }
    }
    if (c.parV[t] == -1) return false;
    for (int v = t; v != s; v = c.parV[v]) {
        path.push_back(c.parE[v]);
    }
    return true;
}

void eraseTreeEdge(TreeCtx &c, int e) {
    for (int x : {curU[e], curV[e]}) {
        auto &v = c.adj[x];
        for (size_t i = 0; i < v.size(); i++) {
            if (v[i].second == e) {
                swap(v[i], v.back());
                v.pop_back();
                break;
            }
        }
    }
}

void addTreeEdge(TreeCtx &c, int e) {
    c.adj[curU[e]].push_back({curV[e], e});
    c.adj[curV[e]].push_back({curU[e], e});
}

void replaceEdge(vector<int> &tree, int removed, int added) {
    for (int &e : tree) {
        if (e == removed) {
            e = added;
            return;
        }
    }
}

vector<int> treeAt(const vector<int> &base, const vector<pair<int, int>> &ex, int k) {
    vector<int> t = base;
    for (int i = 0; i < k; i++) {
        replaceEdge(t, ex[i].second, ex[i].first);
    }
    return t;
}

bool makePath(const vector<int> &A, const vector<int> &B, vector<pair<int, int>> &ex) {
    ex.clear();
    TreeCtx c;
    buildCtx(c, A);

    vector<char> inB(m, 0);
    for (int e : B) inB[e] = 1;

    for (int e : B) {
        if (c.in[e]) continue;
        vector<int> path;
        if (!getPath(c, e, path)) return false;

        vector<int> cand;
        vector<int> all;
        for (int f : path) {
            if (inB[f]) continue;
            all.push_back(f);
            if (eqFind(e) != eqFind(f)) cand.push_back(f);
        }
        if (all.empty()) return false;

        int f;
        if (!cand.empty()) f = cand[rng() % cand.size()];
        else f = all[rng() % all.size()];

        ex.push_back({e, f});
        eraseTreeEdge(c, f);
        addTreeEdge(c, e);
        c.in[f] = 0;
        c.in[e] = 1;
    }
    return true;
}

bool compareTrees(const vector<int> &A, int scoreA, const vector<int> &B, int scoreB) {
    vector<pair<int, int>> ex;
    if (!makePath(A, B, ex)) return false;
    if (ex.empty()) return false;

    int lo = 0, hi = (int)ex.size();
    int slo = scoreA, shi = scoreB;

    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        vector<int> t = treeAt(A, ex, mid);
        int r = ask(t);
        int h = handleScore(t, r);
        if (h) return true;
        if (r != slo) {
            hi = mid;
            shi = r;
        } else {
            lo = mid;
            slo = r;
        }
    }

    classify(ex[lo].first, ex[lo].second, shi - slo);
    return true;
}

bool randomExchange(TreeCtx &ctx, int refScore) {
    if ((int)edgeList.size() <= N - 1) return false;

    for (int tries = 0; tries < 16; tries++) {
        int e = edgeList[rng() % edgeList.size()];
        if (ctx.in[e]) continue;

        vector<int> path;
        if (!getPath(ctx, e, path)) continue;

        vector<int> cand;
        for (int f : path) {
            if (eqFind(e) != eqFind(f)) cand.push_back(f);
        }
        if (cand.empty()) continue;

        int f = cand[rng() % cand.size()];
        vector<int> t = ctx.tree;
        replaceEdge(t, f, e);

        int r = ask(t);
        int h = handleScore(t, r);
        if (h) return true;

        if (r != refScore) {
            classify(e, f, r - refScore);
            return true;
        }

        eqUnion(e, f);
        if (!pending.empty()) {
            normalize();
            return true;
        }
    }
    return false;
}

bool exhaustiveSearch(TreeCtx &ctx, int refScore) {
    for (int e : edgeList) {
        if (ctx.in[e]) continue;
        vector<int> path;
        if (!getPath(ctx, e, path)) continue;

        for (int f : path) {
            if (eqFind(e) == eqFind(f)) continue;

            vector<int> t = ctx.tree;
            replaceEdge(t, f, e);

            int r = ask(t);
            int h = handleScore(t, r);
            if (h) return true;

            if (r != refScore) {
                classify(e, f, r - refScore);
                return true;
            }

            eqUnion(e, f);
            if (!pending.empty()) {
                normalize();
                return true;
            }
        }
    }
    return false;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n >> m)) return 0;

    U.resize(m);
    V.resize(m);
    alive.assign(m, 1);
    state.assign(m, -1);
    curU.assign(m, 0);
    curV.assign(m, 0);
    activePos.assign(m, -1);
    adj.assign(n, {});

    for (int i = 0; i < m; i++) {
        cin >> U[i] >> V[i];
    }

    dsu = DSU(n);

    eqParent.resize(m);
    eqState.assign(m, -1);
    eqMembers.assign(m, {});
    for (int i = 0; i < m; i++) {
        eqParent[i] = i;
        eqMembers[i].push_back(i);
    }

    rng.seed((uint64_t)chrono::steady_clock::now().time_since_epoch().count());

    normalize();

    while (true) {
        normalize();

        if (N <= 1) {
            printAnswer({});
        }

        vector<int> ref;
        if (!randomTree(ref)) {
            if (!dfsTree(ref)) return 0;
        }

        int refScore = ask(ref);
        int h = handleScore(ref, refScore);
        if (h) continue;

        TreeCtx ctx;
        buildCtx(ctx, ref);

        bool changed = false;
        for (int it = 0; it < 18 && !changed; it++) {
            if (it % 3 != 2) {
                if (randomExchange(ctx, refScore)) changed = true;
            } else {
                vector<int> other;
                if (!randomTree(other)) {
                    if (!dfsTree(other)) return 0;
                }

                int otherScore = ask(other);
                int hh = handleScore(other, otherScore);
                if (hh) {
                    changed = true;
                    break;
                }

                if (otherScore != refScore) {
                    if (compareTrees(ref, refScore, other, otherScore)) changed = true;
                } else if (otherScore <= refScore) {
                    ref.swap(other);
                    refScore = otherScore;
                    buildCtx(ctx, ref);
                }
            }
        }

        if (changed) continue;

        if (exhaustiveSearch(ctx, refScore)) continue;

        vector<int> bridges = findBridges();
        if ((int)forced.size() + (int)bridges.size() == n - 1) {
            printAnswer(bridges);
        }
    }

    return 0;
}
