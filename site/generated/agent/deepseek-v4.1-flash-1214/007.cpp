#include <bits/stdc++.h>
using namespace std;
using i128 = __int128_t;

/* ---------- fast input ---------- */
static char inbuf[1 << 20];
static size_t inlen = 0, inpos = 0;
static inline int gc() {
    if (inpos == inlen) {
        inlen = fread(inbuf, 1, sizeof(inbuf), stdin);
        inpos = 0;
        if (inlen == 0) return EOF;
    }
    return inbuf[inpos++];
}
static inline long long readLong() {
    int c = gc();
    while (c != '-' && (c < '0' || c > '9')) { if (c == EOF) return 0; c = gc(); }
    bool neg = false;
    if (c == '-') { neg = true; c = gc(); }
    long long x = 0;
    while (c >= '0' && c <= '9') { x = x * 10 + (c - '0'); c = gc(); }
    return neg ? -x : x;
}

/* ---------- geometry helpers ---------- */
static int* gX; static int* gY; static int* gR;
static long long CURX;

static inline int sgnll(long long v) { return (v > 0) - (v < 0); }

// sign of D + s*sqrt(A), A > 0, s in {-1,+1}
static inline int signLinear(long long D, int s, long long A) {
    if (s == 1) {
        if (D >= 0) return 1;
        i128 D2 = (i128)D * D;
        if ((i128)A > D2) return 1;
        if ((i128)A < D2) return -1;
        return 0;
    } else {
        if (D <= 0) return -1;
        i128 D2 = (i128)D * D;
        if ((i128)A > D2) return -1;
        if ((i128)A < D2) return 1;
        return 0;
    }
}

// sign of D + s1*sqrt(A1) + s2*sqrt(A2), A1,A2 >= 0
static inline int sign3(long long D, int s1, long long A1, int s2, long long A2) {
    if (A1 == 0) {
        if (A2 == 0) return sgnll(D);
        return signLinear(D, s2, A2);
    }
    if (A2 == 0) return signLinear(D, s1, A1);
    // both positive
    int signR;
    if (s1 == s2) signR = s1;
    else {
        if (A1 == A2) return sgnll(D);
        signR = (A1 > A2) ? s1 : s2;
    }
    if (D == 0) return signR;
    int signD = (D > 0) ? 1 : -1;
    if (signD == signR) return signD;
    i128 P = (i128)A1 * A2;
    i128 D2 = (i128)D * D;
    int cmp;
    if (s1 == s2) {
        i128 K = D2 - (i128)A1 - A2;
        if (K < 0) cmp = 1;
        else {
            i128 lhs = 4 * P, rhs = K * K;
            cmp = (lhs > rhs) - (lhs < rhs);
        }
    } else {
        i128 K = (i128)A1 + A2 - D2;
        if (K <= 0) cmp = -1;
        else {
            i128 lhs = K * K, rhs = 4 * P;
            cmp = (lhs > rhs) - (lhs < rhs);
        }
    }
    if (cmp > 0) return signR;
    if (cmp < 0) return signD;
    return 0;
}

// sign of p*sqrt(A1) + q*sqrt(A2), A1,A2 > 0
static inline int signScaled(long long p, long long A1, long long q, long long A2) {
    if (p == 0) { if (q == 0) return 0; return q > 0 ? 1 : -1; }
    if (q == 0) return p > 0 ? 1 : -1;
    int sp = p > 0 ? 1 : -1, sq = q > 0 ? 1 : -1;
    if (sp == sq) return sp;
    i128 lhs = (i128)p * p * A1;
    i128 rhs = (i128)q * q * A2;
    if (lhs > rhs) return sp;
    if (lhs < rhs) return sq;
    return 0;
}

struct Arc { int c; int s; }; // s = +1 upper, -1 lower

