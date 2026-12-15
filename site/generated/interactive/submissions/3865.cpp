#include <bits/stdc++.h>
using namespace std;

static const int INF = 1000000000;

struct TNode {
    int l, r, k;
    int o0, o1;
    int c0, c1; // if c0 == -1, leaf and answer is c1 (0-based position)
};

static const TNode smallTree3[] = {
  {1,2,2,1,2,1,2},
  {0,0,0,0,0,-1,2},
  {2,3,2,1,2,3,4},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,1},
};
static const TNode smallTree4[] = {
  {1,2,4,1,2,1,8},
  {1,2,2,1,2,2,5},
  {1,3,4,1,2,3,4},
  {0,0,0,0,0,-1,2},
  {0,0,0,0,0,-1,3},
  {2,4,2,2,3,6,7},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,1},
  {3,4,2,1,2,9,12},
  {2,3,4,1,2,10,11},
  {0,0,0,0,0,-1,1},
  {0,0,0,0,0,-1,0},
  {1,3,2,2,3,13,14},
  {0,0,0,0,0,-1,3},
  {0,0,0,0,0,-1,2},
};
static const TNode smallTree5[] = {
  {1,2,4,1,2,1,10},
  {1,2,2,1,2,2,7},
  {1,4,2,2,3,3,4},
  {0,0,0,0,0,-1,4},
  {4,5,2,1,2,5,6},
  {0,0,0,0,0,-1,2},
  {0,0,0,0,0,-1,3},
  {2,5,2,2,3,8,9},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,1},
  {1,3,2,2,3,11,18},
  {3,5,2,2,3,12,15},
  {2,3,2,1,2,13,14},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,1},
  {1,4,2,2,3,16,17},
  {0,0,0,0,0,-1,4},
  {0,0,0,0,0,-1,3},
  {3,5,2,2,3,19,22},
  {2,3,4,1,2,20,21},
  {0,0,0,0,0,-1,1},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,2},
};
static const TNode smallTree6[] = {
  {4,6,2,2,3,1,28},
  {1,3,2,2,3,2,13},
  {4,6,6,1,2,3,8},
  {1,5,2,3,4,4,5},
  {0,0,0,0,0,-1,5},
  {5,6,2,1,2,6,7},
  {0,0,0,0,0,-1,3},
  {0,0,0,0,0,-1,4},
  {1,2,2,1,2,9,10},
  {0,0,0,0,0,-1,2},
  {2,3,2,1,2,11,12},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,1},
  {2,5,3,2,3,14,21},
  {3,6,2,2,3,15,18},
  {2,6,3,2,3,16,17},
  {0,0,0,0,0,-1,1},
  {0,0,0,0,0,-1,0},
  {3,6,6,1,2,19,20},
  {0,0,0,0,0,-1,2},
  {0,0,0,0,0,-1,0},
  {3,6,6,1,2,22,25},
  {3,6,2,2,3,23,24},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,2},
  {2,6,2,3,4,26,27},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,1},
  {1,3,2,2,3,29,44},
  {2,5,3,2,3,30,37},
  {1,4,2,2,3,31,34},
  {4,5,6,1,2,32,33},
  {0,0,0,0,0,-1,4},
  {0,0,0,0,0,-1,5},
  {5,6,6,1,2,35,36},
  {0,0,0,0,0,-1,5},
  {0,0,0,0,0,-1,3},
  {5,6,6,1,2,38,41},
  {1,5,2,3,4,39,40},
  {0,0,0,0,0,-1,5},
  {0,0,0,0,0,-1,4},
  {1,4,2,2,3,42,43},
  {0,0,0,0,0,-1,5},
  {0,0,0,0,0,-1,3},
  {1,3,6,1,2,45,50},
  {3,6,2,3,4,46,49},
  {2,6,2,3,4,47,48},
  {0,0,0,0,0,-1,0},
  {0,0,0,0,0,-1,1},
  {0,0,0,0,0,-1,2},
  {1,5,2,3,4,51,52},
  {0,0,0,0,0,-1,5},
  {1,4,2,3,4,53,54},
  {0,0,0,0,0,-1,4},
  {0,0,0,0,0,-1,3},
};
struct GeneralSolver {
    int n;
    vector<int> fI, fP, gI, gP;
    int fF = 0, gF = 0;

    GeneralSolver(int n_) : n(n_) {}

    static int ceil_log2(int s) {
        int r = 0, v = 1;
        while (v < s) { v <<= 1; ++r; }
        return r;
    }

