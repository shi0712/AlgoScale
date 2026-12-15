#include <bits/stdc++.h>
using namespace std;
using i128 = __int128_t;

/* ---------- exact rational arithmetic (small systems only) ---------- */
struct Fr {
    i128 n, d; // d > 0
    Fr(long long x = 0) : n((i128)x), d(1) {}
    Fr(i128 nn, i128 dd) {
        if (dd < 0) { nn = -nn; dd = -dd; }
        i128 a = nn < 0 ? -nn : nn;
        i128 b = dd;
        while (b) { i128 t = a % b; a = b; b = t; }
        if (a == 0) a = 1;
        n = nn / a; d = dd / a;
    }
    bool isZero() const { return n == 0; }
};
static inline Fr operator+(const Fr& a, const Fr& b) { return Fr(a.n * b.d + b.n * a.d, a.d * b.d); }
static inline Fr operator-(const Fr& a, const Fr& b) { return Fr(a.n * b.d - b.n * a.d, a.d * b.d); }
static inline Fr operator*(const Fr& a, const Fr& b) { return Fr(a.n * b.n, a.d * b.d); }
static inline Fr operator/(const Fr& a, const Fr& b) { return Fr(a.n * b.d, a.d * b.n); }
static inline Fr operator-(const Fr& a) { return Fr(-a.n, a.d); }
static inline bool operator<(const Fr& a, const Fr& b) { return a.n * b.d < b.n * a.d; }
static inline bool operator>(const Fr& a, const Fr& b) { return b < a; }
static inline bool operator<=(const Fr& a, const Fr& b) { return !(b < a); }
static inline bool operator>=(const Fr& a, const Fr& b) { return !(a < b); }
static inline bool operator==(const Fr& a, const Fr& b) { return a.n == b.n && a.d == b.d; }
static inline bool operator!=(const Fr& a, const Fr& b) { return !(a == b); }

/* ---------- weak orders on 5 elements ---------- */
struct Weak {
    vector<vector<int>> lvl;
    int rk[5];
};
static vector<Weak> weaks;
static int coefA[600][10], coefB[600][10];
static int trlab[10][3];

static void genops(vector<int> rem, vector<vector<int>> lv) {
    if (rem.empty()) {
        Weak w; w.lvl = lv;
        for (int i = 0; i < 5; i++) w.rk[i] = -1;
        for (int l = 0; l < (int)lv.size(); l++) for (int x : lv[l]) w.rk[x] = l;
        weaks.push_back(w);
        return;
    }
    int m = (int)rem.size();
    for (int mask = 1; mask < (1 << m); mask++) {
        vector<int> sub, nxt;
        for (int i = 0; i < m; i++) {
            if (mask >> i & 1) sub.push_back(rem[i]);
            else nxt.push_back(rem[i]);
        }
        lv.push_back(sub);
        genops(nxt, lv);
        lv.pop_back();
    }
}

static int trindex(int a, int b, int c) {
    int t[3] = {a, b, c};
    sort(t, t + 3);
    for (int i = 0; i < 10; i++)
        if (trlab[i][0] == t[0] && trlab[i][1] == t[1] && trlab[i][2] == t[2]) return i;
    return -1;
}

struct SolveRes { bool ok; int dim; vector<Fr> part; vector<vector<Fr>> basis; };

