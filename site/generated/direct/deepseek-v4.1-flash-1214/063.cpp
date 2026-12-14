#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static const int MAXV = 505;
static const int MAXE = 12000;
static const int MAXPUSH = 12000;
static const int MAXHEAP = 20000;
static const int INF_CAP = 100000000;
static const int INF_INT = 1000000000;
static const int64 INF_LL = (int64)4e18;

class FastScanner {
    static const int SZ = 1 << 20;
    char buf[SZ];
    int ptr = 0, len = 0;

    char getChar() {
        if (ptr >= len) {
            len = (int)fread(buf, 1, SZ, stdin);
            ptr = 0;
            if (len == 0) return 0;
        }
        return buf[ptr++];
    }

public:
    template <class T>
    bool readInt(T &out) {
        char c;
        do {
            c = getChar();
            if (!c) return false;
        } while (c <= ' ');

        bool neg = false;
        if (c == '-') {
            neg = true;
            c = getChar();
        }

        T val = 0;
        while (c >= '0' && c <= '9') {
            val = val * 10 + (c - '0');
            c = getChar();
        }
        out = neg ? -val : val;
        return true;
    }
};

int N;
int head[MAXV], to[MAXE], nxt[MAXE], cap[MAXE];
int64 edgeCost[MAXE], potentialArr[MAXV];
int edgeCnt;

void addArc(int u, int v, int capacity, int64 cost) {
    to[edgeCnt] = v;
    cap[edgeCnt] = capacity;
    edgeCost[edgeCnt] = cost;
    nxt[edgeCnt] = head[u];
    head[u] = edgeCnt++;

    to[edgeCnt] = u;
    cap[edgeCnt] = 0;
    edgeCost[edgeCnt] = -cost;
    nxt[edgeCnt] = head[v];
    head[v] = edgeCnt++;
}

/* Binary heap for the first (unbounded-distance) Dijkstra. */
struct HeapNode {
    int64 d;
    int v;
};

HeapNode heapArr[MAXHEAP];
int heapSize = 0;

inline void heapPush(int64 d, int v) {
    HeapNode cur{d, v};
    int i = heapSize++;
    while (i > 0) {
        int p = (i - 1) >> 1;
        if (heapArr[p].d <= cur.d) break;
        heapArr[i] = heapArr[p];
        i = p;
    }
    heapArr[i] = cur;
}

inline HeapNode heapPop() {
    HeapNode ret = heapArr[0];
    HeapNode last = heapArr[--heapSize];
    if (heapSize > 0) {
        int i = 0;
        while (true) {
            int l = i * 2 + 1;
            if (l >= heapSize) break;
            int r = l + 1;
            int child = (r < heapSize && heapArr[r].d < heapArr[l].d) ? r : l;
            if (last.d <= heapArr[child].d) break;
            heapArr[i] = heapArr[child];
            i = child;
        }
        heapArr[i] = last;
    }
    return ret;
}

/* Dinic on the zero-reduced-cost residual graph. */
int levelArr[MAXV], iterEdge[MAXV], queArr[MAXV];

bool bfsZero(int source, int sink) {
    fill(levelArr, levelArr + N, -1);
    int qh = 0, qt = 0;
    queArr[qt++] = source;
    levelArr[source] = 0;

    while (qh < qt) {
        int u = queArr[qh++];
        for (int e = head[u]; e != -1; e = nxt[e]) {
            if (cap[e] <= 0) continue;
            int v = to[e];
            if (levelArr[v] != -1) continue;
            if (edgeCost[e] + potentialArr[u] - potentialArr[v] != 0) continue;
            levelArr[v] = levelArr[u] + 1;
            queArr[qt++] = v;
        }
    }
    return levelArr[sink] != -1;
}

int dfsZero(int u, int sink, int pushed) {
    if (u == sink) return pushed;

    for (int &e = iterEdge[u]; e != -1; e = nxt[e]) {
        if (cap[e] <= 0) continue;
        int v = to[e];
        if (levelArr[v] != levelArr[u] + 1) continue;
        if (edgeCost[e] + potentialArr[u] - potentialArr[v] != 0) continue;

        int got = dfsZero(v, sink, min(pushed, cap[e]));
        if (got > 0) {
            cap[e] -= got;
            cap[e ^ 1] += got;
            return got;
        }
    }
    return 0;
}

