#include <bits/stdc++.h>
using namespace std;

struct SegTree {
    int n;
    vector<int> mn, lazy;
    static constexpr int INF = 1000000000;

    explicit SegTree(int n_) : n(n_), mn(4 * n_ + 5, 0), lazy(4 * n_ + 5, 0) {}

    void apply(int v, int x) {
        mn[v] += x;
        lazy[v] += x;
    }

    void push(int v) {
        if (lazy[v] != 0) {
            apply(v * 2, lazy[v]);
            apply(v * 2 + 1, lazy[v]);
            lazy[v] = 0;
        }
    }

    void add(int v, int l, int r, int ql, int qr, int x) {
        if (ql > qr || ql > r || qr < l) return;
        if (ql <= l && r <= qr) {
            apply(v, x);
            return;
        }
        push(v);
        int m = (l + r) / 2;
        add(v * 2, l, m, ql, qr, x);
        add(v * 2 + 1, m + 1, r, ql, qr, x);
        mn[v] = min(mn[v * 2], mn[v * 2 + 1]);
    }

    void setPoint(int v, int l, int r, int pos, int x) {
        if (l == r) {
            mn[v] = x;
            lazy[v] = 0;
            return;
        }
        push(v);
        int m = (l + r) / 2;
        if (pos <= m) setPoint(v * 2, l, m, pos, x);
        else setPoint(v * 2 + 1, m + 1, r, pos, x);
        mn[v] = min(mn[v * 2], mn[v * 2 + 1]);
    }

    int findPositive(int v, int l, int r) {
        if (mn[v] <= 0) return -1;
        if (l == r) return l;
        push(v);
        int m = (l + r) / 2;
        int x = findPositive(v * 2, l, m);
        if (x != -1) return x;
        return findPositive(v * 2 + 1, m + 1, r);
    }

    void add(int l, int r, int x) {
        if (l > r) return;
        add(1, 1, n, l, r, x);
    }

    void disable(int pos) {
        setPoint(1, 1, n, pos, INF);
    }

    int findPositive() {
        return findPositive(1, 1, n);
    }
};

struct Solver {
    int n;
    SegTree seg;

    vector<int> infoType, infoU, delTime;
    vector<char> placed;
    vector<array<int, 2>> adj;
    vector<int> deg;

    set<int> aliveSet, needSet;

    vector<int> tokV, tokC;
    vector<char> tokAlive;
    vector<vector<int>> vertexTokens;
    set<int> allTokens;
    set<pair<int, int>> h0, h1, h2;

    vector<pair<int, int>> compEnds;
    vector<char> compAlive;
    int compCount = 0;
    int timer = 0;

    explicit Solver(int n_)
        : n(n_), seg(n_), infoType(n_ + 1, -1), infoU(n_ + 1, 0),
          delTime(n_ + 1, 0), placed(n_ + 1, 0), adj(n_ + 1, {0, 0}),
          deg(n_ + 1, 0), vertexTokens(n_ + 1) {
        for (int i = 1; i <= n; i++) {
            aliveSet.insert(i);
            needSet.insert(i);
        }
    }

    void addCoverage(int type, int u, int delta) {
        if (type == 0) {
            seg.add(1, n, delta);
        } else if (type == 1) {
            seg.add(1, u - 1, delta);
            seg.add(u + 1, n, delta);
        } else if (type == 2) {
            seg.add(1, u - 1, delta);
        }
    }

    void applyTokenInfo(int t, int delta, int type, int u) {
        if (type == 0) {
            if (delta > 0) h0.insert({0, t});
            else h0.erase({0, t});
            addCoverage(type, u, delta);
        } else if (type == 1) {
            if (delta > 0) h1.insert({u, t});
            else h1.erase({u, t});
            addCoverage(type, u, delta);
        } else if (type == 2) {
            if (delta > 0) h2.insert({u, t});
            else h2.erase({u, t});
            addCoverage(type, u, delta);
        }
    }

    int newToken(int v, int c) {
        int t = (int)tokV.size();
        tokV.push_back(v);
        tokC.push_back(c);
        tokAlive.push_back(1);
        allTokens.insert(t);
        vertexTokens[v].push_back(t);
        applyTokenInfo(t, 1, infoType[v], infoU[v]);
        return t;
    }

    void removeToken(int t) {
        if (!tokAlive[t]) return;
        int v = tokV[t];
        applyTokenInfo(t, -1, infoType[v], infoU[v]);
        allTokens.erase(t);
        tokAlive[t] = 0;
        auto &vec = vertexTokens[v];
        auto it = find(vec.begin(), vec.end(), t);
        if (it != vec.end()) vec.erase(it);
    }