static SolveRes solveLin(vector<vector<Fr>> A, int nvars) {
    int m = (int)A.size();
    int r = 0;
    vector<int> piv;
    for (int c = 0; c < nvars; c++) {
        int p = -1;
        for (int i = r; i < m; i++) if (!A[i][c].isZero()) { p = i; break; }
        if (p < 0) continue;
        swap(A[r], A[p]);
        Fr pv = A[r][c];
        for (int j = 0; j <= nvars; j++) A[r][j] = A[r][j] / pv;
        for (int i = 0; i < m; i++) if (i != r && !A[i][c].isZero()) {
            Fr f = A[i][c];
            for (int j = 0; j <= nvars; j++) A[i][j] = A[i][j] - f * A[r][j];
        }
        piv.push_back(c); r++;
        if (r == m) break;
    }
    for (int i = r; i < m; i++) {
        bool allz = true;
        for (int j = 0; j < nvars; j++) if (!A[i][j].isZero()) { allz = false; break; }
        if (allz && !A[i][nvars].isZero()) return {false, 0, {}, {}};
    }
    vector<char> isp(nvars, 0);
    for (int c : piv) isp[c] = 1;
    vector<int> freev;
    for (int c = 0; c < nvars; c++) if (!isp[c]) freev.push_back(c);
    vector<Fr> part(nvars, Fr(0));
    for (int i = 0; i < (int)piv.size(); i++) part[piv[i]] = A[i][nvars];
    vector<vector<Fr>> basis;
    for (int f : freev) {
        vector<Fr> v(nvars, Fr(0));
        v[f] = Fr(1);
        for (int i = 0; i < (int)piv.size(); i++) v[piv[i]] = Fr(0) - A[i][f];
        basis.push_back(v);
    }
    return {true, (int)freev.size(), part, basis};
}

static bool feasibleCone(const Weak& w, const vector<Fr>& part, const vector<vector<Fr>>& basis) {
    int d = (int)basis.size();
    if (d > 2) return true; // conservative
    if (d == 0) {
        for (int i = 0; i < 5; i++)
            for (int j = 0; j < 5; j++)
                if (w.rk[i] < w.rk[j] && part[i] > part[j]) return false;
        for (int i = 0; i < 5; i++)
            if (part[i] < Fr(0) || part[i] > Fr(1000000000LL)) return false;
        return true;
    }
    vector<vector<Fr>> ineq;
    auto addLe = [&](const Fr& ci0, const vector<Fr>& ci, const Fr& cj0, const vector<Fr>& cj) {
        vector<Fr> in(d + 1);
        in[d] = ci0 - cj0;
        for (int k = 0; k < d; k++) in[k] = ci[k] - cj[k];
        ineq.push_back(in);
    };
    vector<Fr> zeroB(d, Fr(0));
    for (int i = 0; i < 5; i++) {
        vector<Fr> bi(d);
        for (int k = 0; k < d; k++) bi[k] = basis[k][i];
        for (int j = 0; j < 5; j++) if (w.rk[i] < w.rk[j]) {
            vector<Fr> bj(d);
            for (int k = 0; k < d; k++) bj[k] = basis[k][j];
            addLe(part[i], bi, part[j], bj);
        }
        addLe(Fr(0), zeroB, part[i], bi);
        addLe(part[i], bi, Fr(1000000000LL), zeroB);
    }
    if (d == 1) {
        bool hasLo = false, hasHi = false;
        Fr lo, hi;
        for (auto& in : ineq) {
            Fr a = in[0], b = in[1];
            if (a.isZero()) { if (b > Fr(0)) return false; }
            else if (a > Fr(0)) { Fr val = (Fr(0) - b) / a; if (!hasHi || val < hi) { hi = val; hasHi = true; } }
            else { Fr val = (Fr(0) - b) / a; if (!hasLo || val > lo) { lo = val; hasLo = true; } }
        }
        if (hasLo && hasHi && lo > hi) return false;
        return true;
    }
    // d == 2 : inequalities are A*x + B*y + C <= 0  (x=t0, y=t1)
    // store as {A,B,C} = {in[0],in[1],in[2]}.
    vector<array<Fr,3>> oneD, upper, lower;
    for (auto& in : ineq) {
        Fr A = in[0], B = in[1], C = in[2];
        if (B.isZero()) oneD.push_back({A, C, Fr(0)}); // A*x + C <= 0
        else if (B > Fr(0)) upper.push_back({A, B, C});
        else lower.push_back({A, B, C});
    }
    for (auto& u : upper) for (auto& l : lower) {
        // u: Au*x + Bu*y + Cu <= 0, Bu>0  -> y <= (-Cu - Au*x)/Bu
        // l: Al*x + Bl*y + Cl <= 0, Bl<0  -> y >= (Cl + Al*x)/(-Bl)
        // require (Cl + Al*x)*Bu <= (Cu + Au*x)*Bl
        // (Cl*Bu - Cu*Bl) + (Al*Bu - Au*Bl)*x <= 0
        Fr Au = u[0], Bu = u[1], Cu = u[2];
        Fr Al = l[0], Bl = l[1], Cl = l[2];
        oneD.push_back({Al * Bu - Au * Bl, Cl * Bu - Cu * Bl, Fr(0)});
    }
    bool hasLo = false, hasHi = false;
    Fr lo, hi;
    for (auto& in : oneD) {
        Fr A = in[0], C = in[1]; // A*x + C <= 0
        if (A.isZero()) { if (C > Fr(0)) return false; }
        else if (A > Fr(0)) { Fr val = (Fr(0) - C) / A; if (!hasHi || val < hi) { hi = val; hasHi = true; } }
        else { Fr val = (Fr(0) - C) / A; if (!hasLo || val > lo) { lo = val; hasLo = true; } }
    }
    if (hasLo && hasHi && lo > hi) return false;
    return true;
}