int maxFlowZero(int source, int sink) {
    int total = 0;
    while (bfsZero(source, sink)) {
        for (int i = 0; i < N; ++i) iterEdge[i] = head[i];
        while (true) {
            int pushed = dfsZero(source, sink, INF_CAP);
            if (pushed == 0) break;
            total += pushed;
        }
    }
    return total;
}

/* Bucket queue for reduced distances strictly smaller than delta <= 100. */
int bucketHead[105];
int bucketNode[MAXPUSH], bucketNext[MAXPUSH];
int bucketCnt;

inline void bucketPush(int dist, int v) {
    bucketNode[bucketCnt] = v;
    bucketNext[bucketCnt] = bucketHead[dist];
    bucketHead[dist] = bucketCnt++;
}

inline void appendInt(string &out, int64 x) {
    if (x == 0) {
        out.push_back('0');
        return;
    }
    if (x < 0) {
        out.push_back('-');
        x = -x;
    }
    char tmp[24];
    int len = 0;
    while (x > 0) {
        tmp[len++] = char('0' + x % 10);
        x /= 10;
    }
    while (len > 0) out.push_back(tmp[--len]);
}

int main() {
    FastScanner fs;

    int T;
    fs.readInt(T);

    static int64 hWeight[505], vWeight[505];
    static int64 distLL[MAXV];
    static int distSmall[MAXV];
    static int64 phi[MAXV];

    string output;
    output.reserve(1 << 20);

    while (T--) {
        int n, m, k;
        fs.readInt(n);
        fs.readInt(m);
        fs.readInt(k);

        int V = n * m;
        int SS = V;
        int TT = V + 1;
        N = V + 2;

        edgeCnt = 0;
        fill(head, head + N, -1);
        fill(potentialArr, potentialArr + N, 0);

        /* Horizontal edges. */
        int hCnt = n * (m - 1);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m - 1; ++j) {
                int64 w;
                fs.readInt(w);
                hWeight[i * (m - 1) + j] = w;

                int u = i * m + j;
                int v = u + 1;
                /* Undirected edge: two directed unit-capacity arcs. */
                addArc(u, v, 1, w);
                addArc(v, u, 1, w);
            }
        }

        /* Vertical edges. */
        int vCnt = (n - 1) * m;
        for (int i = 0; i < n - 1; ++i) {
            for (int j = 0; j < m; ++j) {
                int64 w;
                fs.readInt(w);
                vWeight[i * m + j] = w;

                int u = i * m + j;
                int v = u + m;
                addArc(u, v, 1, w);
                addArc(v, u, 1, w);
            }
        }

        /* Super source and sink. */
        for (int i = 0; i < n; ++i) {
            addArc(SS, i * m, INF_CAP, 0);
            addArc(i * m + (m - 1), TT, INF_CAP, 0);
        }

        /* First Dijkstra: also discovers the original shortest distance D. */
        fill(distLL, distLL + N, INF_LL);
        heapSize = 0;
        distLL[SS] = 0;
        heapPush(0, SS);

        int64 D = -1;
        while (heapSize > 0) {
            HeapNode cur = heapPop();
            int64 d = cur.d;
            int u = cur.v;
            if (d != distLL[u]) continue;
            if (u == TT) {
                D = d;
                break;
            }

            for (int e = head[u]; e != -1; e = nxt[e]) {
                if (cap[e] <= 0) continue;
                int v = to[e];
                int64 rc = edgeCost[e] + potentialArr[u] - potentialArr[v];
                int64 nd = d + rc;
                if (nd < distLL[v]) {
                    distLL[v] = nd;
                    heapPush(nd, v);
                }
            }
        }

        int64 L = D + k;

        /* Update potentials with cap D. */
        for (int v = 0; v < N; ++v) {
            int64 add = (distLL[v] < D ? distLL[v] : D);
            potentialArr[v] += add;
        }

        /* Send all flow whose reduced cost is now zero. */
        maxFlowZero(SS, TT);

        /* Subsequent iterations. Marginal costs are integers < L,
           and all lie in [D, D+k), so there are at most k rounds. */
        while (true) {
            int64 currentCost = potentialArr[TT] - potentialArr[SS];
            int delta = (int)(L - currentCost); /* 1..k */

            bucketCnt = 0;
            for (int d = 0; d < delta; ++d) bucketHead[d] = -1;
            for (int v = 0; v < N; ++v) distSmall[v] = INF_INT;

            distSmall[SS] = 0;
            bucketPush(0, SS);

            bool found = false;
            int foundDist = -1;

            for (int d = 0; d < delta && !found; ++d) {
                while (bucketHead[d] != -1) {
                    int id = bucketHead[d];
                    bucketHead[d] = bucketNext[id];
                    int u = bucketNode[id];

                    if (distSmall[u] != d) continue;

                    if (u == TT) {
                        found = true;
                        foundDist = d;
                        break;
                    }

                    for (int e = head[u]; e != -1; e = nxt[e]) {
                        if (cap[e] <= 0) continue;
                        int v = to[e];

                        int64 rc = edgeCost[e] + potentialArr[u] - potentialArr[v];

                        /* Only distances strictly less than delta matter. */
                        if (rc < (int64)(delta - d)) {
                            int nd = d + (int)rc;
                            if (nd < distSmall[v]) {
                                distSmall[v] = nd;
                                bucketPush(nd, v);
                            }
                        }
                    }
                }
            }

            if (found) {
                int capDist = foundDist;
                for (int v = 0; v < N; ++v) {
                    int add = (distSmall[v] < capDist ? distSmall[v] : capDist);
                    potentialArr[v] += add;
                }

                /* All shortest paths at this marginal cost become zero-cost. */
                maxFlowZero(SS, TT);
            } else {
                /* No residual path has cost < L. Raise the potential
                   difference to exactly L for the final primal solution. */
                for (int v = 0; v < N; ++v) {
                    int add = (distSmall[v] < delta ? distSmall[v] : delta);
                    potentialArr[v] += add;
                }
                break;
            }
        }

        /* Clamp potentials to [potential[SS], potential[TT]] to fix all
           first-column potentials to the lower end and all last-column
           potentials to the upper end. */
        int64 lo = potentialArr[SS];
        int64 hi = potentialArr[TT];

        for (int v = 0; v < V; ++v) {
            int64 val = potentialArr[v];
            if (val < lo) val = lo;
            if (val > hi) val = hi;
            phi[v] = val;
        }

        /* Compute minimum operation count. */
        int64 answer = 0;

        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m - 1; ++j) {
                int u = i * m + j;
                int v = u + 1;
                int64 w = hWeight[i * (m - 1) + j];
                int64 diff = llabs(phi[u] - phi[v]);
                if (diff > w) answer += diff - w;
            }
        }

        for (int i = 0; i < n - 1; ++i) {
            for (int j = 0; j < m; ++j) {
                int u = i * m + j;
                int v = u + m;
                int64 w = vWeight[i * m + j];
                int64 diff = llabs(phi[u] - phi[v]);
                if (diff > w) answer += diff - w;
            }
        }

        appendInt(output, answer);
        output.push_back('\n');

        /* Print modified horizontal weights. */
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m - 1; ++j) {
                if (j > 0) output.push_back(' ');
                int u = i * m + j;
                int v = u + 1;
                int64 w = hWeight[i * (m - 1) + j];
                int64 diff = llabs(phi[u] - phi[v]);
                int64 nw = w + (diff > w ? diff - w : 0);
                appendInt(output, nw);
            }
            output.push_back('\n');
        }

        /* Print modified vertical weights. */
        for (int i = 0; i < n - 1; ++i) {
            for (int j = 0; j < m; ++j) {
                if (j > 0) output.push_back(' ');
                int u = i * m + j;
                int v = u + m;
                int64 w = vWeight[i * m + j];
                int64 diff = llabs(phi[u] - phi[v]);
                int64 nw = w + (diff > w ? diff - w : 0);
                appendInt(output, nw);
            }
            output.push_back('\n');
        }
    }

    fwrite(output.data(), 1, output.size(), stdout);
    return 0;
}
