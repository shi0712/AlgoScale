#include <bits/stdc++.h>
using namespace std;

struct Solver {
    int n;
    vector<int> par, depth;
    vector<vector<int>> adj, ch, levels;
    vector<int> order; // preorder
    vector<int> cdpar, cdlev;
    vector<vector<int>> cdAnc;

    // scratch arrays
    vector<int> distArr, cntArr, cdw;
    vector<int> bfsQueue;

    void readAndBuild() {
        ios::sync_with_stdio(false);
        cin.tie(nullptr);
        cin >> n;
        par.assign(n, 0);
        ch.assign(n, {});
        adj.assign(n, {});
        depth.assign(n, 0);
        for (int i = 1; i < n; ++i) {
            int p;
            cin >> p;
            --p;
            par[i] = p;
            adj[p].push_back(i);
            adj[i].push_back(p);
            ch[p].push_back(i);
            depth[i] = depth[p] + 1;
        }
        int D = 0;
        for (int i = 0; i < n; ++i) D = max(D, depth[i]);
        levels.assign(D + 1, {});
        for (int i = 0; i < n; ++i) levels[depth[i]].push_back(i);

        // iterative preorder
        order.clear();
        order.reserve(n);
        vector<int> st;
        st.push_back(0);
        while (!st.empty()) {
            int v = st.back(); st.pop_back();
            order.push_back(v);
            for (int i = (int)ch[v].size() - 1; i >= 0; --i) st.push_back(ch[v][i]);
        }

        buildCentroidDecomposition();

        distArr.assign(n, 0);
        cntArr.assign(n, 0);
        cdw.assign(n, 0);
        bfsQueue.reserve(n);
    }

    void buildCentroidDecomposition() {
        cdpar.assign(n, -1);
        cdlev.assign(n, 0);
        cdAnc.assign(n, {});
        vector<char> removed(n, 0);
        vector<int> compParent(n, -1), sz(n, 0), comp;
        comp.reserve(n);

        vector<pair<int,int>> tasks;
        tasks.push_back({0, -1});
        while (!tasks.empty()) {
            auto [entry, parentCentroid] = tasks.back();
            tasks.pop_back();
            if (removed[entry]) continue;
            comp.clear();
            vector<int> st;
            st.push_back(entry);
            compParent[entry] = -1;
            while (!st.empty()) {
                int v = st.back(); st.pop_back();
                comp.push_back(v);
                for (int w : adj[v]) {
                    if (removed[w] || w == compParent[v]) continue;
                    compParent[w] = v;
                    st.push_back(w);
                }
            }
            int tot = (int)comp.size();
            for (int v : comp) sz[v] = 1;
            for (int i = tot - 1; i >= 0; --i) {
                int v = comp[i];
                if (compParent[v] != -1) sz[compParent[v]] += sz[v];
            }
            int centroid = -1, bestMax = tot + 1;
            for (int v : comp) {
                int mx = tot - sz[v];
                for (int w : adj[v]) {
                    if (removed[w]) continue;
                    if (compParent[w] == v) mx = max(mx, sz[w]);
                }
                if (mx < bestMax) {
                    bestMax = mx;
                    centroid = v;
                }
            }
            removed[centroid] = 1;
            cdpar[centroid] = parentCentroid;
            cdlev[centroid] = (parentCentroid == -1 ? 0 : cdlev[parentCentroid] + 1);
            for (int w : adj[centroid]) {
                if (!removed[w]) tasks.push_back({w, centroid});
            }
        }
        for (int v = 0; v < n; ++v) {
            int u = v;
            while (u != -1) {
                cdAnc[v].push_back(u);
                u = cdpar[u];
            }
        }
    }

