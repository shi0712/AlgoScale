#include <bits/stdc++.h>
using namespace std;

using i64 = long long;
using i128 = __int128_t;
using u32 = uint32_t;
using u64 = uint64_t;

// ---------- Fast input ----------
class FastScanner {
    static constexpr int BUF_SIZE = 1 << 20;
    char buf[BUF_SIZE];
    int ptr = 0, len = 0;

    char getChar() {
        if (ptr >= len) {
            len = (int)fread(buf, 1, BUF_SIZE, stdin);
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

// ---------- Geometry sweep globals ----------
int N;
vector<int> CX, CY, CRAD, CVAL;
vector<int> parentCircle;

vector<int> tl, tr, tpar;
vector<u32> priorityValue;
int treapRoot = 0;
i64 sweepX = 0;

inline int circleOfNode(int node) {
    return (node - 1) >> 1;
}

// lower arc: node odd  -> sign -1
// upper arc: node even -> sign +1
inline int signOfNode(int node) {
    return (node & 1) ? -1 : 1;
}

inline i64 getD(int node) {
    int c = circleOfNode(node);
    i64 dx = sweepX - (i64)CX[c];
    i64 d = (i64)CRAD[c] * CRAD[c] - dx * dx;
    return d < 0 ? 0 : d;
}

inline int sign128(i128 x) {
    return (x > 0) - (x < 0);
}

inline int sign64(i64 x) {
    return (x > 0) - (x < 0);
}

// Sign of K + d * sqrt(W), where d is small (-2, 0, 2).
inline int signLinearSqrt(i128 K, int d, i128 W) {
    if (d == 0 || W == 0) return sign128(K);
    if (K == 0) return (d > 0) ? 1 : -1;

    int sk = sign128(K);
    int sd = (d > 0) ? 1 : -1;
    if (sk == sd) return sk;

    i128 absK = (K < 0) ? -K : K;
    i128 lhs = absK * absK;
    i128 rhs = (i128)d * (i128)d * W;

    if (lhs > rhs) return sk;
    if (lhs < rhs) return sd;
    return 0;
}

// Sign of a + b*sqrt(u) + c*sqrt(v), b,c in {-1,0,1}.
inline int signTwoSqrt(i64 a, int b, i64 u, int c, i64 v) {
    if (u == 0) b = 0;
    if (v == 0) c = 0;

    int sa = sign64(a);
    if (b == 0 && c == 0) return sa;

    int sm = 0;
    if (b == 0) {
        sm = (c > 0) ? 1 : -1;
    } else if (c == 0) {
        sm = (b > 0) ? 1 : -1;
    } else if (b == c) {
        sm = (b > 0) ? 1 : -1;
    } else {
        if (u > v) sm = (b > 0) ? 1 : -1;
        else if (u < v) sm = (c > 0) ? 1 : -1;
        else sm = 0;
    }

    if (sm == 0) return sa;
    if (a == 0) return sm;
    if (sa == sm) return sa;

    // Compare |M| and |a|, M = b*sqrt(u) + c*sqrt(v).
    // |M|^2 - a^2 = u + v - a^2 + 2bc*sqrt(uv).
    i128 K = (i128)u + (i128)v - (i128)a * (i128)a;
    int d = 2 * b * c;
    i128 W = (i128)u * (i128)v;

    int sq = signLinearSqrt(K, d, W);
    if (sq > 0) return sm; // |M| > |a|
    if (sq < 0) return sa; // |M| < |a|
    return 0;
}

// Compare vertical positions of two active arcs at sweepX.
// Returns true iff arc a is strictly below arc b (right-hand side limit).
inline bool lessNode(int a, int b) {
    if (a == b) return false;

    int ca = circleOfNode(a);
    int cb = circleOfNode(b);
    int sa = signOfNode(a);
    int sb = signOfNode(b);

    i64 D1 = getD(a);
    i64 D2 = getD(b);

    double y1 = (double)CY[ca] + (D1 == 0 ? 0.0 : (double)sa * sqrt((double)D1));
    double y2 = (double)CY[cb] + (D2 == 0 ? 0.0 : (double)sb * sqrt((double)D2));

    constexpr double EPS = 1e-4;
    double diff = y1 - y2;
    if (diff < -EPS) return true;
    if (diff > EPS) return false;

    // Exact comparison.
    i64 aInt = (i64)CY[ca] - (i64)CY[cb];
    int sgn = signTwoSqrt(aInt, sa, D1, -sb, D2);
    if (sgn < 0) return true;
    if (sgn > 0) return false;

    // Equal at sweepX. Use right-hand-side symbolic ordering.
    if (D1 == 0 && D2 == 0) {
        if (sa != sb) return sa < sb;
        int r1 = CRAD[ca], r2 = CRAD[cb];
        if (r1 != r2) {
            if (sa > 0) return r1 < r2; // upper arcs: larger radius is higher
            else return r1 > r2;        // lower arcs: larger radius is lower
        }
        return a < b;
    }

    if (D1 > 0 && D2 > 0) {
        // At a tangency, compare second derivative: -s/r times common factor.
        int num1 = -sa;
        int num2 = -sb;
        int r1 = CRAD[ca], r2 = CRAD[cb];
        i64 lhs = (i64)num1 * r2;
        i64 rhs = (i64)num2 * r1;
        if (lhs != rhs) return lhs < rhs;
        return a < b;
    }

    // One is an endpoint and one is not; cannot happen for valid input tie.
    return a < b;
}

inline void rotateLeft(int x) {
    int y = tr[x];
    int b = tl[y];
    int p = tpar[x];

    tr[x] = b;
    if (b) tpar[b] = x;

    tpar[y] = p;
    if (p) {
        if (tl[p] == x) tl[p] = y;
        else tr[p] = y;
    } else {
        treapRoot = y;
    }

    tl[y] = x;
    tpar[x] = y;
}

inline void rotateRight(int x) {
    int y = tl[x];
    int b = tr[y];
    int p = tpar[x];

    tl[x] = b;
    if (b) tpar[b] = x;

    tpar[y] = p;
    if (p) {
        if (tl[p] == x) tl[p] = y;
        else tr[p] = y;
    } else {
        treapRoot = y;
    }

    tr[y] = x;
    tpar[x] = y;
}

inline void insertNode(int u) {
    tl[u] = tr[u] = tpar[u] = 0;

    if (!treapRoot) {
        treapRoot = u;
        return;
    }

    int p = treapRoot;
    while (true) {
        if (lessNode(u, p)) {
            if (tl[p]) {
                p = tl[p];
            } else {
                tl[p] = u;
                tpar[u] = p;
                break;
            }
        } else {
            if (tr[p]) {
                p = tr[p];
            } else {
                tr[p] = u;
                tpar[u] = p;
                break;
            }
        }
    }

    while (tpar[u] && priorityValue[u] < priorityValue[tpar[u]]) {
        int par = tpar[u];
        if (tl[par] == u) rotateRight(par);
        else rotateLeft(par);
    }
}

inline void eraseNode(int u) {
    while (tl[u] || tr[u]) {
        if (!tl[u]) {
            rotateLeft(u);
        } else if (!tr[u]) {
            rotateRight(u);
        } else if (priorityValue[tl[u]] < priorityValue[tr[u]]) {
            rotateRight(u);
        } else {
            rotateLeft(u);
        }
    }

    int p = tpar[u];
    if (!p) {
        treapRoot = 0;
    } else if (tl[p] == u) {
        tl[p] = 0;
    } else {
        tr[p] = 0;
    }
    tpar[u] = 0;
    tl[u] = tr[u] = 0;
}

inline int prevNode(int u) {
    if (tl[u]) {
        u = tl[u];
        while (tr[u]) u = tr[u];
        return u;
    }
    int p = tpar[u];
    while (p && tl[p] == u) {
        u = p;
        p = tpar[u];
    }
    return p;
}

inline int nextNode(int u) {
    if (tr[u]) {
        u = tr[u];
        while (tl[u]) u = tl[u];
        return u;
    }
    int p = tpar[u];
    while (p && tr[p] == u) {
        u = p;
        p = tpar[u];
    }
    return p;
}

// ---------- Indexed 4-ary heap ----------
struct MinHeap4 {
    vector<int> heap;
    vector<int> pos;
    const vector<double>* dist = nullptr;
    int sz = 0;

    void init(int n, const vector<double>& d) {
        heap.assign(n, 0);
        pos.assign(n, -1);
        dist = &d;
        sz = 0;
    }

    inline void siftUp(int idx) {
        int v = heap[idx];
        const auto& D = *dist;

        while (idx > 0) {
            int p = (idx - 1) >> 2;
            if (!(D[v] < D[heap[p]])) break;
            heap[idx] = heap[p];
            pos[heap[idx]] = idx;
            idx = p;
        }
        heap[idx] = v;
        pos[v] = idx;
    }

    inline void siftDown(int idx) {
        int v = heap[idx];
        const auto& D = *dist;
        int n = sz;

        while (true) {
            int first = (idx << 2) + 1;
            if (first >= n) break;

            int best = first;
            int lim = min(first + 4, n);
            for (int j = first + 1; j < lim; ++j) {
                if (D[heap[j]] < D[heap[best]]) best = j;
            }

            if (!(D[heap[best]] < D[v])) break;

            heap[idx] = heap[best];
            pos[heap[idx]] = idx;
            idx = best;
        }

        heap[idx] = v;
        pos[v] = idx;
    }

    inline void pushOrDecrease(int v) {
        if (pos[v] == -1) {
            heap[sz] = v;
            pos[v] = sz;
            ++sz;
            siftUp(sz - 1);
        } else if (pos[v] >= 0) {
            siftUp(pos[v]);
        }
    }

    inline int popMin() {
        int res = heap[0];
        --sz;
        if (sz > 0) {
            heap[0] = heap[sz];
            pos[heap[0]] = 0;
            siftDown(0);
        }
        pos[res] = -2; // settled
        return res;
    }
};

// ---------- Incidences ----------
struct Incidence {
    int circle;
    int dx;
    int dy;
};

int main() {
    FastScanner fs;

    if (!fs.readInt(N)) return 0;

    int Sx, Sy, Tx, Ty;
    fs.readInt(Sx);
    fs.readInt(Sy);
    fs.readInt(Tx);
    fs.readInt(Ty);

    CX.resize(N);
    CY.resize(N);
    CRAD.resize(N);
    CVAL.resize(N);

    for (int i = 0; i < N; ++i) {
        fs.readInt(CX[i]);
        fs.readInt(CY[i]);
        fs.readInt(CRAD[i]);
        fs.readInt(CVAL[i]);
    }

    parentCircle.assign(N, -1);

    // Treap storage: 2 nodes per circle.
    int totalNodes = 2 * N;
    tl.assign(totalNodes + 1, 0);
    tr.assign(totalNodes + 1, 0);
    tpar.assign(totalNodes + 1, 0);
    priorityValue.assign(totalNodes + 1, 0);

    // Random priorities.
    u64 seed = (u64)chrono::steady_clock::now().time_since_epoch().count();
    for (int i = 1; i <= totalNodes; ++i) {
        seed += 0x9e3779b97f4a7c15ULL;
        u64 z = seed;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        z ^= z >> 31;
        priorityValue[i] = (u32)z;
    }

    vector<int> orderL(N), orderR(N);
    iota(orderL.begin(), orderL.end(), 0);
    iota(orderR.begin(), orderR.end(), 0);

    // Left events: x, then y, then radius descending.
    sort(orderL.begin(), orderL.end(), [&](int a, int b) {
        i64 lx = (i64)CX[a] - CRAD[a];
        i64 lx2 = (i64)CX[b] - CRAD[b];
        if (lx != lx2) return lx < lx2;
        if (CY[a] != CY[b]) return CY[a] < CY[b];
        if (CRAD[a] != CRAD[b]) return CRAD[a] > CRAD[b];
        return a < b;
    });

    // Right events: x, then y, then radius ascending.
    sort(orderR.begin(), orderR.end(), [&](int a, int b) {
        i64 rx = (i64)CX[a] + CRAD[a];
        i64 rx2 = (i64)CX[b] + CRAD[b];
        if (rx != rx2) return rx < rx2;
        if (CY[a] != CY[b]) return CY[a] < CY[b];
        if (CRAD[a] != CRAD[b]) return CRAD[a] < CRAD[b];
        return a < b;
    });

    vector<u64> externalKeys;
    externalKeys.reserve((size_t)3 * N + 16);

    auto addExternalKey = [&](int i, int j) {
        if (i == j) return;
        if (i > j) swap(i, j);
        externalKeys.push_back(((u64)(u32)i << 32) | (u32)j);
    };

    auto isExternallyTangent = [&](int i, int j) -> bool {
        i64 dx = (i64)CX[i] - CX[j];
        i64 dy = (i64)CY[i] - CY[j];
        i64 sr = (i64)CRAD[i] + CRAD[j];
        i128 dist2 = (i128)dx * dx + (i128)dy * dy;
        return dist2 == (i128)sr * sr;
    };

    auto checkAdjacentExternal = [&](int leftNode, int rightNode) {
        if (!leftNode || !rightNode) return;
        // Need upper arc followed immediately by lower arc.
        if ((leftNode & 1) != 0) return; // leftNode must be upper (even)
        if ((rightNode & 1) == 0) return; // rightNode must be lower (odd)

        int ci = circleOfNode(leftNode);
        int cj = circleOfNode(rightNode);
        if (ci == cj) return;

        if (isExternallyTangent(ci, cj)) {
            addExternalKey(ci, cj);
        }
    };

    int pl = 0, pr = 0;
    const i64 INF_X = (i64)4e18;

    while (pl < N || pr < N) {
        i64 xl = (pl < N) ? ((i64)CX[orderL[pl]] - CRAD[orderL[pl]]) : INF_X;
        i64 xr = (pr < N) ? ((i64)CX[orderR[pr]] + CRAD[orderR[pr]]) : INF_X;

        sweepX = min(xl, xr);

        int pr2 = pr;
        while (pr2 < N && (i64)CX[orderR[pr2]] + CRAD[orderR[pr2]] == sweepX) {
            ++pr2;
        }

        int pl2 = pl;
        while (pl2 < N && (i64)CX[orderL[pl2]] - CRAD[orderL[pl2]] == sweepX) {
            ++pl2;
        }

        // Remove circles ending at sweepX. Children (smaller radius) first.
        for (int idx = pr; idx < pr2; ++idx) {
            int c = orderR[idx];
            int lo = 2 * c + 1;
            int up = 2 * c + 2;

            int p = prevNode(lo);
            int s = nextNode(up);

            eraseNode(lo);
            eraseNode(up);

            checkAdjacentExternal(p, s);
        }

        // Insert circles starting at sweepX. Parents (larger radius) first for equal y.
        for (int idx = pl; idx < pl2; ++idx) {
            int c = orderL[idx];
            int lo = 2 * c + 1;
            int up = 2 * c + 2;

            insertNode(lo);
            insertNode(up);

            int prevArc = prevNode(lo);
            if (!prevArc) {
                parentCircle[c] = -1;
            } else {
                int pc = circleOfNode(prevArc);
                if (signOfNode(prevArc) == -1) {
                    parentCircle[c] = pc;
                } else {
                    parentCircle[c] = parentCircle[pc];
                }
            }

            int nextArc = nextNode(up);

            checkAdjacentExternal(prevArc, lo);
            checkAdjacentExternal(up, nextArc);
        }

        // Vertical tangencies between a circle ending here and a circle starting here.
        // Ranges are sorted by y.
        int e = pr, s = pl;
        while (e < pr2 && s < pl2) {
            int ce = orderR[e];
            int cs = orderL[s];
            int ye = CY[ce];
            int ys = CY[cs];

            if (ye < ys) {
                while (e < pr2 && CY[orderR[e]] == ye) ++e;
            } else if (ye > ys) {
                while (s < pl2 && CY[orderL[s]] == ys) ++s;
            } else {
                // Any pair between the two groups is externally tangent at this point.
                addExternalKey(ce, cs);
                while (e < pr2 && CY[orderR[e]] == ye) ++e;
                while (s < pl2 && CY[orderL[s]] == ys) ++s;
            }
        }

        pl = pl2;
        pr = pr2;
    }

    // Sweep structures no longer needed.
    vector<int>().swap(tl);
    vector<int>().swap(tr);
    vector<int>().swap(tpar);
    vector<u32>().swap(priorityValue);
    vector<int>().swap(orderL);
    vector<int>().swap(orderR);

    // Deduplicate external tangencies.
    sort(externalKeys.begin(), externalKeys.end());
    externalKeys.erase(unique(externalKeys.begin(), externalKeys.end()), externalKeys.end());

    auto pointOnCircle = [&](int px, int py, int c) -> bool {
        i64 dx = (i64)px - CX[c];
        i64 dy = (i64)py - CY[c];
        i64 r = CRAD[c];
        return (i128)dx * dx + (i128)dy * dy == (i128)r * r;
    };

    auto internallyTangentToParent = [&](int c) -> bool {
        int p = parentCircle[c];
        if (p < 0) return false;
        i64 dx = (i64)CX[c] - CX[p];
        i64 dy = (i64)CY[c] - CY[p];
        i64 dr = (i64)CRAD[p] - CRAD[c];
        if (dr < 0) return false;
        return (i128)dx * dx + (i128)dy * dy == (i128)dr * dr;
    };

    // Count incidences to reserve exactly.
    size_t internalCount = 0;
    size_t sCount = 0, tCount = 0;

    for (int i = 0; i < N; ++i) {
        if (internallyTangentToParent(i)) ++internalCount;
        if (pointOnCircle(Sx, Sy, i)) ++sCount;
        if (pointOnCircle(Tx, Ty, i)) ++tCount;
    }

    size_t externalCount = externalKeys.size();
    size_t totalIncidences = 2 * (externalCount + internalCount) + sCount + tCount;

    vector<Incidence> inc;
    inc.reserve(totalIncidences);

    vector<pair<int, int>> zeroPairs;
    zeroPairs.reserve(externalCount + internalCount);

    vector<int> sInc, tInc;
    sInc.reserve(sCount);
    tInc.reserve(tCount);

    auto pushIncidence = [&](int c, i64 dx, i64 dy) -> int {
        int id = (int)inc.size();
        inc.push_back({c, (int)dx, (int)dy});
        return id;
    };

    // External contacts.
    for (u64 key : externalKeys) {
        int i = (int)(key >> 32);
        int j = (int)(key & 0xffffffffULL);

        i64 dx = (i64)CX[j] - CX[i];
        i64 dy = (i64)CY[j] - CY[i];

        int a = pushIncidence(i, dx, dy);
        int b = pushIncidence(j, -dx, -dy);
        zeroPairs.emplace_back(a, b);
    }

    // Internal parent contacts.
    for (int i = 0; i < N; ++i) {
        int p = parentCircle[i];
        if (p < 0 || !internallyTangentToParent(i)) continue;

        i64 dx = (i64)CX[i] - CX[p];
        i64 dy = (i64)CY[i] - CY[p];

        int a = pushIncidence(i, dx, dy);
        int b = pushIncidence(p, dx, dy);
        zeroPairs.emplace_back(a, b);
    }

    // S and T incidences.
    for (int i = 0; i < N; ++i) {
        if (pointOnCircle(Sx, Sy, i)) {
            int id = pushIncidence(i, (i64)Sx - CX[i], (i64)Sy - CY[i]);
            sInc.push_back(id);
        }
        if (pointOnCircle(Tx, Ty, i)) {
            int id = pushIncidence(i, (i64)Tx - CX[i], (i64)Ty - CY[i]);
            tInc.push_back(id);
        }
    }

    vector<u64>().swap(externalKeys);
    vector<int>().swap(parentCircle);

    int M = (int)inc.size();

    // Counting sort incidences by circle.
    vector<int> groupStart(N + 1, 0);
    for (const auto& e : inc) {
        ++groupStart[e.circle + 1];
    }
    for (int i = 0; i < N; ++i) {
        groupStart[i + 1] += groupStart[i];
    }

    vector<int> cursorGroup(N);
    for (int i = 0; i < N; ++i) cursorGroup[i] = groupStart[i];

    vector<int> perm(M);
    for (int old = 0; old < M; ++old) {
        int c = inc[old].circle;
        perm[cursorGroup[c]++] = old;
    }
    vector<int>().swap(cursorGroup);

    auto halfPlane = [](int dx, int dy) -> int {
        return (dy > 0 || (dy == 0 && dx > 0)) ? 0 : 1;
    };

    // Sort each circle's incidences by polar angle.
    for (int c = 0; c < N; ++c) {
        int l = groupStart[c];
        int r = groupStart[c + 1];
        if (r - l <= 1) continue;

        sort(perm.begin() + l, perm.begin() + r, [&](int oa, int ob) {
            const Incidence& A = inc[oa];
            const Incidence& B = inc[ob];

            int ha = halfPlane(A.dx, A.dy);
            int hb = halfPlane(B.dx, B.dy);
            if (ha != hb) return ha < hb;

            i128 cross = (i128)A.dx * B.dy - (i128)A.dy * B.dx;
            if (cross != 0) return cross > 0;

            return oa < ob;
        });
    }

    // Build vertex arrays for the sorted positions.
    vector<int> oldToNew(M);
    vector<int> vertexCircle(M);
    vector<double> weightNext(M, 0.0);

    const double PI = acos(-1.0);
    const double TWO_PI = 2.0 * PI;

    for (int c = 0; c < N; ++c) {
        int l = groupStart[c];
        int r = groupStart[c + 1];
        int k = r - l;
        if (k == 0) continue;

        for (int pos = l; pos < r; ++pos) {
            int old = perm[pos];
            oldToNew[old] = pos;
            vertexCircle[pos] = c;
        }

        if (k == 1) {
            weightNext[l] = 0.0;
            continue;
        }

        if (CVAL[c] == 0) {
            for (int pos = l; pos < r; ++pos) weightNext[pos] = 0.0;
            continue;
        }

        double scale = (double)CVAL[c] * (double)CRAD[c];

        for (int pos = l; pos < r; ++pos) {
            int nextPos = (pos + 1 < r) ? (pos + 1) : l;

            const Incidence& A = inc[perm[pos]];
            const Incidence& B = inc[perm[nextPos]];

            i128 cross = (i128)A.dx * B.dy - (i128)A.dy * B.dx;
            i128 dot = (i128)A.dx * B.dx + (i128)A.dy * B.dy;

            double angle;
            if (cross == 0) {
                angle = (dot >= 0) ? 0.0 : PI;
            } else {
                angle = atan2((double)cross, (double)dot);
                if (angle < 0.0) angle += TWO_PI;
            }

            weightNext[pos] = scale * angle;
        }
    }

    // Remap zero edges to sorted vertex IDs.
    for (auto& e : zeroPairs) {
        e.first = oldToNew[e.first];
        e.second = oldToNew[e.second];
    }
    for (int& x : sInc) x = oldToNew[x];
    for (int& x : tInc) x = oldToNew[x];

    vector<int>().swap(oldToNew);
    vector<int>().swap(perm);
    vector<Incidence>().swap(inc);

    // Super vertices for S and T.
    int superS = M;
    int superT = M + 1;
    int V = M + 2;

    // Build CSR for zero-cost transfer edges.
    vector<int> offset(V + 1, 0);

    auto countDegree = [&](int u, int v) {
        if (u == v) return;
        ++offset[u + 1];
        ++offset[v + 1];
    };

    for (auto [u, v] : zeroPairs) countDegree(u, v);
    for (int u : sInc) countDegree(u, superS);
    for (int u : tInc) countDegree(u, superT);

    for (int i = 1; i <= V; ++i) {
        offset[i] += offset[i - 1];
    }

    vector<int> zcur(V);
    for (int i = 0; i < V; ++i) zcur[i] = offset[i];

    vector<int> zeroTo(offset[V]);

    auto addZeroDir = [&](int u, int v) {
        if (u == v) return;
        zeroTo[zcur[u]++] = v;
    };

    auto addZeroUndirected = [&](int u, int v) {
        if (u == v) return;
        addZeroDir(u, v);
        addZeroDir(v, u);
    };

    for (auto [u, v] : zeroPairs) addZeroUndirected(u, v);
    for (int u : sInc) addZeroUndirected(u, superS);
    for (int u : tInc) addZeroUndirected(u, superT);

    vector<int>().swap(zcur);
    vector<pair<int, int>>().swap(zeroPairs);
    vector<int>().swap(sInc);
    vector<int>().swap(tInc);

    // Dijkstra.
    const double INF = numeric_limits<double>::infinity();
    vector<double> dist(V, INF);

    MinHeap4 heap;
    heap.init(V, dist);

    dist[superS] = 0.0;
    heap.pushOrDecrease(superS);

    auto relax = [&](int to, double nd) {
        if (heap.pos[to] == -2) return;
        if (nd < dist[to]) {
            dist[to] = nd;
            heap.pushOrDecrease(to);
        }
    };

    while (heap.sz > 0) {
        int v = heap.popMin();
        if (v == superT) break;

        double dv = dist[v];

        // Cycle edges on the circle containing this incidence vertex.
        if (v < M) {
            int c = vertexCircle[v];
            int l = groupStart[c];
            int r = groupStart[c + 1];

            if (r - l >= 2) {
                int nx = (v + 1 < r) ? (v + 1) : l;
                relax(nx, dv + weightNext[v]);

                int pv = (v > l) ? (v - 1) : (r - 1);
                relax(pv, dv + weightNext[pv]);
            }
        }

        // Zero-cost transfers.
        for (int ei = offset[v]; ei < offset[v + 1]; ++ei) {
            int to = zeroTo[ei];
            relax(to, dv);
        }
    }

    double answer = dist[superT];

    if (!isfinite(answer)) {
        printf("-1\n");
    } else {
        printf("%.17g\n", answer);
    }

    return 0;
}