struct ArcCmp {
    bool operator()(const Arc& a, const Arc& b) const {
        int ca = a.c, cb = b.c;
        if (ca == cb) return a.s < b.s;
        long long dxa = CURX - gX[ca];
        long long Aa = 1LL * gR[ca] * gR[ca] - dxa * dxa;
        long long dxb = CURX - gX[cb];
        long long Ab = 1LL * gR[cb] * gR[cb] - dxb * dxb;
        long long D = (long long)gY[ca] - (long long)gY[cb];
        if (D > 200000000LL) return false;
        if (D < -200000000LL) return true;
        int cs = sign3(D, a.s, Aa, -b.s, Ab);
        if (cs != 0) return cs < 0;
        // constant term equal
        int s1 = (Aa == 0) ? a.s : 0;
        int s2 = (Ab == 0) ? b.s : 0;
        if (s1 != 0 || s2 != 0) {
            if (s1 != 0 && s2 != 0) {
                long long B1 = 2LL * gR[ca], B2 = 2LL * gR[cb];
                int c = sign3(0, s1, B1, -s2, B2);
                if (c != 0) return c < 0;
            } else if (s1 != 0) {
                return s1 < 0;
            } else {
                return s2 > 0;
            }
        }
        // both Aa,Ab > 0 (should not normally be reached)
        long long p = (long long)b.s * dxb;
        long long q = -(long long)a.s * dxa;
        int c2 = signScaled(p, Aa, q, Ab);
        if (c2 != 0) return c2 < 0;
        // second order fallback
        long double sqA = sqrtl((long double)Aa);
        long double sqB = sqrtl((long double)Ab);
        long double betaA = (long double)a.s * (-0.5L * (1.0L / sqA + (long double)dxa * dxa / ((long double)Aa * sqA)));
        long double betaB = (long double)b.s * (-0.5L * (1.0L / sqB + (long double)dxb * dxb / ((long double)Ab * sqB)));
        if (betaA != betaB) return betaA < betaB;
        if (ca != cb) return ca < cb;
        return a.s < b.s;
    }
};

