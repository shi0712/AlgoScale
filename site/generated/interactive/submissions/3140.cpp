#include <bits/stdc++.h>
using namespace std;

constexpr int MAXN = 500;
constexpr int INF = 1000000000;

struct Snake {
    vector<bitset<MAXN>> A, F, B;
    vector<int> cap, forced;
    vector<int> minCache, maxCache, minVer, maxVer;
    int ver = 0;
};

struct Node {
    int key, ub, id, ver;
};

struct Cmp {
    bool operator()(const Node& a, const Node& b) const {
        if (a.key != b.key) return a.key > b.key;
        if (a.ub != b.ub) return a.ub > b.ub;
        return a.id < b.id;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    const int D = 2 * n - 1;
    vector<int> grid(n * n);
    vector<int> posX(n * n + 1), posY(n * n + 1);

    for (int x = 0; x < n; x++) {
        for (int y = 0; y < n; y++) {
            int v;
            cin >> v;
            grid[x * n + y] = v;
            posX[v] = x;
            posY[v] = y;
        }
    }

    vector<int> rowPref(n);
    for (int y = 0; y < n; y++) {
        rowPref[y] = grid[y];
        if (y > 0) rowPref[y] = max(rowPref[y], rowPref[y - 1]);
    }

    vector<vector<pair<int, int>>> diagCells(D);
    for (int x = 0; x < n; x++) {
        for (int y = 0; y < n; y++) {
            diagCells[x + y].push_back({grid[x * n + y], x});
        }
    }

    vector<vector<int>> diagVals(D);
    vector<vector<bitset<MAXN>>> pref(D);
    for (int k = 0; k < D; k++) {
        sort(diagCells[k].begin(), diagCells[k].end());
        int cnt = (int)diagCells[k].size();
        diagVals[k].resize(cnt);
        pref[k].resize(cnt + 1);
        pref[k][0].reset();
        for (int j = 0; j < cnt; j++) {
            diagVals[k][j] = diagCells[k][j].first;
            pref[k][j + 1] = pref[k][j];
            pref[k][j + 1].set(diagCells[k][j].second);
        }
    }
    diagCells.clear();
    diagCells.shrink_to_fit();

    auto loDiag = [&](int k) {
        return max(1, k - (n - 1));
    };
    auto hiDiag = [&](int k) {
        return min(n - 1, k);
    };
    auto idOf = [&](int l, int T) {
        return (l - 1) * D + (T - 1);
    };

    vector<int> smin(n * D, INF), smax(n * D, -1);

    vector<int> fixedMin(n, 0), fixedMax(n, 0);
    {
        vector<int> pmin(n, INF), pmax(n, -1), cmin(n), cmax(n);
        pmin[1] = pmax[1] = grid[n];
        fixedMin[1] = fixedMax[1] = grid[n];
        for (int q = 2; q <= n - 1; q++) {
            fill(cmin.begin(), cmin.end(), INF);
            fill(cmax.begin(), cmax.end(), -1);
            int k = q;
            for (int x = loDiag(k); x <= hiDiag(k); x++) {
                int y = k - x;
                int val = grid[x * n + y];
                int bestMin = INF;
                if (pmin[x] < INF) bestMin = min(bestMin, max(pmin[x], val));
                if (x > 0 && pmin[x - 1] < INF) bestMin = min(bestMin, max(pmin[x - 1], val));
                cmin[x] = bestMin;

                int bestMax = -1;
                if (pmax[x] >= 0) bestMax = max(bestMax, pmax[x]);
                if (x > 0 && pmax[x - 1] >= 0) bestMax = max(bestMax, pmax[x - 1]);
                cmax[x] = bestMax < 0 ? -1 : max(bestMax, val);
            }
            int mn = INF, mx = -1;
            for (int x = loDiag(k); x <= hiDiag(k); x++) {
                mn = min(mn, cmin[x]);
                mx = max(mx, cmax[x]);
            }
            fixedMin[q] = mn;
            fixedMax[q] = mx;
            swap(pmin, cmin);
            swap(pmax, cmax);
        }
    }

    for (int l = 1; l <= n; l++) {
        for (int T = 1; T <= l; T++) {
            int id = idOf(l, T);
            int row = rowPref[l - T];
            smin[id] = max(row, fixedMin[T - 1]);
            smax[id] = max(row, fixedMax[T - 1]);
        }
    }

    {
        vector<int> pmin(n), pmax(n), cmin(n), cmax(n);
        for (int s = 1; s < D; s++) {
            fill(pmin.begin(), pmin.end(), INF);
            fill(pmax.begin(), pmax.end(), -1);
            for (int x = loDiag(s); x <= hiDiag(s); x++) {
                int val = grid[x * n + (s - x)];
                pmin[x] = val;
                pmax[x] = val;
            }
            int maxLen = min(n, D - s);
            for (int len = 1; len <= maxLen; len++) {
                int k = s + len - 1;
                if (len > 1) {
                    fill(cmin.begin(), cmin.end(), INF);
                    fill(cmax.begin(), cmax.end(), -1);
                    for (int x = loDiag(k); x <= hiDiag(k); x++) {
                        int val = grid[x * n + (k - x)];
                        int bestMin = INF;
                        if (pmin[x] < INF) bestMin = min(bestMin, max(pmin[x], val));
                        if (x > 0 && pmin[x - 1] < INF) bestMin = min(bestMin, max(pmin[x - 1], val));
                        cmin[x] = bestMin;

                        int bestMax = -1;
                        if (pmax[x] >= 0) bestMax = max(bestMax, pmax[x]);
                        if (x > 0 && pmax[x - 1] >= 0) bestMax = max(bestMax, pmax[x - 1]);
                        cmax[x] = bestMax < 0 ? -1 : max(bestMax, val);
                    }
                    swap(pmin, cmin);
                    swap(pmax, cmax);
                }
                int mn = INF, mx = -1;
                for (int x = loDiag(k); x <= hiDiag(k); x++) {
                    mn = min(mn, pmin[x]);
                    mx = max(mx, pmax[x]);
                }
                int id = idOf(len, s + len);
                smin[id] = mn;
                smax[id] = mx;
            }
        }
    }

    vector<Snake> snakes(n + 1);
    for (int l = 1; l <= n; l++) {
        Snake& sn = snakes[l];
        sn.A.resize(D);
        sn.F.resize(D);
        sn.B.resize(D);
        sn.cap.assign(D, INF);
        sn.forced.assign(D, -1);
        sn.minCache.assign(D, INF);
        sn.maxCache.assign(D, -1);
        sn.minVer.assign(D, -1);
        sn.maxVer.assign(D, -1);
    }

    vector<int> version(n + 1, 0);

    auto rebuild = [&](int l) {
        Snake& sn = snakes[l];
        ++version[l];
        sn.ver = version[l];

        sn.A[0].reset();
        for (int k = 1; k < D; k++) {
            int cnt = (int)(upper_bound(diagVals[k].begin(), diagVals[k].end(), sn.cap[k]) - diagVals[k].begin());
            sn.A[k] = pref[k][cnt];
            if (sn.forced[k] >= 0) {
                sn.A[k].reset();
                sn.A[k].set(sn.forced[k]);
            }
        }

        sn.F[0].reset();
        sn.F[0].set(0);
        sn.F[1] = sn.A[1] & (sn.F[0] << 1);
        for (int k = 2; k < D; k++) {
            sn.F[k] = sn.A[k] & (sn.F[k - 1] | (sn.F[k - 1] << 1));
        }

        bitset<MAXN> endMask;
        endMask.set(n - 1);
        sn.B[D - 1] = sn.A[D - 1] & endMask;
        for (int k = D - 2; k >= 1; k--) {
            sn.B[k] = sn.A[k] & (sn.B[k + 1] | (sn.B[k + 1] >> 1));
        }
    };

    auto applyFact = [&](int l, int T, int v) {
        Snake& sn = snakes[l];
        bool changed = false;
        int s = max(1, T - l);
        int e = T - 1;
        for (int k = s; k <= e; k++) {
            if (v < sn.cap[k]) {
                sn.cap[k] = v;
                changed = true;
            }
        }
        if (posX[v] > 0) {
            int k = posX[v] + posY[v];
            if (k >= s && k <= e && sn.forced[k] != posX[v]) {
                sn.forced[k] = posX[v];
                changed = true;
            }
        }
        return changed;
    };

    vector<char> known(n * D, 0);
    priority_queue<int> best;
    auto addValue = [&](int v) {
        if ((int)best.size() < m) {
            best.push(v);
        } else if (v < best.top()) {
            best.pop();
            best.push(v);
        }
    };

    for (int id = 0; id < n * D; id++) {
        if (smin[id] == smax[id]) {
            known[id] = 1;
            addValue(smax[id]);
        }
    }

    vector<char> changed(n + 1, 0);
    for (int l = 1; l <= n; l++) {
        for (int T = 1; T <= D; T++) {
            int id = idOf(l, T);
            if (known[id] && applyFact(l, T, smax[id])) changed[l] = 1;
        }
    }
    for (int l = 1; l <= n; l++) {
        if (changed[l]) rebuild(l);
    }

    auto getMin = [&](int l, int k) {
        Snake& sn = snakes[l];
        if (sn.minVer[k] == sn.ver) return sn.minCache[k];
        bitset<MAXN> c = sn.F[k] & sn.B[k];
        int ans = INF;
        if (c.any()) {
            int lo = 0, hi = (int)diagVals[k].size();
            while (lo < hi) {
                int mid = (lo + hi) / 2;
                if ((c & pref[k][mid]).any()) hi = mid;
                else lo = mid + 1;
            }
            if (lo > 0) ans = diagVals[k][lo - 1];
        }
        sn.minVer[k] = sn.ver;
        sn.minCache[k] = ans;
        return ans;
    };

    auto getMax = [&](int l, int k) {
        Snake& sn = snakes[l];
        if (sn.maxVer[k] == sn.ver) return sn.maxCache[k];
        bitset<MAXN> c = sn.F[k] & sn.B[k];
        int ans = -1;
        if (c.any()) {
            int lo = 0, hi = (int)diagVals[k].size();
            while (lo < hi) {
                int mid = (lo + hi + 1) / 2;
                if ((c & pref[k][mid]).any()) lo = mid;
                else hi = mid - 1;
            }
            if (lo > 0) ans = diagVals[k][lo - 1];
        }
        sn.maxVer[k] = sn.ver;
        sn.maxCache[k] = ans;
        return ans;
    };

    auto cheapBound = [&](int l, int T, int limit) {
        int id = idOf(l, T);
        int b = smin[id];
        int s = max(1, T - l);
        int e = T - 1;
        for (int k = s; k <= e; k++) {
            b = max(b, getMin(l, k));
            if (b > limit) return b;
        }
        return b;
    };

    auto lowMask = [&](int k, int x) -> bitset<MAXN> {
        int cnt = (int)(upper_bound(diagVals[k].begin(), diagVals[k].end(), x) - diagVals[k].begin());
        return pref[k][cnt];
    };

    auto evalMin = [&](int l, int T, int lower) {
        int init = (T <= l ? rowPref[l - T] : 0);
        int s = max(1, T - l);
        int e = T - 1;
        if (s > e) return init;
        if (lower >= INF) return INF;

        Snake& sn = snakes[l];
        auto feasible = [&](int x) {
            bitset<MAXN> r = sn.F[s] & sn.B[s] & lowMask(s, x);
            for (int k = s + 1; k <= e; k++) {
                r = (r | (r << 1)) & sn.A[k] & lowMask(k, x);
                if (r.none()) return false;
            }
            return (r & sn.B[e]).any();
        };

        int lo = lower, hi = n * n;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (feasible(mid)) hi = mid;
            else lo = mid + 1;
        }
        return max(init, lo);
    };