    void updateInfo(int v, int type, int u) {
        int oldType = infoType[v];
        int oldU = infoU[v];
        for (int t : vertexTokens[v]) {
            applyTokenInfo(t, -1, oldType, oldU);
        }
        infoType[v] = type;
        infoU[v] = u;
        for (int t : vertexTokens[v]) {
            applyTokenInfo(t, 1, type, u);
        }
    }

    void replaceEndpoints(int c, int a, int b) {
        auto old = compEnds[c];
        if (old.first >= 0 && tokAlive[old.first]) removeToken(old.first);
        if (old.second >= 0 && tokAlive[old.second]) removeToken(old.second);
        int t1 = newToken(a, c);
        int t2 = newToken(b, c);
        compEnds[c] = {t1, t2};
    }

    int newComponent(int a, int b) {
        int c = (int)compEnds.size();
        compEnds.push_back({-1, -1});
        compAlive.push_back(1);
        ++compCount;
        replaceEndpoints(c, a, b);
        return c;
    }

    void addEdge(int a, int b) {
        adj[a][deg[a]++] = b;
        adj[b][deg[b]++] = a;
    }

    bool known(int t, int label) {
        int v = tokV[t];
        int type = infoType[v];
        if (type < 0) return false;
        if (delTime[label] != 0 && delTime[v] >= delTime[label]) return false;
        if (type == 0) return true;
        if (type == 1) return label != infoU[v];
        return label < infoU[v];
    }

    vector<int> getCandidates(int label) {
        vector<int> res;
        auto consider = [&](int t) {
            if (!tokAlive[t] || !known(t, label)) return;
            int c = tokC[t];
            for (int q : res) {
                if (tokC[q] == c) return;
            }
            if (res.size() < 2) res.push_back(t);
        };

        int scanned = 0;
        for (auto it = h0.begin(); it != h0.end() && res.size() < 2 && scanned < 128; ++it, ++scanned) {
            consider(it->second);
        }
        scanned = 0;
        for (auto it = h1.begin(); it != h1.end() && res.size() < 2 && scanned < 128; ++it, ++scanned) {
            if (it->first == label) continue;
            consider(it->second);
        }
        auto it = h2.lower_bound({label + 1, -1});
        scanned = 0;
        for (; it != h2.end() && res.size() < 2 && scanned < 128; ++it, ++scanned) {
            consider(it->second);
        }
        return res;
    }

    int otherToken(int c, int t) {
        auto e = compEnds[c];
        return e.first == t ? e.second : e.first;
    }

    void appendVertex(int c, int t, int v) {
        int o = otherToken(c, t);
        int ev = tokV[t];
        int ov = tokV[o];
        replaceEndpoints(c, ov, v);
        addEdge(ev, v);
    }

    void mergeWithVertex(int t1, int t2, int v) {
        int c1 = tokC[t1], c2 = tokC[t2];
        int o1 = otherToken(c1, t1);
        int o2 = otherToken(c2, t2);
        int ev1 = tokV[t1], ev2 = tokV[t2];
        int ov1 = tokV[o1], ov2 = tokV[o2];

        removeToken(compEnds[c1].first);
        removeToken(compEnds[c1].second);
        removeToken(compEnds[c2].first);
        removeToken(compEnds[c2].second);
        compAlive[c1] = compAlive[c2] = 0;
        --compCount;

        addEdge(ev1, v);
        addEdge(ev2, v);
        newComponent(ov1, ov2);
    }

    void mergeDirect(int t1, int t2) {
        int c1 = tokC[t1], c2 = tokC[t2];
        int o1 = otherToken(c1, t1);
        int o2 = otherToken(c2, t2);
        int ev1 = tokV[t1], ev2 = tokV[t2];
        int ov1 = tokV[o1], ov2 = tokV[o2];

        removeToken(compEnds[c1].first);
        removeToken(compEnds[c1].second);
        removeToken(compEnds[c2].first);
        removeToken(compEnds[c2].second);
        compAlive[c1] = compAlive[c2] = 0;
        --compCount;

        addEdge(ev1, ev2);
        newComponent(ov1, ov2);
    }

    void placeWith(int v, const vector<int> &cand) {
        if (cand.empty()) {
            newComponent(v, v);
        } else if (cand.size() >= 2) {
            mergeWithVertex(cand[0], cand[1], v);
        } else {
            appendVertex(tokC[cand[0]], cand[0], v);
        }
    }

