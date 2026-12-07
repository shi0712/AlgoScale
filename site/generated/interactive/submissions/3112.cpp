#include <bits/stdc++.h>
using namespace std;

const int MAXN = 1024;

int n;
vector<bitset<MAXN>> cand, known;
vector<char> done;
long long knownEdges = 0;
int queries = 0;
mt19937 rng(712367821);

struct DSU {
    vector<int> p;

    void init(int n) {
        p.resize(n);
        iota(p.begin(), p.end(), 0);
    }

    int find(int x) {
        return p[x] == x ? x : p[x] = find(p[x]);
    }

    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        p[a] = b;
    }
} dsu;

string ask(const bitset<MAXN>& S) {
    cout << "?";
    for (int i = 0; i < n; i++) {
        cout << ' ' << (S.test(i) ? 1 : 0);
    }
    cout << endl;

    string s;
    if (!(cin >> s) || s == "-1") exit(0);
    if ((int)s.size() != n) exit(0);
    ++queries;
    return s;
}

void addKnown(int u, int v) {
    if (u == v) return;
    if (known[u].test(v)) return;

    known[u].set(v);
    known[v].set(u);
    ++knownEdges;

    cand[u].reset(v);
    cand[v].reset(u);
    dsu.unite(u, v);
}

void markDone(int v) {
    if (done[v]) return;
    done[v] = 1;
    for (int i = 0; i < n; i++) cand[i].reset(v);
    cand[v].reset();
}

long long countCand() {
    long long res = 0;
    for (int i = 0; i < n; i++) res += cand[i].count();
    return res / 2;
}

int countDone() {
    int res = 0;
    for (int i = 0; i < n; i++) res += done[i];
    return res;
}

bool finished() {
    return knownEdges + countCand() == n - 1;
}

vector<pair<int, int>> findBridges() {
    vector<vector<int>> g(n);
    for (int i = 0; i < n; i++) {
        bitset<MAXN> cur = known[i] | cand[i];
        for (int j = 0; j < n; j++) {
            if (cur.test(j)) g[i].push_back(j);
        }
    }

    vector<int> tin(n, -1), low(n, -1);
    vector<pair<int, int>> bridges;
    int timer = 0;

    function<void(int, int)> dfs = [&](int v, int p) {
        tin[v] = low[v] = timer++;
        for (int to : g[v]) {
            if (to == p) continue;
            if (tin[to] != -1) {
                low[v] = min(low[v], tin[to]);
            } else {
                dfs(to, v);
                low[v] = min(low[v], low[to]);
                if (low[to] > tin[v]) bridges.push_back({v, to});
            }
        }
    };

    for (int i = 0; i < n; i++) {
        if (tin[i] == -1) dfs(i, -1);
    }
    return bridges;
}

void cleanup() {
    bool changed = true;
    while (changed) {
        changed = false;

        vector<int> root(n);
        for (int i = 0; i < n; i++) root[i] = dsu.find(i);

        for (int v = 0; v < n; v++) {
            if (done[v]) continue;
            for (int u = 0; u < n; u++) {
                if (!cand[v].test(u)) continue;
                if (done[u] || root[u] == root[v]) {
                    cand[v].reset(u);
                    changed = true;
                }
            }
        }

        for (int v = 0; v < n; v++) {
            if (done[v]) continue;
            for (int u = 0; u < n; u++) {
                if (cand[v].test(u) && !cand[u].test(v)) {
                    cand[v].reset(u);
                    changed = true;
                }
            }
        }

        for (int v = 0; v < n; v++) {
            if (!done[v] && cand[v].none()) {
                markDone(v);
                changed = true;
            }
        }

        vector<pair<int, int>> bridges = findBridges();
        for (auto [u, v] : bridges) {
            if (!known[u].test(v)) {
                addKnown(u, v);
                changed = true;
            }
        }
    }
}

void askSingle(int u) {
    bitset<MAXN> S;
    S.set(u);
    string s = ask(S);

    for (int i = 0; i < n; i++) {
        if (i != u && s[i] == '1') addKnown(u, i);
    }
    markDone(u);
}

void applyGroup(const bitset<MAXN>& S, const string& s) {
    for (int v = 0; v < n; v++) {
        if (done[v]) continue;

        bool knownHit = (known[v] & S).any();
        bitset<MAXN> possible = cand[v] & S;

        if (s[v] == '0') {
            cand[v] &= ~S;
        } else if (!knownHit && possible.count() == 1) {
            int u = -1;
            for (int i = 0; i < n; i++) {
                if (possible.test(i)) {
                    u = i;
                    break;
                }
            }
            if (u != -1) addKnown(v, u);
        }
    }
}

bitset<MAXN> activeSet() {
    bitset<MAXN> active;
    for (int i = 0; i < n; i++) {
        if (!done[i]) active.set(i);
    }
    return active;
}