    auto evalMax = [&](int l, int T) {
        int init = (T <= l ? rowPref[l - T] : 0);
        int s = max(1, T - l);
        int e = T - 1;
        int ans = 0;
        for (int k = s; k <= e; k++) ans = max(ans, getMax(l, k));
        return max(init, ans);
    };

    priority_queue<Node, vector<Node>, Cmp> pq;
    for (int l = 1; l <= n; l++) {
        for (int T = 1; T <= D; T++) {
            int id = idOf(l, T);
            if (!known[id]) pq.push(Node{smin[id], smax[id], id, 0});
        }
    }

    vector<int> refreshed(n * D, -1);

    while (!pq.empty()) {
        Node nd = pq.top();
        pq.pop();

        if (known[nd.id]) continue;

        int l = nd.id / D + 1;
        int T = nd.id % D + 1;
        int thr = (int)best.size() < m ? INF : best.top();

        if (nd.ver != version[l]) {
            if (nd.key > thr) break;
            if (refreshed[nd.id] == version[l]) continue;
            refreshed[nd.id] = version[l];

            int b = cheapBound(l, T, thr);
            if (b > thr) continue;

            int ub;
            if (b == smax[nd.id]) ub = b;
            else ub = evalMax(l, T);

            if (b == ub) {
                known[nd.id] = 1;
                addValue(b);
                if (applyFact(l, T, b)) rebuild(l);
                continue;
            }

            int mn = evalMin(l, T, b);
            if (mn > thr) continue;

            if (mn == ub) {
                known[nd.id] = 1;
                addValue(mn);
                if (applyFact(l, T, mn)) rebuild(l);
                continue;
            }

            pq.push(Node{mn, ub, nd.id, version[l]});
            continue;
        }

        if (nd.key > thr) break;

        cout << "? " << l << ' ' << T << endl;
        int v;
        if (!(cin >> v) || v < 0) return 0;

        known[nd.id] = 1;
        addValue(v);
        if (applyFact(l, T, v)) rebuild(l);
    }

    vector<int> answer;
    while (!best.empty()) {
        answer.push_back(best.top());
        best.pop();
    }
    sort(answer.begin(), answer.end());

    cout << '!';
    for (int v : answer) cout << ' ' << v;
    cout << endl;
    return 0;
}