    void place(int v) {
        placeWith(v, getCandidates(v));
    }

    bool tryMerge(bool exhaustive) {
        bool any = false;
        int tokenLimit = exhaustive ? 1000000 : 8;
        int scanLimit = exhaustive ? 1000000 : 128;

        while (true) {
            vector<int> starts;
            int cnt = 0;
            for (auto it = h0.begin(); it != h0.end() && cnt < tokenLimit; ++it, ++cnt) {
                starts.push_back(it->second);
            }
            cnt = 0;
            for (auto it = h1.begin(); it != h1.end() && cnt < tokenLimit; ++it, ++cnt) {
                starts.push_back(it->second);
            }
            cnt = 0;
            for (auto it = h2.begin(); it != h2.end() && cnt < tokenLimit; ++it, ++cnt) {
                starts.push_back(it->second);
            }

            bool found = false;
            for (int t : starts) {
                if (!tokAlive[t]) continue;
                int scanned = 0;
                for (int f : allTokens) {
                    if (++scanned > scanLimit) break;
                    if (!tokAlive[f] || tokC[f] == tokC[t]) continue;
                    if (known(t, tokV[f])) {
                        mergeDirect(t, f);
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            if (!found) break;
            any = true;
        }
        return any;
    }

    bool coversNeed(int t, int exclude) {
        if (needSet.empty()) return true;
        int v = tokV[t];
        int type = infoType[v];
        if (type == 0) return true;
        if (type == 1) {
            auto it = needSet.find(infoU[v]);
            return it == needSet.end() || *it == exclude;
        }
        if (type == 2) {
            auto it = needSet.rbegin();
            int mx = *it;
            if (mx == exclude) {
                ++it;
                if (it == needSet.rend()) return true;
                mx = *it;
            }
            return mx < infoU[v];
        }
        return false;
    }

    void markPlaced(int v) {
        placed[v] = 1;
        if (needSet.erase(v)) seg.disable(v);
    }

    bool tryPlace() {
        if (compCount == 0) return false;
        int v = seg.findPositive();
        if (v == -1) return false;
        vector<int> cand = getCandidates(v);
        if (compCount > 1) {
            if (cand.size() < 2) return false;
            placeWith(v, cand);
            markPlaced(v);
            return true;
        }
        for (int t : cand) {
            int o = otherToken(tokC[t], t);
            if (coversNeed(o, v)) {
                placeWith(v, {t});
                markPlaced(v);
                return true;
            }
        }
        return false;
    }

    void run() {
        int r = 1;
        while (true) {
            while (tryMerge(false)) {}
            while (tryPlace()) {}

            if (compCount == 1 && needSet.empty()) break;

            if (aliveSet.empty()) {
                tryMerge(true);
                if (compCount == 1 && needSet.empty()) break;
                break;
            }

            int k = (int)aliveSet.size();
            int base = (compCount == 1 ? 3 : 1);
            int rr = max(r, base);
            rr = min(rr, k - 1);
            int d = max(0, k - 1 - rr);

            cout << "? " << d << endl;
            int v, u;
            if (!(cin >> v) || v < 0) return;
            if (!(cin >> u) || u < 0) return;

            if (v == 0) {
                r = rr + 1;
                continue;
            }

            int type;
            if (u == 0) type = 0;
            else if (rr <= 1) type = 1;
            else type = 2;

            delTime[v] = ++timer;
            aliveSet.erase(v);

            if (!placed[v]) {
                infoType[v] = type;
                infoU[v] = u;
                if (needSet.erase(v)) seg.disable(v);
                place(v);
                placed[v] = 1;
            } else {
                updateInfo(v, type, u);
            }
            r = 1;
        }

        int cid = -1;
        for (int i = 0; i < (int)compAlive.size(); i++) {
            if (compAlive[i]) {
                cid = i;
                break;
            }
        }
        if (cid == -1) return;

        int start = tokV[compEnds[cid].first];
        vector<int> path;
        int prev = 0, cur = start;
        while (cur != 0) {
            path.push_back(cur);
            int nxt = 0;
            for (int i = 0; i < deg[cur]; i++) {
                if (adj[cur][i] != prev) {
                    nxt = adj[cur][i];
                    break;
                }
            }
            prev = cur;
            cur = nxt;
        }

        cout << "!";
        for (int x : path) cout << ' ' << x;
        cout << endl;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 2) {
        cout << "! 1 2" << endl;
        return 0;
    }

    Solver solver(n);
    solver.run();
    return 0;
}
