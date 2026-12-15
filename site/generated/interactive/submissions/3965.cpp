#include <bits/stdc++.h>
using namespace std;

static int N;

static int ask(int i, int j, int k) {
    cout << "? " << i << ' ' << j << ' ' << k << '\n' << flush;
    int r;
    if (!(cin >> r)) exit(0);
    if (r == -1) exit(0);
    return r;
}

static void answer(int i, int j) {
    cout << "! " << i << ' ' << j << '\n' << flush;
    exit(0);
}

// In the constant-first-phase case, under hypothesis B (zero is not in {1,2})
// indices 3 and 4 have the maximum value H > C, and every remaining index
// (5..N) is either 0 or H. Returns true and finishes if a zero is found;
// returns false if no index in 5..N can be the zero under B (hence case A).
static bool searchConstantRest(int C) {
    vector<int> r;
    for (int i = 5; i <= N; ++i) r.push_back(i);
    int m = (int)r.size();
    int at = 0;
    while (at < m) {
        int cnt = min(3, m - at);
        if (cnt == 3) {
            int a = r[at], b = r[at + 1], c = r[at + 2];
            int res = ask(a, b, c);
            if (res > C) {
                // triple contains the zero; resolve with pivot 3 (value H)
                int t = ask(3, a, b);
                if (t > C) answer(a, b);
                else answer(c, c);
            }
            at += 3;
        } else if (cnt == 2) {
            int a = r[at], b = r[at + 1];
            int res = ask(3, a, b);
            if (res > C) {
                int t = ask(3, 4, a);
                if (t > C) answer(a, a);
                else answer(b, b);
            }
            at += 2;
        } else {
            int a = r[at];
            int res = ask(3, 4, a);
            if (res > C) answer(a, a);
            at += 1;
        }
    }
    return false;
}

static void solveConstant(int C) {
    int q1 = ask(1, 3, 4);
    int q2 = ask(2, 3, 4);

    if (q1 > C && q2 > C) {
        // zero is one of indices 3,4
        answer(3, 4);
    }
    if (q1 == C && q2 == C) {
        // case B with b == c, zero lies in 5..N
        searchConstantRest(C);
        // unreachable for valid input, but keep a safe fallback
        answer(1, 2);
    }
    if (q1 < C && q2 < C) {
        // case A: zero is one of indices 1,2
        answer(1, 2);
    }
    if ((q1 == C && q2 < C) || (q1 < C && q2 == C)) {
        // ambiguous between case A and case B (zero in 5..N)
        searchConstantRest(C);
        answer(1, 2);
    }

    // The remaining patterns cannot occur for a valid input.
    if (q1 > C || q2 > C) answer(3, 4);
    answer(1, 2);
}

struct PairComp {
    int u, v, val;
};

static void solveSecond(int p, const vector<int>& f) {
    // p is guaranteed to be an extreme (global min or global max).
    // For i != p let d_i = |a_i - a_p|.  Since all other elements lie on
    // the same side of an extreme, ask(p,i,j) == max(d_i, d_j).
    vector<int> others;
    others.reserve(N - 1);
    for (int i = 1; i <= N; ++i)
        if (i != p) others.push_back(i);

    int m = (int)others.size(); // >= 3

    int Cglob = -1;
    vector<PairComp> pairs;
    bool hasTriple = false;
    int ta = -1, tb = -1, tc = -1, te1 = -1, te2 = -1;

    if (m % 2 == 1) {
        // Use a triple component containing 1,2,x: path 1 - 2 - x.
        // Edge (1,2) has value max(d_1,d_2) == range(1,2,p) == f[p].
        hasTriple = true;
        ta = 1;
        tb = 2;
        for (int x : others) {
            if (x != 1 && x != 2) { tc = x; break; }
        }
        te1 = f[p];
        te2 = ask(p, tb, tc);

        vector<int> rest;
        for (int x : others)
            if (x != ta && x != tb && x != tc) rest.push_back(x);
        for (int i = 0; i + 1 < (int)rest.size(); i += 2) {
            int u = rest[i], v = rest[i + 1];
            int val = ask(p, u, v);
            pairs.push_back({u, v, val});
        }
    } else {
        // Pair (1,2) reuses the value range(1,2,p) == f[p].
        int val12 = f[p];
        pairs.push_back({1, 2, val12});
        vector<int> rest;
        for (int x : others)
            if (x != 1 && x != 2) rest.push_back(x);
        for (int i = 0; i + 1 < (int)rest.size(); i += 2) {
            int u = rest[i], v = rest[i + 1];
            int val = ask(p, u, v);
            pairs.push_back({u, v, val});
        }
    }

    if (hasTriple) {
        Cglob = max(te1, te2);
    }
    for (auto &pc : pairs) Cglob = max(Cglob, pc.val);

    // Prefer resolving inside a triple component: it needs no extra query.
    if (hasTriple && max(te1, te2) == Cglob) {
        int q;
        if (te1 > te2) q = ta;
        else if (te2 > te1) q = tc;
        else q = tb;
        answer(p, q);
    }

    // Otherwise some pair component carries the maximum.
    // Find an endpoint w with d_w < Cglob, if any.
    int w = -1;
    if (hasTriple) {
        if (te1 < Cglob) { w = ta; }
        else if (te2 < Cglob) { w = tc; }
    }
    if (w == -1) {
        for (auto &pc : pairs) {
            if (pc.val < Cglob) { w = pc.u; break; }
        }
    }

    if (w == -1) {
        // Every queried edge has value Cglob.  With no triple component this
        // forces p to be the global minimum (zero), so any partner works.
        if (hasTriple) {
            // Should have been handled above; choose center safely.
            answer(p, tb);
        }
        answer(p, 1);
    }

    for (auto &pc : pairs) {
        if (pc.val == Cglob) {
            int t = ask(p, pc.u, w);
            if (t == Cglob) answer(p, pc.u);
            else answer(p, pc.v);
        }
    }
    // Unreachable fallback.
    answer(p, 1);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;

    vector<int> f(N + 1, 0);
    for (int i = 3; i <= N; ++i) f[i] = ask(1, 2, i);

    int p = 3;
    for (int i = 4; i <= N; ++i)
        if (f[i] > f[p]) p = i;

    bool allSame = true;
    for (int i = 3; i <= N; ++i)
        if (f[i] != f[p]) { allSame = false; break; }

    if (allSame) {
        solveConstant(f[p]);
    } else {
        solveSecond(p, f);
    }

    return 0;
}
