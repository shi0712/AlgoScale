#include <bits/stdc++.h>
using namespace std;

using ll = long long;

static const int MAXN = 500;
static const int MAXK = MAXN / 2;

static int beltSize = 0;

static int doPush(int id) {
    cout << "+ " << id << '\n' << flush;
    int d;
    if (!(cin >> d)) exit(0);
    if (d == -1) exit(0);
    ++beltSize;
    return d;
}

static int doPop() {
    cout << "-\n" << flush;
    int d;
    if (!(cin >> d)) exit(0);
    if (d == -1) exit(0);
    --beltSize;
    return d;
}

struct Class {
    int rep;
    vector<int> v;
};

static Class singletonClass(int x) {
    return {x, vector<int>{x}};
}

static vector<Class> singletonClasses(const vector<int>& a) {
    vector<Class> res;
    res.reserve(a.size());
    for (int x : a) res.push_back(singletonClass(x));
    return res;
}

static void appendClasses(vector<Class>& to, const vector<Class>& from) {
    for (const auto& c : from) to.push_back(c);
}

struct TestResult {
    vector<char> inS;
    vector<char> supportS;
};

// Tests every element of T against the set S.  Both S and T contain
// representatives of distinct classes.  The belt is empty on entry and exit.
static TestResult testSubset(const vector<int>& S, const vector<int>& T) {
    TestResult res;
    res.inS.assign(T.size(), 0);
    res.supportS.assign(S.size(), 0);

    if (S.empty() || T.empty()) return res;

    int d = 0;
    for (int x : S) d = doPush(x);

    int prev = d;
    for (int i = 0; i < (int)T.size(); ++i) {
        int nd = doPush(T[i]);
        res.inS[i] = (nd == prev);
        prev = nd;
    }

    d = prev;
    for (int i = 0; i < (int)S.size(); ++i) {
        int nd = doPop();
        res.supportS[i] = (nd == d);
        d = nd;
    }

    for (int i = 0; i < (int)T.size(); ++i) doPop();
    return res;
}

// Every representative in B is known to match some representative in A.
// Representatives inside A and inside B are distinct.
static void matchKnown(const vector<int>& A, const vector<int>& B,
                       vector<pair<int,int>>& pairs) {
    if (B.empty() || A.empty()) return;

    if (A.size() == 1 && B.size() == 1) {
        pairs.emplace_back(A[0], B[0]);
        return;
    }

    if (B.size() == 1) {
        int d = 0;
        for (int a : A) d = doPush(a);
        int cur = doPush(B[0]);

        int found = -1;
        for (int i = 0; i < (int)A.size(); ++i) {
            int nd = doPop();
            if (nd == cur) found = i;
            cur = nd;
        }
        doPop();

        pairs.emplace_back(A[found], B[0]);
        return;
    }

    int mid = (int)B.size() / 2;
    vector<int> S(B.begin(), B.begin() + mid);
    vector<int> rest(B.begin() + mid, B.end());

    TestResult tr = testSubset(S, A);
    vector<int> A1, A0;
    A1.reserve(A.size());
    A0.reserve(A.size());

    for (int i = 0; i < (int)A.size(); ++i) {
        if (tr.inS[i]) A1.push_back(A[i]);
        else A0.push_back(A[i]);
    }

    matchKnown(A1, S, pairs);
    matchKnown(A0, rest, pairs);
}