    // Evaluate all radii centered at u. Update best split.
    void evalCenter(int u, const vector<int>& act, int W, int& bestsc, int& bu, int& bk) {
        bfsQueue.clear();
        fill(distArr.begin(), distArr.end(), -1);
        bfsQueue.push_back(u);
        distArr[u] = 0;
        int maxd = 0;
        for (int qi = 0; qi < (int)bfsQueue.size(); ++qi) {
            int v = bfsQueue[qi];
            int dv = distArr[v];
            if (dv > maxd) maxd = dv;
            for (int w : adj[v]) {
                if (distArr[w] < 0) {
                    distArr[w] = dv + 1;
                    bfsQueue.push_back(w);
                }
            }
        }
        fill(cntArr.begin(), cntArr.begin() + maxd + 1, 0);
        for (int v : act) ++cntArr[distArr[v]];
        int s = 0;
        for (int k = 0; k <= maxd; ++k) {
            s += cntArr[k];
            if (s > 0 && s < W) {
                int sc = min(s, W - s);
                if (sc > bestsc) {
                    bestsc = sc;
                    bu = u;
                    bk = k;
                }
            }
        }
    }

    void run() {
        vector<int> act(n);
        iota(act.begin(), act.end(), 0);
        const int K = 64;

        while ((int)act.size() > 1) {
            int W = (int)act.size();

            // Same depth?
            int d0 = depth[act[0]];
            bool same = true;
            for (int v : act) {
                if (depth[v] != d0) { same = false; break; }
            }

            // active weight in each centroid-decomposition component
            fill(cdw.begin(), cdw.end(), 0);
            for (int v : act) {
                for (int c : cdAnc[v]) ++cdw[c];
            }

            vector<int> cands;
            cands.reserve(K + 3);
            auto addCand = [&](int x) {
                for (int y : cands) if (y == x) return;
                cands.push_back(x);
            };
            vector<pair<int,int>> vp;
            vp.reserve(n);
            for (int c = 0; c < n; ++c) {
                if (cdw[c] > 0) vp.push_back({cdw[c], c});
            }
            int take = min((int)vp.size(), K);
            auto cmp = [](const pair<int,int>& a, const pair<int,int>& b) {
                if (a.first != b.first) return a.first > b.first;
                return a.second < b.second;
            };
            if (take < (int)vp.size()) nth_element(vp.begin(), vp.begin() + take, vp.end(), cmp);
            sort(vp.begin(), vp.begin() + take, cmp);
            for (int i = 0; i < take; ++i) addCand(vp[i].second);
            addCand(0);

            if (same) {
                fill(cntArr.begin(), cntArr.end(), 0);
                for (int v : act) cntArr[v] = 1;
                for (int idx = n - 1; idx >= 0; --idx) {
                    int v = order[idx];
                    if (v != 0) cntArr[par[v]] += cntArr[v];
                }
                int levelNode = -1, bestsc = -1;
                for (int v = 0; v < n; ++v) {
                    if (depth[v] > d0) continue;
                    int s = cntArr[v];
                    if (s == 0 || s == W) continue;
                    int sc = min(s, W - s);
                    if (sc > bestsc) {
                        bestsc = sc;
                        levelNode = v;
                    }
                }
                if (levelNode >= 0) addCand(levelNode);
            }

            int bestsc = -1, bu = -1, bk = -1;
            int maxPossible = W / 2;
            for (int u : cands) {
                evalCenter(u, act, W, bestsc, bu, bk);
                if (bestsc == maxPossible) break;
            }

            // Partition active set according to chosen center/radius.
            bfsQueue.clear();
            fill(distArr.begin(), distArr.end(), -1);
            bfsQueue.push_back(bu);
            distArr[bu] = 0;
            for (int qi = 0; qi < (int)bfsQueue.size(); ++qi) {
                int v = bfsQueue[qi];
                int dv = distArr[v];
                for (int w : adj[v]) {
                    if (distArr[w] < 0) {
                        distArr[w] = dv + 1;
                        bfsQueue.push_back(w);
                    }
                }
            }

            cout << "? " << (bu + 1) << ' ' << bk << '\n' << flush;
            int o;
            if (!(cin >> o)) return; // failed read: terminate

            vector<int> nxt;
            nxt.reserve(max(bk == -1 ? 0 : 1, 1));
            if (o == 1) {
                for (int v : act) if (distArr[v] <= bk) nxt.push_back(v);
            } else {
                for (int v : act) if (distArr[v] > bk) nxt.push_back(v);
            }
            act.swap(nxt);
        }

        cout << "! " << (act[0] + 1) << '\n' << flush;
    }
};

int main() {
    Solver s;
    s.readAndBuild();
    s.run();
    return 0;
}