int main() {
    int n = (int)readLong();
    long long Sx = readLong(), Sy = readLong(), Tx = readLong(), Ty = readLong();
    static vector<int> xv(n), yv(n), rv(n), vv(n);
    for (int i = 0; i < n; ++i) {
        xv[i] = (int)readLong();
        yv[i] = (int)readLong();
        rv[i] = (int)readLong();
        vv[i] = (int)readLong();
    }
    gX = xv.data(); gY = yv.data(); gR = rv.data();

    vector<uint64_t> pairsVec;
    pairsVec.reserve((size_t)4 * n + 16);

    auto recordPair = [&](int a, int b) {
        if (a == b) return;
        if (a > b) swap(a, b);
        pairsVec.push_back(((uint64_t)(uint32_t)a << 32) | (uint32_t)b);
    };

    auto checkPair = [&](int a, int b) {
        if (a == b) return;
        long long dx = (long long)gX[a] - gX[b];
        long long dy = (long long)gY[a] - gY[b];
        i128 d2 = (i128)dx * dx + (i128)dy * dy;
        long long rs = (long long)gR[a] + gR[b];
        long long rd = llabs((long long)gR[a] - gR[b]);
        if (d2 == (i128)rs * rs || d2 == (i128)rd * rd) {
            recordPair(a, b);
        }
    };

    /* ---------- sweep ---------- */
    vector<int> parent(n, -1);
    vector<int> ordL(n), ordR(n);
    for (int i = 0; i < n; ++i) { ordL[i] = i; ordR[i] = i; }
    sort(ordL.begin(), ordL.end(), [&](int a, int b) {
        long long la = (long long)gX[a] - gR[a];
        long long lb = (long long)gX[b] - gR[b];
        return la < lb;
    });
    sort(ordR.begin(), ordR.end(), [&](int a, int b) {
        long long ra = (long long)gX[a] + gR[a];
        long long rb = (long long)gX[b] + gR[b];
        return ra < rb;
    });

    {
        set<Arc, ArcCmp> active;
        vector<set<Arc, ArcCmp>::iterator> itU(n), itL(n);

        auto insertCircle = [&](int c) {
            auto ru = active.insert(Arc{c, +1});
            itU[c] = ru.first;
            {
                auto it = ru.first;
                if (it != active.begin()) {
                    auto pv = prev(it);
                    if (pv->c != c) checkPair(pv->c, c);
                }
                auto nx = next(it);
                if (nx != active.end() && nx->c != c) checkPair(nx->c, c);
            }
            auto rl = active.insert(Arc{c, -1});
            itL[c] = rl.first;
            {
                auto it = rl.first;
                if (it != active.begin()) {
                    auto pv = prev(it);
                    if (pv->c != c) checkPair(pv->c, c);
                }
                auto nx = next(it);
                if (nx != active.end() && nx->c != c) checkPair(nx->c, c);
            }
            auto itAfter = next(itU[c]);
            if (itAfter == active.end()) parent[c] = -1;
            else {
                Arc na = *itAfter;
                if (na.s == +1) parent[c] = na.c;
                else parent[c] = parent[na.c];
            }
        };

        auto eraseArc = [&](set<Arc, ArcCmp>::iterator it) {
            auto nx = next(it);
            bool hasNx = (nx != active.end());
            bool hasPv = (it != active.begin());
            set<Arc, ArcCmp>::iterator pv;
            if (hasPv) pv = prev(it);
            active.erase(it);
            if (hasPv && hasNx) {
                if (pv->c != nx->c) checkPair(pv->c, nx->c);
            }
        };

        auto eraseCircle = [&](int c) {
            eraseArc(itU[c]);
            eraseArc(itL[c]);
        };

        int pL = 0, pR = 0;
        const long long BIG = LLONG_MAX;
        while (pL < n || pR < n) {
            long long xL = (pL < n) ? ((long long)gX[ordL[pL]] - gR[ordL[pL]]) : BIG;
            long long xR = (pR < n) ? ((long long)gX[ordR[pR]] + gR[ordR[pR]]) : BIG;
            long long X = min(xL, xR);
            int qL = pL;
            while (qL < n && (long long)gX[ordL[qL]] - gR[ordL[qL]] == X) ++qL;
            int qR = pR;
            while (qR < n && (long long)gX[ordR[qR]] + gR[ordR[qR]] == X) ++qR;
            CURX = X;

            if (qR > pR) {
                sort(ordR.begin() + pR, ordR.begin() + qR, [&](int a, int b) {
                    if (gY[a] != gY[b]) return gY[a] < gY[b];
                    return a < b;
                });
            }
            if (qL > pL) {
                sort(ordL.begin() + pL, ordL.begin() + qL, [&](int a, int b) {
                    if (gY[a] != gY[b]) return gY[a] < gY[b];
                    if (gR[a] != gR[b]) return gR[a] > gR[b];
                    return a < b;
                });
            }
            // endpoint matching (external tangency with vertical tangent line)
            {
                int i = pR, j = pL;
                while (i < qR && j < qL) {
                    int yi = gY[ordR[i]], yj = gY[ordL[j]];
                    if (yi < yj) {
                        int i2 = i;
                        while (i2 < qR && gY[ordR[i2]] == yi) ++i2;
                        i = i2;
                    } else if (yi > yj) {
                        int j2 = j;
                        while (j2 < qL && gY[ordL[j2]] == yj) ++j2;
                        j = j2;
                    } else {
                        int i2 = i;
                        while (i2 < qR && gY[ordR[i2]] == yi) ++i2;
                        int j2 = j;
                        while (j2 < qL && gY[ordL[j2]] == yj) ++j2;
                        int e0 = ordR[i];
                        for (int k = j; k < j2; ++k) recordPair(e0, ordL[k]);
                        i = i2;
                        j = j2;
                    }
                }
            }
            // deletions
            for (int k = pR; k < qR; ++k) eraseCircle(ordR[k]);
            // insertions
            for (int k = pL; k < qL; ++k) insertCircle(ordL[k]);

            pL = qL;
            pR = qR;
        }
    }
    // add parent-child internal tangency pairs
    for (int i = 0; i < n; ++i) {
        int p = parent[i];
        if (p < 0) continue;
        long long dx = (long long)gX[i] - gX[p];
        long long dy = (long long)gY[i] - gY[p];
        i128 d2 = (i128)dx * dx + (i128)dy * dy;
        long long rd = (long long)gR[p] - gR[i];
        if (rd > 0 && d2 == (i128)rd * rd) recordPair(i, p);
    }

    sort(pairsVec.begin(), pairsVec.end());
    pairsVec.erase(unique(pairsVec.begin(), pairsVec.end()), pairsVec.end());
    size_t P = pairsVec.size();

    /* ---------- find circles containing S and T ---------- */
    vector<int> sCircles, tCircles;
    {
        for (int i = 0; i < n; ++i) {
            long long dx = Sx - gX[i], dy = Sy - gY[i];
            i128 d2 = (i128)dx * dx + (i128)dy * dy;
            if (d2 == (i128)gR[i] * gR[i]) sCircles.push_back(i);
            long long ex = Tx - gX[i], ey = Ty - gY[i];
            i128 e2 = (i128)ex * ex + (i128)ey * ey;
            if (e2 == (i128)gR[i] * gR[i]) tCircles.push_back(i);
        }
    }
    size_t SC = sCircles.size(), TC = tCircles.size();
    size_t V = P + SC + TC;

    /* ---------- build slots ---------- */
    vector<int> cnt(n, 0);
    for (size_t p = 0; p < P; ++p) {
        int a = (int)(pairsVec[p] >> 32), b = (int)(pairsVec[p] & 0xffffffffu);
        cnt[a]++; cnt[b]++;
    }
    for (int c : sCircles) cnt[c]++;
    for (int c : tCircles) cnt[c]++;
    vector<int> start(n + 1, 0);
    for (int i = 0; i < n; ++i) start[i + 1] = start[i] + cnt[i];
    size_t M = (size_t)start[n];

    vector<int> slotNode(M);
    vector<int> dirX(M), dirY(M);
    {
        vector<int> cur(start.begin(), start.begin() + n);
        for (size_t p = 0; p < P; ++p) {
            int a = (int)(pairsVec[p] >> 32), b = (int)(pairsVec[p] & 0xffffffffu);
            long long dx = (long long)gX[b] - gX[a];
            long long dy = (long long)gY[b] - gY[a];
            i128 d2 = (i128)dx * dx + (i128)dy * dy;
            long long rs = (long long)gR[a] + gR[b];
            long long dax, day, dbx, dby;
            if (d2 == (i128)rs * rs) {
                dax = dx; day = dy;
                dbx = -dx; dby = -dy;
            } else {
                if (gR[a] > gR[b]) { dax = dx; day = dy; }
                else { dax = -dx; day = -dy; }
                dbx = dax; dby = day;
            }
            int ia = cur[a]++; slotNode[ia] = (int)p; dirX[ia] = (int)dax; dirY[ia] = (int)day;
            int ib = cur[b]++; slotNode[ib] = (int)p; dirX[ib] = (int)dbx; dirY[ib] = (int)dby;
        }
        for (size_t k = 0; k < SC; ++k) {
            int c = sCircles[k];
            int idx = cur[c]++; slotNode[idx] = (int)(P + k);
            dirX[idx] = (int)(Sx - gX[c]); dirY[idx] = (int)(Sy - gY[c]);
        }
        for (size_t k = 0; k < TC; ++k) {
            int c = tCircles[k];
            int idx = cur[c]++; slotNode[idx] = (int)(P + SC + k);
            dirX[idx] = (int)(Tx - gX[c]); dirY[idx] = (int)(Ty - gY[c]);
        }
    }
    // free pairs
    vector<uint64_t>().swap(pairsVec);

    // sort slots per circle by exact angle
    {
        struct Tmp { int node; int dx; int dy; };
        vector<Tmp> tmp;
        auto half = [](int dx, int dy) -> int {
            return (dy > 0 || (dy == 0 && dx > 0)) ? 0 : 1;
        };
        for (int i = 0; i < n; ++i) {
            int st = start[i], en = start[i + 1];
            int c = en - st;
            if (c <= 1) continue;
            tmp.resize(c);
            for (int k = 0; k < c; ++k) {
                int j = st + k;
                tmp[k] = Tmp{slotNode[j], dirX[j], dirY[j]};
            }
            sort(tmp.begin(), tmp.end(), [&](const Tmp& A, const Tmp& B) {
                int ha = half(A.dx, A.dy), hb = half(B.dx, B.dy);
                if (ha != hb) return ha < hb;
                long long cr = (long long)A.dx * B.dy - (long long)A.dy * B.dx;
                if (cr != 0) return cr > 0;
                return A.node < B.node;
            });
            for (int k = 0; k < c; ++k) {
                int j = st + k;
                slotNode[j] = tmp[k].node;
                dirX[j] = tmp[k].dx;
                dirY[j] = tmp[k].dy;
            }
        }
    }

    // node -> slot(s)
    vector<int> memSlot(2 * V, -1);
    for (size_t j = 0; j < M; ++j) {
        int u = slotNode[j];
        if (memSlot[2 * u] == -1) memSlot[2 * u] = (int)j;
        else memSlot[2 * u + 1] = (int)j;
    }

    // compute weights and slotCircle
    vector<int> slotCircle(M);
    vector<double> slotW(M);
    {
        const long double PI = acosl(-1.0L);
        const long double TWOPI = 2.0L * PI;
        for (int i = 0; i < n; ++i) {
            int st = start[i], en = start[i + 1];
            if (en <= st) continue;
            long double factor = (long double)vv[i] * (long double)gR[i];
            for (int j = st; j < en; ++j) {
                slotCircle[j] = i;
                int j2 = (j + 1 < en) ? (j + 1) : st;
                long long ax = dirX[j], ay = dirY[j];
                long long bx = dirX[j2], by = dirY[j2];
                i128 cross = (i128)ax * by - (i128)ay * bx;
                i128 dot = (i128)ax * bx + (i128)ay * by;
                long double delta = atan2l((long double)cross, (long double)dot);
                if (delta < 0) delta += TWOPI;
                slotW[j] = (double)(factor * delta);
            }
        }
    }
    // free direction arrays
    vector<int>().swap(dirX);
    vector<int>().swap(dirY);
    vector<int>().swap(cnt);

    /* ---------- Dijkstra ---------- */
    const double INF = numeric_limits<double>::infinity();
    vector<double> dist(V, INF);
    vector<int> heap;
    heap.reserve(V);
    vector<int> pos(V, -1);

    auto siftUp = [&](int p) {
        int u = heap[p];
        double du = dist[u];
        while (p > 0) {
            int par = (p - 1) >> 2;
            int pu = heap[par];
            if (dist[pu] <= du) break;
            heap[p] = pu; pos[pu] = p;
            p = par;
        }
        heap[p] = u; pos[u] = p;
    };
    auto siftDown = [&](int p) {
        int nsz = (int)heap.size();
        int u = heap[p];
        double du = dist[u];
        while (true) {
            int c = (p << 2) + 1;
            if (c >= nsz) break;
            int best = c;
            double bd = dist[heap[c]];
            int lim = min(c + 4, nsz);
            for (int k = c + 1; k < lim; ++k) {
                double dk = dist[heap[k]];
                if (dk < bd) { bd = dk; best = k; }
            }
            if (bd >= du) break;
            int v = heap[best];
            heap[p] = v; pos[v] = p;
            p = best;
        }
        heap[p] = u; pos[u] = p;
    };
    auto pushOrDecrease = [&](int u) {
        int p = pos[u];
        if (p == -2) return;
        if (p == -1) {
            p = (int)heap.size();
            heap.push_back(u);
            pos[u] = p;
        }
        siftUp(p);
    };
    auto popMin = [&]() -> int {
        int r = heap[0];
        int last = heap.back();
        heap.pop_back();
        pos[r] = -2;
        if (!heap.empty()) {
            heap[0] = last;
            pos[last] = 0;
            siftDown(0);
        }
        return r;
    };

    for (size_t k = 0; k < SC; ++k) {
        int u = (int)(P + k);
        if (dist[u] != 0.0) {
            dist[u] = 0.0;
            pushOrDecrease(u);
        } else {
            pushOrDecrease(u);
        }
    }

    double answer = INF;
    size_t targetBegin = P + SC;
    while (!heap.empty()) {
        int u = popMin();
        double du = dist[u];
        if ((size_t)u >= targetBegin) {
            answer = du;
            break;
        }
        int s0 = memSlot[2 * u];
        int s1 = memSlot[2 * u + 1];
        for (int k = 0; k < 2; ++k) {
            int s = (k == 0) ? s0 : s1;
            if (s < 0) continue;
            int c = slotCircle[s];
            int st = start[c], en = start[c + 1];
            if (en - st < 2) continue;
            int jn = (s + 1 < en) ? (s + 1) : st;
            {
                int vn = slotNode[jn];
                double nd = du + slotW[s];
                if (nd < dist[vn]) {
                    dist[vn] = nd;
                    pushOrDecrease(vn);
                }
            }
            int jp = (s > st) ? (s - 1) : (en - 1);
            {
                int vp = slotNode[jp];
                double nd = du + slotW[jp];
                if (nd < dist[vp]) {
                    dist[vp] = nd;
                    pushOrDecrease(vp);
                }
            }
        }
    }

    if (isinf(answer)) {
        printf("-1\n");
    } else {
        printf("%.17g\n", answer);
    }
    return 0;
}