bitset<MAXN> randomSubset() {
    vector<int> act;
    for (int i = 0; i < n; i++) {
        if (!done[i]) act.push_back(i);
    }

    bitset<MAXN> S;
    if (act.empty()) return S;

    if (act.size() == 1) {
        S.set(act[0]);
        return S;
    }

    for (int v : act) {
        if (rng() & 1) S.set(v);
    }

    if (S.none()) S.set(act[rng() % act.size()]);
    if (S.count() == act.size()) S.reset(act[rng() % act.size()]);
    return S;
}

bitset<MAXN> independentSet(bool sparse) {
    vector<int> act;
    bitset<MAXN> active = activeSet();
    for (int i = 0; i < n; i++) {
        if (!done[i]) act.push_back(i);
    }

    bitset<MAXN> best;
    if (act.empty()) return best;

    int trials = sparse ? 5 : 7;
    for (int t = 0; t < trials; t++) {
        vector<int> order = act;
        shuffle(order.begin(), order.end(), rng);

        bitset<MAXN> S;
        for (int v : order) {
            bitset<MAXN> g = known[v] | cand[v];
            if ((g & S).none()) {
                if (!sparse || (rng() & 1)) S.set(v);
            }
        }

        if (S.count() > best.count()) best = S;
    }

    if (best.none()) best.set(act[rng() % act.size()]);
    return best;
}

vector<int> vertexCover() {
    bitset<MAXN> remaining = activeSet();
    vector<int> cover;

    while (true) {
        int best = -1;
        int bestDegree = 0;

        for (int v = 0; v < n; v++) {
            if (!remaining.test(v)) continue;
            int deg = (cand[v] & remaining).count();
            if (deg > bestDegree) {
                bestDegree = deg;
                best = v;
            }
        }

        if (best == -1) break;
        cover.push_back(best);
        remaining.reset(best);
    }

    return cover;
}

int maxCandidateVertex() {
    int best = -1;
    int bestDegree = -1;
    for (int v = 0; v < n; v++) {
        if (done[v]) continue;
        int deg = cand[v].count();
        if (deg > bestDegree) {
            bestDegree = deg;
            best = v;
        }
    }
    return best;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    cand.assign(n, bitset<MAXN>());
    known.assign(n, bitset<MAXN>());
    done.assign(n, 0);
    dsu.init(n);

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i != j) cand[i].set(j);
        }
    }

    for (int t = 0; t < 6 && !finished(); t++) {
        cleanup();
        if (finished()) break;

        long long beforeKnown = knownEdges;
        long long beforeCand = countCand();
        int beforeDone = countDone();

        bitset<MAXN> S = randomSubset();
        if (S.none()) break;

        if (S.count() == 1) {
            int u = -1;
            for (int i = 0; i < n; i++) {
                if (S.test(i)) u = i;
            }
            askSingle(u);
        } else {
            string s = ask(S);
            applyGroup(S, s);
        }

        cleanup();

        bool progress = knownEdges > beforeKnown ||
                        countCand() < beforeCand ||
                        countDone() > beforeDone;

        if (!progress) break;

        if (t >= 1 && !finished()) {
            bitset<MAXN> m = independentSet(false);
            if (m.count() >= 3) break;
        }
    }

    int groupTurn = 0;

    while (!finished()) {
        cleanup();
        if (finished()) break;

        vector<int> cover = vertexCover();

        if (cover.size() <= 3 || queries >= 60) {
            for (int u : cover) {
                if (finished()) break;
                if (!done[u]) {
                    askSingle(u);
                    cleanup();
                }
            }

            if (!finished()) {
                for (int i = 0; i < n && !finished(); i++) {
                    if (!done[i]) {
                        askSingle(i);
                        cleanup();
                    }
                }
            }
            break;
        }

        bitset<MAXN> S = independentSet((groupTurn++ & 1) == 0);

        if (S.count() <= 1) {
            int u = maxCandidateVertex();
            if (u == -1) break;
            askSingle(u);
            cleanup();
            continue;
        }

        long long beforeKnown = knownEdges;
        long long beforeCand = countCand();
        int beforeDone = countDone();

        string s = ask(S);
        applyGroup(S, s);
        cleanup();

        bool progress = knownEdges > beforeKnown ||
                        countCand() < beforeCand ||
                        countDone() > beforeDone;

        if (!progress) {
            int u = maxCandidateVertex();
            if (u == -1) break;
            askSingle(u);
            cleanup();
        }
    }

    cleanup();

    cout << "!" << endl;
    for (int u = 0; u < n; u++) {
        for (int v = u + 1; v < n; v++) {
            if (known[u].test(v) || (cand[u].test(v) && cand[v].test(u))) {
                cout << u + 1 << ' ' << v + 1 << endl;
            }
        }
    }

    return 0;
}
