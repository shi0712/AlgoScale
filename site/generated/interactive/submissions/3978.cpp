// Poetic Tournament: identify the top K (unordered) applicants with few comparisons.
//
// Strategy:
//   Build a balanced knockout tournament (N-1 comparisons, every non-maximum element
//   loses exactly once).  Then expand the "frontier" of directly defeated opponents
//   best-first, keeping only the K-1 largest frontier elements in a sorted candidate
//   list.  Every revealed frontier element is either discarded with a single
//   comparison against the smallest candidate, or inserted into the candidate list.
//   The needed number of candidates shrinks by one with every extraction, which keeps
//   the insertion search space (and the number of comparisons) small.
//
//   If N-K < K the symmetric problem is solved instead (find the N-K weakest) and the
//   complement is reported.

#include <bits/stdc++.h>
using namespace std;

static int N, K;
static bool revMode = false; // true: internal "better" means weaker

static inline bool better(int a, int b) {
    // Returns true if a is "better" than b in the internal order.
    printf("? %d %d\n", a, b);
    fflush(stdout);
    int w;
    if (scanf("%d", &w) != 1) exit(0);
    if (!revMode) return w == a;
    return w == b; // weaker one wins internally
}

int main() {
    if (scanf("%d %d", &N, &K) != 2) return 0;

    if (K >= N) {
        printf("!");
        for (int i = 1; i <= N; i++) printf(" %d", i);
        printf("\n");
        fflush(stdout);
        return 0;
    }
    if (K <= 0) {
        printf("!\n");
        fflush(stdout);
        return 0;
    }

    int kk = K;
    if (N - K < K) { kk = N - K; revMode = true; }

    vector<int> order(N);
    iota(order.begin(), order.end(), 1);
    mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count() ^
                   (uint64_t)(uintptr_t)&order ^ 0x9E3779B97F4A7C15ULL);
    shuffle(order.begin(), order.end(), rng);

    // Victim lists stored as linked lists; prepending makes traversal yield the
    // largest subtrees (later rounds) first, which lowers insertion costs.
    vector<int> head(N + 1, -1);
    vector<int> vto, vnext;
    vto.reserve(N);
    vnext.reserve(N);
    auto addVictim = [&](int winner, int loser) {
        vto.push_back(loser);
        vnext.push_back(head[winner]);
        head[winner] = (int)vto.size() - 1;
    };

    // Knockout tournament: N-1 comparisons.
    vector<int> cur = order, nxt;
    while (cur.size() > 1) {
        nxt.clear();
        size_t i = 0;
        for (; i + 1 < cur.size(); i += 2) {
            int a = cur[i], b = cur[i + 1];
            bool ab = better(a, b);
            int w = ab ? a : b;
            int l = ab ? b : a;
            addVictim(w, l);
            nxt.push_back(w);
        }
        if (i < cur.size()) nxt.push_back(cur[i]);
        cur.swap(nxt);
    }

    int M = cur[0];
    vector<int> S;
    S.reserve(kk);
    S.push_back(M);

    long long left = kk - 1; // number of further extractions needed
    if (left > 0) {
        vector<int> L; // candidate frontier elements, descending in internal order
        L.reserve(kk + 2);

        auto arrive = [&](int x) {
            if (left == 0) return;
            if ((long long)L.size() < left) {
                int lo = 0, hi = (int)L.size();
                while (lo < hi) {
                    int mid = (lo + hi) >> 1;
                    if (better(x, L[mid])) hi = mid; else lo = mid + 1;
                }
                L.insert(L.begin() + lo, x);
            } else {
                if (!better(x, L.back())) return; // provably outside the answer
                int lo = 0, hi = (int)L.size() - 1;
                while (lo < hi) {
                    int mid = (lo + hi) >> 1;
                    if (better(x, L[mid])) hi = mid; else lo = mid + 1;
                }
                L.insert(L.begin() + lo, x);
                L.pop_back();
            }
        };
        auto processVictims = [&](int p) {
            for (int e = head[p]; e != -1; e = vnext[e]) arrive(vto[e]);
        };

        processVictims(M);
        while (left > 0) {
            int p = L[0];
            L.erase(L.begin());
            S.push_back(p);
            left--;
            if (left > 0) processVictims(p);
        }
    }

    if (!revMode) {
        printf("!");
        for (int x : S) printf(" %d", x);
        printf("\n");
    } else {
        vector<char> inS(N + 1, 0);
        for (int x : S) inS[x] = 1;
        printf("!");
        for (int i = 1; i <= N; i++)
            if (!inS[i]) printf(" %d", i);
        printf("\n");
    }
    fflush(stdout);
    return 0;
}