static vector<Class> mergeClasses(const vector<Class>& L,
                                  const vector<Class>& R,
                                  bool allRMatchL) {
    if (L.empty()) return R;
    if (R.empty()) return L;

    vector<int> A, B;
    A.reserve(L.size());
    B.reserve(R.size());
    for (const auto& c : L) A.push_back(c.rep);
    for (const auto& c : R) B.push_back(c.rep);

    vector<pair<int,int>> pairs;

    if (allRMatchL) {
        vector<int> AA = A, BB = B;

        // If A is much larger, first prune its unmatched representatives.
        if (A.size() > B.size() && A.size() >= 2 * B.size()) {
            TestResult tr = testSubset(A, B);
            AA.clear();
            BB.clear();
            for (int i = 0; i < (int)A.size(); ++i) {
                if (tr.supportS[i]) AA.push_back(A[i]);
            }
            for (int i = 0; i < (int)B.size(); ++i) {
                if (tr.inS[i]) BB.push_back(B[i]);
            }
        }
        matchKnown(AA, BB, pairs);
    } else {
        TestResult tr = testSubset(A, B);
        vector<int> Am, Bm;
        for (int i = 0; i < (int)A.size(); ++i) {
            if (tr.supportS[i]) Am.push_back(A[i]);
        }
        for (int i = 0; i < (int)B.size(); ++i) {
            if (tr.inS[i]) Bm.push_back(B[i]);
        }
        matchKnown(Am, Bm, pairs);
    }

    vector<int> posL(MAXN + 1, -1), posR(MAXN + 1, -1);
    for (int i = 0; i < (int)L.size(); ++i) posL[L[i].rep] = i;
    for (int i = 0; i < (int)R.size(); ++i) posR[R[i].rep] = i;

    vector<char> usedL(L.size(), 0), usedR(R.size(), 0);
    vector<Class> out;
    out.reserve(L.size() + R.size());

    for (auto [a, b] : pairs) {
        int i = posL[a];
        int j = posR[b];
        usedL[i] = 1;
        usedR[j] = 1;

        Class c = L[i];
        c.v.insert(c.v.end(), R[j].v.begin(), R[j].v.end());
        out.push_back(std::move(c));
    }

    for (int i = 0; i < (int)L.size(); ++i) {
        if (!usedL[i]) out.push_back(L[i]);
    }
    for (int i = 0; i < (int)R.size(); ++i) {
        if (!usedR[i]) out.push_back(R[i]);
    }

    return out;
}

static vector<ll> matchCost;
static vector<vector<ll>> worstU;
static vector<vector<ll>> mergeBoundMax;

static ll getWorstU(int n, int k) {
    if (n <= 1) return 0;
    int cap = min(MAXK, min(k, n / 2));
    if (cap < 1) cap = 1;
    return worstU[n][cap];
}

static void precompute() {
    matchCost.assign(MAXN + 1, 0);
    for (int b = 2; b <= MAXN; ++b) {
        int b1 = b / 2;
        int b2 = b - b1;
        matchCost[b] = 2LL * (b + b1) + matchCost[b1] + matchCost[b2];
    }

    vector<vector<ll>> directMerge(
        MAXK + 1, vector<ll>(MAXK + 1, 0)
    );

    for (int k = 1; k <= MAXK; ++k) {
        for (int c = 1; c <= k; ++c) {
            if (c == 1) {
                directMerge[k][c] = (k == 1 ? 0LL : 2LL * (k + 1));
            } else {
                int c1 = c / 2;
                int c2 = c - c1;
                directMerge[k][c] =
                    2LL * (k + c1) + matchCost[c1] +
                    directMerge[k - c1][c2];
            }
        }
    }

    mergeBoundMax.assign(
        MAXK + 1, vector<ll>(MAXK + 1, 0)
    );

    for (int k = 1; k <= MAXK; ++k) {
        for (int c = 1; c <= k; ++c) {
            ll val = directMerge[k][c];
            if (k > c && k >= 2 * c) {
                val = min(val, 2LL * (k + c) + matchCost[c]);
            }
            mergeBoundMax[k][c] =
                max(mergeBoundMax[k][c - 1], val);
        }
    }

    worstU.assign(MAXN + 1, vector<ll>(MAXK + 1, 0));

    for (int n = 2; n <= MAXN; ++n) {
        int cap = min(MAXK, n / 2);
        for (int K = 1; K <= cap; ++K) {
            ll bestFuture = 0;

            for (int k = 2; k <= K; ++k) {
                int r = n - 2 * k;
                ll direct = 2LL * r * (k + 1) + matchCost[k];

                int lim = min(k, r);
                ll recursive =
                    getWorstU(r, k) +
                    mergeBoundMax[k][lim] +
                    matchCost[k];

                bestFuture = max(bestFuture, min(direct, recursive));
            }

            worstU[n][K] = 2LL * n + bestFuture;
        }
    }
}

