#include <bits/stdc++.h>
using namespace std;

int n;
vector<vector<int>> adj;

vector<int> bfs(int s, vector<int>& dist, vector<int>* par = nullptr) {
    dist.assign(n + 1, -1);
    if (par) par->assign(n + 1, 0);
    vector<int> q;
    q.reserve(n);
    q.push_back(s);
    dist[s] = 0;
    for (size_t i = 0; i < q.size(); ++i) {
        int v = q[i];
        for (int to : adj[v]) {
            if (dist[to] != -1) continue;
            dist[to] = dist[v] + 1;
            if (par) (*par)[to] = v;
            q.push_back(to);
        }
    }
    return q;
}

int ceil_log2(int x) {
    int ans = 0;
    long long p = 1;
    while (p < x) {
        p <<= 1;
        ++ans;
    }
    return ans;
}

int shrink_steps(int x, int num, int den) {
    int ans = 0;
    long long cur = x;
    while (cur > 1) {
        cur = (cur * num + den - 1) / den;
        ++ans;
    }
    return ans;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    adj.assign(n + 1, {});

    for (int i = 2; i <= n; ++i) {
        int p;
        if (!(cin >> p)) return 0;
        adj[i].push_back(p);
        adj[p].push_back(i);
    }

    vector<int> d0, da, db;
    vector<int> q0 = bfs(1, d0);
    int a = q0.back();
    vector<int> qa = bfs(a, da);
    int b = qa.back();
    bfs(b, db);

    int root = 1;
    int bestCost = INT_MAX;
    int bestEcc = INT_MAX;
    int bestDeg = INT_MAX;

    for (int v = 1; v <= n; ++v) {
        int ecc = max(da[v], db[v]);
        int deg = (int)adj[v].size();
        int factorSteps = (deg == 3 ? shrink_steps(n, 3, 4)
                                   : shrink_steps(n, 2, 3));
        int cost = ceil_log2(ecc + 1) + factorSteps;
        if (cost < bestCost ||
            (cost == bestCost && ecc < bestEcc) ||
            (cost == bestCost && ecc == bestEcc && deg < bestDeg)) {
            bestCost = cost;
            bestEcc = ecc;
            bestDeg = deg;
            root = v;
        }
    }

    vector<int> parent(n + 1, 0), depth(n + 1, 0);
    vector<int> tin(n + 1, 0), tout(n + 1, 0), order;
    vector<int> st;
    st.push_back(root);

    while (!st.empty()) {
        int v = st.back();
        st.pop_back();
        tin[v] = (int)order.size();
        order.push_back(v);
        for (int to : adj[v]) {
            if (to == parent[v]) continue;
            parent[to] = v;
            depth[to] = depth[v] + 1;
            st.push_back(to);
        }
    }

    vector<int> subSize(n + 1, 1);
    for (int i = n - 1; i >= 0; --i) {
        int v = order[i];
        if (parent[v]) subSize[parent[v]] += subSize[v];
    }
    for (int v = 1; v <= n; ++v) tout[v] = tin[v] + subSize[v];

    vector<int> cand = order;

    auto ask = [&](int u, int k) -> int {
        cout << "? " << u << ' ' << k << endl;
        int o;
        if (!(cin >> o)) exit(0);
        if (o == -1) exit(0);
        if (o != 0 && o != 1) exit(0);
        return o;
    };

    vector<int> freq(n + 1, 0);
    vector<char> mark(n + 1, 0);
    vector<int> weight(n + 1, 0);
    vector<int> bestDist;

    while (cand.size() > 1) {
        int m = (int)cand.size();

        int bestType = -1;
        int bestU = -1;
        int bestK = -1;
        int bestScore = INT_MAX;
        int bestImbalance = INT_MAX;

        auto consider = [&](int type, int u, int k, int yes,
                            const vector<int>* dist) {
            int no = m - yes;
            if (yes <= 0 || no <= 0) return;
            int score = max(yes, no);
            int imbalance = abs(yes - no);
            if (score < bestScore ||
                (score == bestScore && imbalance < bestImbalance)) {
                bestScore = score;
                bestImbalance = imbalance;
                bestType = type;
                bestU = u;
                bestK = k;
                if (dist) bestDist = *dist;
            }
        };

        bool sameDepth = true;
        int firstDepth = depth[cand[0]];
        for (int x : cand) {
            if (depth[x] != firstDepth) {
                sameDepth = false;
                break;
            }
        }

        if (!sameDepth) {
            fill(freq.begin(), freq.end(), 0);
            for (int x : cand) ++freq[depth[x]];
            int yes = 0;
            for (int k = 0; k <= n; ++k) {
                yes += freq[k];
                consider(0, root, k, yes, nullptr);
            }
        } else {
            int d = firstDepth;
            for (int v = 1; v <= n; ++v) {
                if (depth[v] > d) continue;
                auto first = lower_bound(
                    cand.begin(), cand.end(), tin[v],
                    [&](int x, int value) { return tin[x] < value; });
                auto last = lower_bound(
                    cand.begin(), cand.end(), tout[v],
                    [&](int x, int value) { return tin[x] < value; });
                int cnt = (int)(last - first);
                consider(1, v, d - depth[v], cnt, nullptr);
            }
        }

        int lowerBound = (m + 1) / 2;

        if (bestType == -1) {
            bfs(cand[0], bestDist);
            bestType = 2;
            bestU = cand[0];
            bestK = 0;
            bestScore = m - 1;
        }

        if (bestScore > lowerBound) {
            fill(mark.begin(), mark.end(), 0);
            for (int x : cand) mark[x] = 1;

            fill(weight.begin(), weight.end(), 0);
            for (int i = n - 1; i >= 0; --i) {
                int v = order[i];
                weight[v] += mark[v];
                if (parent[v]) weight[parent[v]] += weight[v];
            }

            int centroid = root;
            while (true) {
                int heavy = 0;
                for (int to : adj[centroid]) {
                    if (to == parent[centroid]) continue;
                    if (weight[to] > m / 2) {
                        heavy = to;
                        break;
                    }
                }
                if (heavy == 0) break;
                centroid = heavy;
            }

            vector<int> centers;
            auto addCenter = [&](int v) {
                if (v <= 0 || v > n) return;
                if (find(centers.begin(), centers.end(), v) == centers.end()) {
                    centers.push_back(v);
                }
            };

            vector<int> distC, parC;
            bfs(centroid, distC, &parC);

            int far1 = cand[0];
            for (int x : cand) {
                if (distC[x] > distC[far1]) far1 = x;
            }

            vector<int> distF, parF;
            bfs(far1, distF, &parF);

            int far2 = cand[0];
            for (int x : cand) {
                if (distF[x] > distF[far2]) far2 = x;
            }

            addCenter(centroid);
            for (int to : adj[centroid]) addCenter(to);
            addCenter(root);
            addCenter(far1);
            addCenter(far2);

            auto addPath = [&](int from, int to, const vector<int>& par) {
                int v = from;
                int len = 0;
                int next = 1;
                while (v != to && v != 0) {
                    v = par[v];
                    ++len;
                    if (len == next) {
                        addCenter(v);
                        if (next < (1 << 14)) next <<= 1;
                    }
                }
            };

            addPath(far1, centroid, parC);
            addPath(far2, far1, parF);

            if (m <= 48) {
                for (int x : cand) addCenter(x);
            }

            vector<int> dist;
            for (int center : centers) {
                bfs(center, dist);
                fill(freq.begin(), freq.end(), 0);
                for (int x : cand) ++freq[dist[x]];

                int yes = 0;
                for (int k = 0; k <= n; ++k) {
                    yes += freq[k];
                    consider(2, center, k, yes, &dist);
                }
                if (bestScore == lowerBound) break;
            }
        }

        int response = ask(bestU, bestK);

        vector<int> next;
        next.reserve(cand.size());

        for (int x : cand) {
            bool inside;
            if (bestType == 0) {
                inside = depth[x] <= bestK;
            } else if (bestType == 1) {
                inside = tin[bestU] <= tin[x] && tin[x] < tout[bestU];
            } else {
                inside = bestDist[x] <= bestK;
            }
            if ((response == 1) == inside) next.push_back(x);
        }

        cand.swap(next);
        if (cand.empty()) return 0;
    }

    cout << "! " << cand[0] << endl;
    return 0;
}