struct FeasSol { int wi; int dim; vector<Fr> part; vector<vector<Fr>> basis; };

static vector<FeasSol> getFeasible(int mask, const vector<long long>& ans) {
    vector<FeasSol> out;
    for (int wi = 0; wi < (int)weaks.size(); wi++) {
        const Weak& w = weaks[wi];
        vector<vector<Fr>> rows;
        rows.reserve(14);
        for (int t = 0; t < 10; t++) if (mask >> t & 1) {
            int a = coefA[wi][t], b = coefB[wi][t];
            vector<Fr> row(6, Fr(0));
            if (a == b) row[a] = Fr(2);
            else { row[a] = Fr(1); row[b] = Fr(1); }
            row[5] = Fr(ans[t]);
            rows.push_back(move(row));
        }
        for (auto& lv : w.lvl) {
            for (int k = 1; k < (int)lv.size(); k++) {
                vector<Fr> row(6, Fr(0));
                row[lv[k]] = Fr(1);
                row[lv[0]] = Fr(-1);
                rows.push_back(move(row));
            }
        }
        SolveRes sr = solveLin(rows, 5);
        if (!sr.ok) continue;
        if (!feasibleCone(w, sr.part, sr.basis)) continue;
        out.push_back({wi, sr.dim, move(sr.part), move(sr.basis)});
    }
    return out;
}

static void fixedFromFeasible(const vector<FeasSol>& fs, vector<long long>& res, int& cnt) {
    vector<char> varies(5, 0);
    vector<set<long long>> vals(5);
    for (auto& f : fs) {
        for (int c = 0; c < 5; c++) {
            bool fixed = true;
            for (int k = 0; k < f.dim; k++) if (!f.basis[k][c].isZero()) { fixed = false; break; }
            if (fixed) {
                if (f.part[c].d == 1) vals[c].insert((long long)f.part[c].n);
                else varies[c] = 1;
            } else varies[c] = 1;
        }
    }
    res.assign(5, LLONG_MIN);
    cnt = 0;
    for (int c = 0; c < 5; c++) {
        if (!varies[c] && vals[c].size() == 1) {
            res[c] = *vals[c].begin();
            cnt++;
        }
    }
}

static int chooseNext(int mask, const vector<FeasSol>& fs) {
    int best = -1;
    long double bestscore = -1e100L;
    for (int t = 0; t < 10; t++) {
        if (mask >> t & 1) continue;
        map<long long, int> cnt;
        for (auto& f : fs) {
            int a = coefA[f.wi][t], b = coefB[f.wi][t];
            Fr val = f.part[a] + f.part[b];
            long long key;
            if (val.d == 1) key = (long long)val.n;
            else {
                long double x = (long double)val.n / (long double)val.d;
                key = (long long)floor(x * 2 + 0.5);
            }
            cnt[key]++;
        }
        int distinct = (int)cnt.size();
        int mx = 0;
        for (auto& p : cnt) mx = max(mx, p.second);
        long double score = distinct * 100000.0L - mx;
        if (score > bestscore) { bestscore = score; best = t; }
    }
    return best;
}