static vector<Class> classify(const vector<int>& ids, bool topLevel) {
    int n = (int)ids.size();
    if (n == 0) return {};
    if (n == 1) return {singletonClass(ids[0])};

    vector<char> isFirst(n, 0);
    vector<int> reps;
    vector<int> dups;
    reps.reserve(n);
    dups.reserve(n);

    int lastDup = -1;
    int prev = 0;

    for (int i = 0; i < n; ++i) {
        int d = doPush(ids[i]);
        if (d > prev) {
            isFirst[i] = 1;
            reps.push_back(ids[i]);
        } else {
            dups.push_back(ids[i]);
            lastDup = i;
        }
        prev = d;
    }

    int classCount = (int)reps.size();

    // At top level no further belt operations are needed in these cases.
    if (topLevel && classCount == 1) {
        Class c;
        c.rep = ids[0];
        c.v = ids;
        return vector<Class>{c};
    }

    if (topLevel && classCount == n) {
        return singletonClasses(ids);
    }

    // With exactly one duplicate, stop as soon as its first occurrence is
    // identified.  The remaining belt contents are irrelevant.
    if (topLevel && dups.size() == 1) {
        int d = prev;
        int active = -1;

        for (int i = 0; i < n; ++i) {
            int nd = doPop();
            if (isFirst[i] && nd == d) {
                active = ids[i];
                break;
            }
            d = nd;
        }

        int dup = dups[0];
        vector<Class> res;
        res.push_back({active, vector<int>{active, dup}});
        for (int x : ids) {
            if (x != active && x != dup) res.push_back(singletonClass(x));
        }
        return res;
    }

    vector<int> singletonReps;
    vector<int> F; // first occurrences of non-singleton classes
    vector<int> L; // last occurrences of non-singleton classes
    vector<int> R; // all remaining occurrences

    int d = prev;
    int stop = topLevel ? lastDup : n - 1;

    for (int i = 0; i <= stop; ++i) {
        int nd = doPop();

        if (isFirst[i]) {
            if (nd < d) singletonReps.push_back(ids[i]);
            else F.push_back(ids[i]);
        } else {
            if (nd < d) L.push_back(ids[i]);
            else R.push_back(ids[i]);
        }

        d = nd;
    }

    if (topLevel) {
        // Everything after the last duplicate is a singleton first occurrence.
        for (int i = stop + 1; i < n; ++i) {
            singletonReps.push_back(ids[i]);
        }

        if (F.size() == 1) {
            vector<Class> res;
            for (int x : singletonReps) res.push_back(singletonClass(x));

            Class c;
            c.rep = F[0];
            c.v.push_back(F[0]);
            c.v.push_back(L[0]);
            c.v.insert(c.v.end(), R.begin(), R.end());
            res.push_back(std::move(c));
            return res; // belt may still contain trailing singleton items
        }

        for (int i = stop + 1; i < n; ++i) doPop();
    }

    vector<Class> result;
    for (int x : singletonReps) result.push_back(singletonClass(x));

    int K = (int)F.size();
    if (K == 0) return result;

    if (K == 1) {
        Class c;
        c.rep = F[0];
        c.v.push_back(F[0]);
        c.v.push_back(L[0]);
        c.v.insert(c.v.end(), R.begin(), R.end());
        result.push_back(std::move(c));
        return result;
    }

    vector<Class> Fclasses = singletonClasses(F);
    vector<Class> Lclasses = singletonClasses(L);

    if (R.empty()) {
        auto merged = mergeClasses(Fclasses, Lclasses, true);
        appendClasses(result, merged);
        return result;
    }

    ll directCost =
        2LL * (ll)R.size() * (K + 1) + matchCost[K];

    ll recursiveBound =
        getWorstU((int)R.size(), K) +
        mergeBoundMax[K][min(K, (int)R.size())] +
        matchCost[K];

    if (directCost <= recursiveBound) {
        // Assign every remaining occurrence directly to one of the known
        // last-occurrence representatives.
        for (int x : R) {
            int cur = 0;
            for (int rep : L) cur = doPush(rep);
            cur = doPush(x);

            int found = -1;
            for (int i = 0; i < K; ++i) {
                int nd = doPop();
                if (nd == cur) found = i;
                cur = nd;
            }
            doPop();

            Lclasses[found].v.push_back(x);
        }

        auto merged = mergeClasses(Fclasses, Lclasses, true);
        appendClasses(result, merged);
    } else {
        auto C = classify(R, false);
        auto tmp = mergeClasses(Lclasses, C, true);
        auto merged = mergeClasses(Fclasses, tmp, true);
        appendClasses(result, merged);
    }

    return result;
}

static void outputClasses(const vector<Class>& classes) {
    cout << "! " << classes.size() << '\n';
    for (const auto& c : classes) {
        cout << c.v.size();
        for (int x : c.v) cout << ' ' << x;
        cout << '\n';
    }
    cout << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;
    if (N == -1) return 0;

    precompute();

    if (N == 1) {
        outputClasses({singletonClass(1)});
        return 0;
    }

    vector<int> ids(N);
    iota(ids.begin(), ids.end(), 1);

    auto answer = classify(ids, true);
    outputClasses(answer);
    return 0;
}
