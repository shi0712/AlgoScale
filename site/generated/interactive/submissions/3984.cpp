#include <bits/stdc++.h>
using namespace std;

struct Fenwick {
    int n;
    vector<int> bit;
    Fenwick(int n=0): n(n), bit(n+1,0) {}
    void add(int idx, int delta) { for (; idx <= n; idx += idx & -idx) bit[idx] += delta; }
    int kth(int k) const {
        int idx = 0, mask = 1;
        while ((mask << 1) <= n) mask <<= 1;
        for (; mask; mask >>= 1) {
            int nxt = idx + mask;
            if (nxt <= n && bit[nxt] < k) { idx = nxt; k -= bit[nxt]; }
        }
        return idx + 1;
    }
};
struct Node { int key, l, T; };
struct MinCmp { bool operator()(const Node& a, const Node& b) const { return a.key > b.key; } };

int main() {
    int n, m;
    if (scanf("%d %d", &n, &m) != 2) return 0;
    int maxVal = n*n;
    int stride = n + 2;
    int maxDiag = 2*n;
    int D = maxDiag - 1;
    int W = D + 2;
    vector<vector<int>> G(n+1, vector<int>(n+1));
    vector<int> posX(maxVal+1), posY(maxVal+1);
    for (int i = 1; i <= n; ++i) for (int j = 1; j <= n; ++j) {
        if (scanf("%d", &G[i][j]) != 1) return 0;
        posX[G[i][j]] = i; posY[G[i][j]] = j;
    }
    const int INF = 1000000000;
    vector<int> diagVal((maxDiag + 2) * stride, 0);
    for (int d = 2; d <= maxDiag; ++d) {
        int xlo = max(1, d - n), xhi = min(n, d - 1);
        for (int x = xlo; x <= xhi; ++x) diagVal[d*stride + x] = G[x][d - x];
    }
    vector<int> rowPref(n+1, 0);
    for (int j = 1; j <= n; ++j) rowPref[j] = max(rowPref[j-1], G[1][j]);

    vector<int> startMin(2*n + 5, INF);
    {
        vector<int> sprev(n+2, INF), scur(n+2, INF);
        sprev[2] = G[2][1]; startMin[1] = G[2][1];
        for (int d = 4; d <= maxDiag; ++d) {
            fill(scur.begin(), scur.end(), INF);
            int xlo = max(2, d - n), xhi = min(n, d - 1), mn = INF;
            const int* drow = &diagVal[d * stride];
            for (int x = xlo; x <= xhi; ++x) {
                int b = sprev[x]; if (sprev[x-1] < b) b = sprev[x-1];
                if (b < INF) { int g = drow[x]; int val = b > g ? b : g; scur[x] = val; if (val < mn) mn = val; }
            }
            startMin[d - 2] = mn;
            sprev.swap(scur);
        }
    }

    Fenwick fw(maxVal);
    vector<int> freq(maxVal + 1, 0);
    long long totalKnown = 0;
    auto insertVal = [&](int v) { ++freq[v]; ++totalKnown; fw.add(v, 1); };
    auto getCutoff = [&]() -> int { return totalKnown < m ? INF : fw.kth(m); };

    int g11 = G[1][1], g21 = G[2][1], gnn = G[n][n];
    vector<int> LB((n + 1) * W, 0);
    vector<unsigned char> done((n + 1) * W, 0);
    vector<unsigned char> covered((n + 1) * W, 0);

    for (int l = 1; l <= n; ++l) {
        insertVal(rowPref[l]); done[l*W + 1] = 1;
        int v2 = g21; if (l >= 2) v2 = max(v2, rowPref[l-1]);
        insertVal(v2); done[l*W + 2] = 1;
    }
    insertVal(gnn); done[1*W + D] = 1;

    // no fixed coverage initialization: keep all non-free windows eligible for frontier

    vector<int> prevDP((maxDiag + 2) * stride, INF), currDP((maxDiag + 2) * stride, INF);
    vector<int> diagMin(maxDiag + 2, INF);
    for (int l = 1; l <= n; ++l) {
        if (l == 1) {
            for (int d = 2; d <= maxDiag; ++d) {
                int xlo = max(2, d - n), xhi = min(n, d - 1), mn = INF;
                int base = d * stride; const int* drow = &diagVal[base];
                for (int x = xlo; x <= xhi; ++x) { int val = drow[x]; prevDP[base + x] = val; if (val < mn) mn = val; }
                diagMin[d] = mn;
            }
        } else {
            for (int d = l + 2; d <= maxDiag; ++d) {
                int xlo = max(2, d - n), xhi = min(n, d - 1), mn = INF;
                int base = d * stride, basePrev = (d - 1) * stride;
                const int* drow = &diagVal[base]; int* currRow = &currDP[base]; const int* prevRow = &prevDP[basePrev];
                for (int x = xlo; x <= xhi; ++x) {
                    int b = prevRow[x]; if (prevRow[x - 1] < b) b = prevRow[x - 1];
                    int val = INF; if (b < INF) { int g = drow[x]; val = b > g ? b : g; }
                    currRow[x] = val; if (val < mn) mn = val;
                }
                diagMin[d] = mn;
            }
            prevDP.swap(currDP);
        }
        int* lbRow = &LB[l * W];
        for (int T = 1; T <= D; ++T) {
            int b = l;
            if (T <= l) { int r = rowPref[l - T + 1]; if (r > b) b = r; }
            if (T >= 2 && T <= l + 1) { if (g21 > b) b = g21; }
            if (T == D) { if (gnn > b) b = gnn; }
            if (T >= 2 && T < l) { int s = startMin[T - 1]; if (s > b) b = s; }
            else if (T == l) { if (l >= 2) { int s = startMin[l - 1]; if (s > b) b = s; } }
            else if (T >= l + 1) { int s = diagMin[T + 1]; if (s > b) b = s; }
            lbRow[T] = b;
        }
    }

    vector<Node> heap;
    heap.reserve((size_t)n * D);
    for (int l = 1; l <= n; ++l) {
        int* lbRow = &LB[l * W];
        for (int T = 1; T <= D; ++T) if (!done[l*W + T]) heap.push_back({lbRow[T], l, T});
    }
    MinCmp cmp;
    make_heap(heap.begin(), heap.end(), cmp);

    auto addCoverage = [&](int l, int tc, int v) {
        int L = max(1, tc);
        int Rr = min(D, tc + l - 1);
        int* lbRow = &LB[l * W];
        for (int tt = L; tt <= Rr; ++tt) {
            int idx = l*W + tt;
            covered[idx] = 1;
            if (!done[idx] && lbRow[tt] < v) lbRow[tt] = v;
        }
    };
    auto addRowCoverage = [&](int l, int y, int v) {
        int Rr = min(D, l - y + 1);
        int* lbRow = &LB[l * W];
        for (int tt = 1; tt <= Rr; ++tt) {
            int idx = l*W + tt;
            covered[idx] = 1;
            if (!done[idx] && lbRow[tt] < v) lbRow[tt] = v;
        }
    };

    auto doQuery = [&](int l, int T) {
        done[l*W + T] = 1;
        printf("? %d %d\n", l, T);
        fflush(stdout);
        int v;
        if (scanf("%d", &v) != 1) exit(0);
        insertVal(v);
        int x = posX[v], y = posY[v];
        if (x >= 2) {
            int tc = x + y - 1;
            addCoverage(l, tc, v);
            return pair<int,int>{1, tc};
        } else {
            addRowCoverage(l, y, v);
            return pair<int,int>{0, y};
        }
    };

    // Phase 1: frontier exploration to cover every layer's time range by known cells.
    vector<int> dir(n+1, 1);
    vector<unsigned char> frontierDone(n+1, 0);
    int remainingLayers = n;
    for (int l = 1; l <= n; ++l) {
        if (!frontierDone[l]) { /* count */ }
    }
    while (remainingLayers > 0) {
        int cutoff = getCutoff();
        bool any = false;
        // iterate layers; pick one frontier query at a time
        for (int l = 1; l <= n; ++l) {
            if (frontierDone[l]) continue;
            int* lbRow = &LB[l * W];
            int T = -1;
            if (dir[l] >= 0) {
                for (int cand = 1; cand <= D; ++cand) {
                    int idx = l*W + cand;
                    if (done[idx] || covered[idx]) continue;
                    if (lbRow[cand] >= cutoff) { done[idx] = 1; continue; }
                    T = cand; break;
                }
            } else {
                for (int cand = D; cand >= 1; --cand) {
                    int idx = l*W + cand;
                    if (done[idx] || covered[idx]) continue;
                    if (lbRow[cand] >= cutoff) { done[idx] = 1; continue; }
                    T = cand; break;
                }
            }
            if (T == -1) {
                frontierDone[l] = 1;
                --remainingLayers;
                continue;
            }
            auto info = doQuery(l, T);
            if (info.first == 1) {
                int tc = info.second;
                int left = T - tc;
                int right = (tc + l - 1) - T;
                dir[l] = (right >= left ? 1 : -1);
            } else {
                int y = info.second;
                int Rr = min(D, l - y + 1);
                int left = T - 1;
                int right = Rr - T;
                dir[l] = (right >= left ? 1 : -1);
            }
            any = true;
            break; // restart layer loop from 1; fairness/rescan
        }
        if (!any) break;
    }

    // Phase 2: deferred pairs, best-first by current lower bound.
    while (!heap.empty()) {
        Node top = heap.front();
        int idx = top.l * W + top.T;
        if (done[idx]) { pop_heap(heap.begin(), heap.end(), cmp); heap.pop_back(); continue; }
        int cur = LB[idx];
        if (top.key != cur) {
            pop_heap(heap.begin(), heap.end(), cmp);
            heap.back().key = cur;
            push_heap(heap.begin(), heap.end(), cmp);
            continue;
        }
        int cutoff = getCutoff();
        if (cutoff < INF && top.key >= cutoff) break;
        pop_heap(heap.begin(), heap.end(), cmp);
        heap.pop_back();
        doQuery(top.l, top.T);
    }

    string out;
    out.reserve(2 + (size_t)m * 7);
    out.push_back('!');
    int need = m;
    for (int v = 1; v <= maxVal && need > 0; ++v) {
        int take = min(need, freq[v]);
        for (int k = 0; k < take; ++k) { out.push_back(' '); out += to_string(v); }
        need -= take;
    }
    out.push_back('\n');
    fwrite(out.data(), 1, out.size(), stdout);
    fflush(stdout);
    return 0;
}