static mt19937_64 rng64 = [](){
    unsigned long long seed = chrono::high_resolution_clock::now().time_since_epoch().count();
    seed ^= (unsigned long long)(uintptr_t)new char;
    random_device rd;
    seed ^= ((unsigned long long)rd() << 32) ^ (unsigned long long)rd();
    return mt19937_64(seed);
}();

/* ---------- interaction ---------- */
static int n;
static vector<long long> cval;
static unordered_map<long long, long long> qcache;

static long long queryRaw(int i, int j, int k) { // 0-based indices
    int t[3] = {i, j, k};
    sort(t, t + 3);
    long long key = ((long long)t[0] << 20) | ((long long)t[1] << 10) | (long long)t[2];
    auto it = qcache.find(key);
    if (it != qcache.end()) return it->second;
    printf("? %d %d %d\n", t[0] + 1, t[1] + 1, t[2] + 1);
    fflush(stdout);
    long long a;
    if (scanf("%lld", &a) != 1) exit(0);
    qcache[key] = a;
    return a;
}

int main() {
    if (scanf("%d", &n) != 1) return 0;
    cval.assign(n, 0);

    // triples of labels 0..4
    int idx = 0;
    for (int i = 0; i < 5; i++)
        for (int j = i + 1; j < 5; j++)
            for (int k = j + 1; k < 5; k++) {
                trlab[idx][0] = i; trlab[idx][1] = j; trlab[idx][2] = k; idx++;
            }
    genops({0, 1, 2, 3, 4}, {});
    for (int wi = 0; wi < (int)weaks.size(); wi++) {
        for (int t = 0; t < 10; t++) {
            int mn = 100, mx = -1;
            for (int k = 0; k < 3; k++) {
                int x = trlab[t][k];
                mn = min(mn, weaks[wi].rk[x]);
                mx = max(mx, weaks[wi].rk[x]);
            }
            int a = -1, b = -1;
            for (int k = 0; k < 3; k++) {
                int x = trlab[t][k];
                if (weaks[wi].rk[x] == mn && a < 0) a = x;
                if (weaks[wi].rk[x] == mx) b = x;
            }
            coefA[wi][t] = a; coefB[wi][t] = b;
        }
    }

    /* ---- bootstrap: solve / determine at least 3 values among first 5 ---- */
    int mask = 0;
    vector<long long> ans(10, 0);
    vector<char> isKnown(n, 0);
    vector<pair<long long, int>> known; // sorted by value

    while (true) {
        auto fs = getFeasible(mask, ans);
        vector<long long> fixed;
        int cntFixed = 0;
        fixedFromFeasible(fs, fixed, cntFixed);
        if (cntFixed >= 3) {
            for (int i = 0; i < 5; i++) if (fixed[i] != LLONG_MIN) {
                cval[i] = fixed[i];
                isKnown[i] = 1;
                known.push_back({fixed[i], i});
            }
            break;
        }
        if (mask == (1 << 10) - 1) {
            // Safety fallback: all 10 triples among first 5 have been queried.
            // Find any weak order whose linear system has a unique integer solution.
            bool done = false;
            for (int wi = 0; wi < (int)weaks.size() && !done; wi++) {
                vector<vector<Fr>> rows;
                for (int t = 0; t < 10; t++) {
                    int a = coefA[wi][t], b = coefB[wi][t];
                    vector<Fr> row(6, Fr(0));
                    if (a == b) row[a] = Fr(2);
                    else { row[a] = Fr(1); row[b] = Fr(1); }
                    row[5] = Fr(ans[t]);
                    rows.push_back(move(row));
                }
                for (auto& lv : weaks[wi].lvl) {
                    for (int k = 1; k < (int)lv.size(); k++) {
                        vector<Fr> row(6, Fr(0));
                        row[lv[k]] = Fr(1);
                        row[lv[0]] = Fr(-1);
                        rows.push_back(move(row));
                    }
                }
                SolveRes sr = solveLin(rows, 5);
                if (!sr.ok || sr.dim != 0) continue;
                bool okint = true;
                vector<long long> sol(5);
                for (int c = 0; c < 5; c++) {
                    if (sr.part[c].d != 1) { okint = false; break; }
                    sol[c] = (long long)sr.part[c].n;
                    if (sol[c] < 0 || sol[c] > 1000000000LL) { okint = false; break; }
                }
                if (!okint) continue;
                for (int i = 0; i < 5 && okint; i++)
                    for (int j = 0; j < 5; j++)
                        if (weaks[wi].rk[i] < weaks[wi].rk[j] && sol[i] > sol[j]) { okint = false; break; }
                if (!okint) continue;
                for (int t = 0; t < 10; t++) {
                    vector<long long> vals = {sol[trlab[t][0]], sol[trlab[t][1]], sol[trlab[t][2]]};
                    sort(vals.begin(), vals.end());
                    if (vals[0] + vals[2] != ans[t]) { okint = false; break; }
                }
                if (!okint) continue;
                for (int c = 0; c < 5; c++) {
                    cval[c] = sol[c];
                    isKnown[c] = 1;
                    known.push_back({sol[c], c});
                }
                done = true;
            }
            if (done) break;
            break;
        }
        int t = chooseNext(mask, fs);
        if (t < 0) break;
        long long a = queryRaw(trlab[t][0], trlab[t][1], trlab[t][2]);
        ans[t] = a;
        mask |= 1 << t;
        if (a == 0 || a == 2000000000LL) {
            long long v = (a == 0 ? 0LL : 1000000000LL);
            for (int k = 0; k < 3; k++) {
                int id = trlab[t][k];
                cval[id] = v;
                isKnown[id] = 1;
                known.push_back({v, id});
            }
            break;
        }
    }

    sort(known.begin(), known.end());
    // detect duplicate among known
    long long dupVal = LLONG_MIN;
    int dup1 = -1, dup2 = -1;
    for (int i = 1; i < (int)known.size(); i++) {
        if (known[i].first == known[i - 1].first) {
            dupVal = known[i].first;
            dup1 = known[i - 1].second;
            dup2 = known[i].second;
            break;
        }
    }

    // process remaining elements
    for (int x = 0; x < n; x++) {
        if (isKnown[x]) continue;
        long long cx;
        if (dupVal != LLONG_MIN) {
            long long R = queryRaw(dup1, dup2, x);
            cx = R - dupVal;
        } else {
            int m = (int)known.size();
            // all distinct, m >= 3
            int j = (int)(rng64() % (unsigned long long)(m - 1));
            long long u = known[j].first, w = known[j + 1].first;
            long long R = queryRaw(known[j].second, known[j + 1].second, x);
            long long S = u + w;
            if (R < S) {
                cx = R - w;
            } else if (R > S) {
                cx = R - u;
            } else {
                if (j >= 1) {
                    long long A = known[j - 1].first;
                    long long R2 = queryRaw(known[j - 1].second, known[j].second, x);
                    cx = R2 - A;
                } else {
                    long long v2 = known[2].first;
                    long long R2 = queryRaw(known[1].second, known[2].second, x);
                    cx = R2 - v2;
                }
            }
            // insert into known; detect duplicate
            auto it = lower_bound(known.begin(), known.end(), make_pair(cx, -1));
            if (it != known.end() && it->first == cx) {
                dupVal = cx;
                dup1 = it->second;
                dup2 = x;
            } else if (it != known.begin() && prev(it)->first == cx) {
                dupVal = cx;
                dup1 = prev(it)->second;
                dup2 = x;
            } else {
                known.insert(it, {cx, x});
            }
        }
        cval[x] = cx;
        isKnown[x] = 1;
    }

    printf("!");
    for (int i = 0; i < n; i++) printf(" %lld", cval[i]);
    printf("\n");
    fflush(stdout);
    return 0;
}