    void precompute() {
        fI.assign(n + 1, 0);
        fP.assign(n + 1, 0);
        gI.assign(n + 1, INF);
        gP.assign(n + 1, INF);

        for (int s = 1; s <= n; ++s) fI[s] = 2 * ceil_log2(s);

        fP[1] = 0;
        for (int s = 2; s <= n - 1; ++s) {
            int best = INF;
            for (int a = 1; a < s; ++a) {
                int q = (a == 1) ? 1 : 2;
                int val = q + max(fP[a], fI[s - a]);
                if (val < best) best = val;
            }
            fP[s] = best;
        }

        fF = INF;
        for (int a = 1; a < n; ++a) {
            int q = (a == 1 || a == n - 1) ? 1 : 2;
            int val = q + max(fP[a], fP[n - a]);
            if (val < fF) fF = val;
        }

        gI[1] = INF;
        gP[1] = INF;
        if (n >= 2) {
            gI[2] = 1;
            gP[2] = 1;
        }
        for (int s = 3; s <= n; ++s) {
            int best = INF;
            for (int a = 1; a < s; ++a) {
                int b = s - a;
                int same = -INF;
                if (a >= 2) same = max(same, gI[a]);
                if (b >= 2) same = max(same, gI[b]);
                int split = 1 + max(fI[a], fI[b]);
                int val = 2 + max(same, split);
                if (val < best) best = val;
            }
            gI[s] = best;

            if (s < n) {
                best = INF;
                for (int a = 1; a < s; ++a) {
                    int b = s - a;
                    int q = (a == 1) ? 1 : 2;
                    int same = -INF;
                    if (a >= 2) same = max(same, gP[a]);
                    if (b >= 2) same = max(same, gI[b]);
                    int split = 1 + max(fP[a], fI[b]);
                    int val = q + max(same, split);
                    if (val < best) best = val;
                }
                gP[s] = best;
            }
        }

        gF = INF;
        for (int a = 1; a < n; ++a) {
            int b = n - a;
            int q = (a == 1 || a == n - 1) ? 1 : 2;
            int same = -INF;
            if (a >= 2) same = max(same, gP[a]);
            if (b >= 2) same = max(same, gP[b]);
            int split = 1 + max(fP[a], fP[b]);
            int val = q + max(same, split);
            if (val < gF) gF = val;
        }
    }

    int ask(int l, int r, int k) {
        cout << "? " << l << ' ' << r << ' ' << k << endl;
        int x;
        if (!(cin >> x)) exit(0);
        return x;
    }

    int fval(int L, int R) const {
        int s = R - L + 1;
        if (s <= 1) return 0;
        if (L == 1 && R == n) return fF;
        if (L == 1 || R == n) return fP[s];
        return fI[s];
    }

    int gval(int L, int R) const {
        int s = R - L + 1;
        if (s <= 1) return INF;
        if (s == 2) return 1;
        if (L == 1 && R == n) return gF;
        if (L == 1 || R == n) return gP[s];
        return gI[s];
    }

    // Number of "special" (unmatched in the k=2 partition) values in [1,m].
    int unmatchedPrefix(int m) {
        int Qp = (m == 1) ? 1 : ask(1, m, 2);
        int Qs = (m == n - 1) ? 1 : ask(m + 1, n, 2);
        int B = n / 2 + 1;
        return Qp - Qs + B - m;
    }

    int solve() {
        precompute();
        int L = 1, R = n;
        bool both = (n % 2 == 0);
        int nInd = 0;

        while (true) {
            if (!both) {
                if (L == R) return L;
                int best = INF, bestm = -1, bestmax = INF;
                for (int m = L; m < R; ++m) {
                    int q = 2 - (m == 1) - (m == n - 1);
                    int fl = fval(L, m), fr = fval(m + 1, R);
                    int val = q + max(fl, fr);
                    int mx = max(m - L + 1, R - m);
                    if (val < best || (val == best && mx < bestmax)) {
                        best = val; bestm = m; bestmax = mx;
                    }
                }
                int m = bestm;
                int u = unmatchedPrefix(m);
                int is1 = u - nInd;
                if (is1) R = m;
                else L = m + 1;
            } else {
                int s = R - L + 1;
                if (s == 2) {
                    int a = L, b = R;
                    if (a > 1) {
                        int res = ask(a - 1, a, n);
                        bool n_at_a = (res == 2);
                        return n_at_a ? b : a;
                    } else {
                        int res = ask(2, 3, n);
                        bool n_at_b = (res == 2);
                        return n_at_b ? a : b;
                    }
                }

                int best = INF, bestm = -1, bestmax = INF;
                for (int m = L; m < R; ++m) {
                    int q = 2 - (m == 1) - (m == n - 1);
                    int same = -INF;
                    if (m - L + 1 >= 2) same = max(same, gval(L, m));
                    if (R - m >= 2) same = max(same, gval(m + 1, R));
                    int split = 1 + max(fval(L, m), fval(m + 1, R));
                    int val = q + max(same, split);
                    int mx = max(m - L + 1, R - m);
                    if (val < best || (val == best && mx < bestmax)) {
                        best = val; bestm = m; bestmax = mx;
                    }
                }
                int m = bestm;
                int u = unmatchedPrefix(m);
                if (u == 0) {
                    L = m + 1;
                } else if (u == 2) {
                    R = m;
                } else {
                    bool n_in_left;
                    if (m >= 2) {
                        int res = ask(1, m, n);
                        n_in_left = (res == 2);
                    } else {
                        int res = ask(2, n, n);
                        n_in_left = (res == 1);
                    }
                    if (n_in_left) {
                        L = m + 1;
                        nInd = 1;
                    } else {
                        R = m;
                        nInd = 0;
                    }
                    both = false;
                }
            }
        }
    }
};

static void runSmallTree(const TNode* tree) {
    int node = 0;
    while (true) {
        const TNode& t = tree[node];
        if (t.c0 == -1) {
            cout << "! " << (t.c1 + 1) << endl;
            return;
        }
        cout << "? " << t.l << ' ' << t.r << ' ' << t.k << endl;
        int res;
        if (!(cin >> res)) exit(0);
        if (res == t.o0) node = t.c0;
        else if (res == t.o1) node = t.c1;
        else exit(0);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 3) { runSmallTree(smallTree3); return 0; }
    if (n == 4) { runSmallTree(smallTree4); return 0; }
    if (n == 5) { runSmallTree(smallTree5); return 0; }
    if (n == 6) { runSmallTree(smallTree6); return 0; }

    GeneralSolver solver(n);
    int ans = solver.solve();
    cout << "! " << ans << endl;
    return 0;
}
