#include <bits/stdc++.h>
using namespace std;

static int n;
static int V;
static vector<int> R0; // R0[i] = reply to query (i, 0), i >= 1

static inline int ask(int i, int j) {
    printf("? %d %d\n", i, j);
    fflush(stdout);
    int x;
    if (scanf("%d", &x) != 1) exit(0);
    return x;
}

int main() {
    if (scanf("%d", &n) != 1) return 0;
    if (n == 1) {
        printf("!\n1\n0\n");
        fflush(stdout);
        return 0;
    }
    if (n == 2) {
        // All 2 permutations of length 2 are indistinguishable (class size 2).
        printf("!\n2\n0 1\n");
        fflush(stdout);
        return 0;
    }
    V = 1;
    while (V < n) V <<= 1;
    int m = 1;
    {
        int t = n;
        while ((t & 1) == 0) { t >>= 1; m <<= 1; }
    }

    // ---- Base queries: n-1 queries in column 0 ----
    R0.assign(n, 0);
    for (int i = 1; i < n; i++) R0[i] = ask(i, 0);

    // ---- Determine all possible shifts t (claim: b_0 = t) ----
    vector<int> Tt;
    Tt.reserve(n);
    for (int t = 0; t < n; t++) {
        bool ok = true;
        for (int i = 1; i < n; i++) {
            if ((R0[i] ^ t) >= n) { ok = false; break; }
        }
        if (ok) Tt.push_back(t);
    }

    // ---- Build candidate permutations: q_i = A_i ^ t (i>=1), q_0 = missing value ----
    vector<int> candT, candQ0;
    {
        vector<int> mark(n, 0);
        int stamp = 0;
        for (int t : Tt) {
            ++stamp;
            for (int i = 1; i < n; i++) mark[R0[i] ^ t] = stamp;
            int miss = -1;
            for (int v = 0; v < n; v++) if (mark[v] != stamp) { miss = v; break; }
            if (miss < 0) continue;
            int qt = (t == 0) ? miss : (R0[t] ^ t);
            if (qt == 0) { candT.push_back(t); candQ0.push_back(miss); }
        }
    }

    // ---- Group candidates into equivalence classes ----
    vector<int> tc;   // representative shift t of each class
    vector<int> q0c;  // q_c[0] for each class
    int classCount = 1;
    if (m == 1) {
        // n odd: H = {0}, so every candidate is its own class and the count is 1
        for (size_t k = 0; k < candT.size(); k++) {
            tc.push_back(candT[k]);
            q0c.push_back(candQ0[k]);
        }
        classCount = 1;
    } else {
        // Recover A_0 = p_0 ^ b_0 from any valid shift in Tt
        int A0;
        {
            int t0 = Tt[0];
            vector<int> mark(n, 0);
            for (int i = 1; i < n; i++) mark[R0[i] ^ t0] = 1;
            int miss = -1;
            for (int v = 0; v < n; v++) if (!mark[v]) { miss = v; break; }
            A0 = miss ^ t0;
        }
        vector<int> A(n);
        A[0] = A0;
        for (int i = 1; i < n; i++) A[i] = R0[i];
        // Stabilizer subgroup of H (also equals the answer count)
        vector<int> Stab;
        Stab.reserve(m);
        for (int e = 0; e < m; e++) {
            bool ok = true;
            for (int i = 0; i < n; i++) {
                if (A[i ^ e] != (A[i] ^ e)) { ok = false; break; }
            }
            if (ok) Stab.push_back(e);
        }
        classCount = (int)Stab.size();
        vector<int> q0map(n, 0);
        for (size_t k = 0; k < candT.size(); k++) q0map[candT[k]] = candQ0[k];
        vector<int> classOf(n, -1);
        for (int t : candT) {
            int rep = t;
            for (int e : Stab) { int v = t ^ e; if (v < rep) rep = v; }
            if (classOf[rep] == -1) {
                classOf[rep] = (int)tc.size();
                tc.push_back(rep);
                q0c.push_back(q0map[rep]);
            }
        }
    }
    int r = (int)tc.size();

    // ---- Build inverse permutation of every class representative ----
    vector<uint16_t> invs((size_t)r * n);
    {
        vector<int> q(n);
        for (int c = 0; c < r; c++) {
            for (int i = 1; i < n; i++) q[i] = R0[i] ^ tc[c];
            q[0] = q0c[c];
            uint16_t* inv = &invs[(size_t)c * n];
            for (int i = 0; i < n; i++) inv[q[i]] = (uint16_t)i;
        }
    }

    // ---- Priority order of classes (simplicity heuristic for ties) ----
    vector<int> order(r);
    {
        iota(order.begin(), order.end(), 0);
        vector<int> fp(r, 0);
        for (int c = 0; c < r; c++) {
            int cnt = 0;
            if (q0c[c] == 0) cnt++;
            for (int i = 1; i < n; i++) if ((R0[i] ^ tc[c]) == i) cnt++;
            fp[c] = cnt;
        }
        stable_sort(order.begin(), order.end(), [&](int a, int b) {
            if (fp[a] != fp[b]) return fp[a] > fp[b];
            return tc[a] < tc[b];
        });
    }

    const int base1 = R0[1];
    auto val = [&](int j, int c) -> int {
        return base1 ^ tc[c] ^ (int)invs[(size_t)c * n + j];
    };

    int answerClass = 0;
    if (r > 1) {
        // ---- Pass 1: inspect each column's partition of all classes ----
        vector<int> maxb(n, 0);
        vector<long long> sumsq(n, 0);
        int minMax = r + 1;
        {
            vector<int> cntv(V, 0);
            vector<int> touched;
            touched.reserve(r);
            for (int j = 0; j < n; j++) {
                touched.clear();
                for (int c = 0; c < r; c++) {
                    int v = base1 ^ tc[c] ^ (int)invs[(size_t)c * n + j];
                    if (cntv[v] == 0) touched.push_back(v);
                    cntv[v]++;
                }
                int mx = 0;
                long long ss = 0;
                for (int v : touched) {
                    int s = cntv[v];
                    cntv[v] = 0;
                    if (s > mx) mx = s;
                    ss += (long long)s * s;
                }
                maxb[j] = mx;
                sumsq[j] = ss;
                if (mx < minMax) minMax = mx;
            }
        }

        if (minMax >= r - 1) {
            // ---- Peel regime: every useful column separates a single class ----
            // Order classes by priority and test them one at a time; the last
            // (non-isolatable) class is deduced without a query.
            vector<int> isoCol(r, -1);
            for (int j = 0; j < n; j++) {
                if (maxb[j] != r - 1) continue;
                int v0 = val(j, 0);
                int k = 0, other = -1;
                for (int c = 0; c < r; c++) {
                    int v = val(j, c);
                    if (v == v0) k++;
                    else if (other < 0) other = c;
                }
                int iso = (k == 1) ? 0 : other;
                if (iso >= 0 && isoCol[iso] < 0) isoCol[iso] = j;
            }
            vector<char> alive(r, 1);
            int aliveCnt = r;
            int ans = -1;
            for (int idx = 0; idx < r; idx++) {
                if (aliveCnt <= 1) break;
                int c = order[idx];
                if (!alive[c]) continue;
                int j = isoCol[c];
                if (j < 0) continue;
                int obs = ask(1, j);
                if (val(j, c) == obs) { ans = c; break; }
                alive[c] = 0;
                aliveCnt--;
            }
            if (ans < 0) {
                for (int c = 0; c < r; c++) if (alive[c]) { ans = c; break; }
            }
            answerClass = ans;
        } else if ((long long)n * r * (long long)r <= 50000000LL) {
            // ---- Light regime: recompute all partitions each step (small r) ----
            vector<char> alive(r, 1);
            int aliveCnt = r;
            int topPtr = 0;
            vector<int> cntv(V, 0);
            vector<int> touched;
            touched.reserve(r);
            while (aliveCnt > 1) {
                while (!alive[order[topPtr]]) topPtr++;
                int ctop = order[topPtr];
                int baseTop = base1 ^ tc[ctop];
                const uint16_t* invTop = &invs[(size_t)ctop * n];
                int bestJ = -1, bestMax = INT_MAX, bestTie = INT_MAX;
                long long bestSS = LLONG_MAX;
                for (int j = 0; j < n; j++) {
                    touched.clear();
                    for (int c = 0; c < r; c++) {
                        if (!alive[c]) continue;
                        int v = base1 ^ tc[c] ^ (int)invs[(size_t)c * n + j];
                        if (cntv[v] == 0) touched.push_back(v);
                        cntv[v]++;
                    }
                    int mx = 0;
                    long long ss = 0;
                    for (int v : touched) {
                        int s = cntv[v];
                        if (s > mx) mx = s;
                        ss += (long long)s * s;
                    }
                    int tie = cntv[baseTop ^ (int)invTop[j]];
                    for (int v : touched) cntv[v] = 0;
                    if (mx < bestMax || (mx == bestMax && (ss < bestSS || (ss == bestSS && tie < bestTie)))) {
                        bestMax = mx; bestSS = ss; bestTie = tie; bestJ = j;
                    }
                }
                int obs = ask(1, bestJ);
                for (int c = 0; c < r; c++) {
                    if (!alive[c]) continue;
                    if (val(bestJ, c) != obs) { alive[c] = 0; aliveCnt--; }
                }
            }
            for (int c = 0; c < r; c++) if (alive[c]) { answerClass = c; break; }
        } else {
            // ---- Dense regime: incremental greedy with dense counters ----
            vector<uint16_t> cnt((size_t)n * V, 0);
            vector<uint16_t> hist((size_t)n * (r + 1), 0);
            vector<int> mb(n, 0);
            vector<long long> ss(n, 0);
            for (int j = 0; j < n; j++) {
                uint16_t* row = &cnt[(size_t)j * V];
                long long s = 0;
                for (int c = 0; c < r; c++) {
                    int v = base1 ^ tc[c] ^ (int)invs[(size_t)c * n + j];
                    int old = row[v];
                    row[v] = (uint16_t)(old + 1);
                    s += 2 * (long long)old + 1;
                }
                ss[j] = s;
                uint16_t* hj = &hist[(size_t)j * (r + 1)];
                int mx = 0;
                for (int v = 0; v < V; v++) if (row[v]) { int t2 = row[v]; hj[t2]++; if (t2 > mx) mx = t2; }
                mb[j] = mx;
            }
            vector<char> alive(r, 1);
            int aliveCnt = r;
            int topPtr = 0;
            while (aliveCnt > 1) {
                while (!alive[order[topPtr]]) topPtr++;
                int ctop = order[topPtr];
                int baseTop = base1 ^ tc[ctop];
                const uint16_t* invTop = &invs[(size_t)ctop * n];
                int bestJ = -1, bestMax = INT_MAX, bestTie = INT_MAX;
                long long bestSS = LLONG_MAX;
                for (int j = 0; j < n; j++) {
                    int mx = mb[j];
                    if (mx > bestMax) continue;
                    long long s = ss[j];
                    int tie = cnt[(size_t)j * V + (baseTop ^ (int)invTop[j])];
                    if (mx < bestMax || (mx == bestMax && (s < bestSS || (s == bestSS && tie < bestTie)))) {
                        bestMax = mx; bestSS = s; bestTie = tie; bestJ = j;
                    }
                }
                int obs = ask(1, bestJ);
                for (int c = 0; c < r; c++) {
                    if (!alive[c]) continue;
                    if (val(bestJ, c) != obs) {
                        alive[c] = 0;
                        aliveCnt--;
                        const uint16_t* invC = &invs[(size_t)c * n];
                        for (int j2 = 0; j2 < n; j2++) {
                            int v2 = base1 ^ tc[c] ^ (int)invC[j2];
                            size_t idx = (size_t)j2 * V + v2;
                            int old = cnt[idx];
                            cnt[idx] = (uint16_t)(old - 1);
                            ss[j2] += 1 - 2 * (long long)old;
                            uint16_t* hj2 = &hist[(size_t)j2 * (r + 1)];
                            hj2[old]--;
                            if (old > 1) hj2[old - 1]++;
                            if (old == mb[j2] && hj2[old] == 0) {
                                int nm = old - 1;
                                while (nm > 0 && hj2[nm] == 0) nm--;
                                mb[j2] = nm;
                            }
                        }
                    }
                }
            }
            for (int c = 0; c < r; c++) if (alive[c]) { answerClass = c; break; }
        }
    }

    // ---- Output ----
    int c = answerClass;
    printf("!\n%d\n", classCount);
    {
        string out;
        out.reserve((size_t)n * 6);
        char buf[16];
        for (int i = 0; i < n; i++) {
            int v = (i == 0) ? q0c[c] : (R0[i] ^ tc[c]);
            int len = snprintf(buf, sizeof(buf), "%d", v);
            out.append(buf, len);
            out.push_back(i + 1 == n ? '\n' : ' ');
        }
        fwrite(out.data(), 1, out.size(), stdout);
    }
    fflush(stdout);
    return 0;
}
