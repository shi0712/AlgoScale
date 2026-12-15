#include <bits/stdc++.h>
using namespace std;

static constexpr int MAXW = 4; // 200 bits fit in 4 uint64_t words
static constexpr int SCAN_THRESH = 8;

struct Solver {
    int n;
    array<uint64_t, MAXW> curA{};
    int fA = 0;
    vector<int> deg;
    vector<int> U;
    vector<int> newVerts;

    explicit Solver(int n_) : n(n_) {
        deg.assign(n, -1);
        curA.fill(0);
    }

    static inline void setBit(array<uint64_t, MAXW>& m, int v) {
        m[v >> 6] |= (uint64_t(1) << (v & 63));
    }
    static inline bool getBit(const array<uint64_t, MAXW>& m, int v) {
        return (m[v >> 6] >> (v & 63)) & 1ULL;
    }
    inline array<uint64_t, MAXW> makeMask(int l, int r) const {
        array<uint64_t, MAXW> m{};
        for (int i = l; i < r; ++i) setBit(m, U[i]);
        return m;
    }

    int query(const array<uint64_t, MAXW>& m) {
        string s(n, '0');
        for (int i = 0; i < n; ++i) {
            if ((m[i >> 6] >> (i & 63)) & 1ULL) s[i] = '1';
        }
        cout << "? " << s << '\n';
        cout.flush();
        int x;
        if (!(cin >> x)) exit(0);
        return x;
    }

    // Tests whether there is an H-edge (distance <= 2 in G) between curA and
    // the block U[l..r). Equivalent to
    // f(curA) + f(block) - f(curA union block) > 0.
    bool cross(int l, int r) {
        if (r - l == 1) {
            int v = U[l];
            array<uint64_t, MAXW> bm{};
            setBit(bm, v);
            if (deg[v] == -1) deg[v] = query(bm);
            array<uint64_t, MAXW> am = curA;
            for (int w = 0; w < MAXW; ++w) am[w] |= bm[w];
            int fAB = query(am);
            return fA + deg[v] - fAB > 0;
        } else {
            auto bm = makeMask(l, r);
            int fB = query(bm);
            array<uint64_t, MAXW> am = curA;
            for (int w = 0; w < MAXW; ++w) am[w] |= bm[w];
            int fAB = query(am);
            return fA + fB - fAB > 0;
        }
    }

    // Collects all vertices v in U[l..r) that have an H-edge to curA.
    void collect(int l, int r, bool posKnown) {
        if (!posKnown) {
            if (!cross(l, r)) return;
            posKnown = true;
        }
        if (r - l <= SCAN_THRESH) {
            bool any = false;
            for (int i = l; i < r; ++i) {
                if (posKnown && i == r - 1 && !any) {
                    newVerts.push_back(U[i]);
                    any = true;
                } else if (cross(i, i + 1)) {
                    newVerts.push_back(U[i]);
                    any = true;
                }
            }
            return;
        }
        int mid = (l + r) >> 1;
        bool lp = cross(l, mid);
        if (lp) {
            bool rp = cross(mid, r);
            collect(l, mid, true);
            if (rp) collect(mid, r, true);
        } else {
            // The parent block was known positive, so the right half is positive.
            collect(mid, r, true);
        }
    }

    int solve() {
        if (n <= 1) return 1;

        setBit(curA, 0);
        fA = query(curA); // degree of vertex 0
        if (fA == 0) return 0;
        if (fA == n - 1) return 1;

        int aSize = 1;
        while (true) {
            if (aSize == n) return 1;
            if (fA == 0) return 0;
            // Every vertex outside A is directly adjacent to A.
            if (fA == n - aSize) return 1;

            U.clear();
            for (int v = 0; v < n; ++v) {
                if (!getBit(curA, v)) U.push_back(v);
            }
            newVerts.clear();

            // fA > 0 implies a G-edge from A to U, hence an H-edge to U.
            collect(0, (int)U.size(), true);

            if (newVerts.empty()) return 0; // safety fallback
            for (int v : newVerts) setBit(curA, v);
            aSize += (int)newVerts.size();
            if (aSize == n) return 1;
            fA = query(curA);
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    Solver solver(n);
    int ans = solver.solve();
    cout << "! " << ans << '\n';
    cout.flush();
    return 0;
}
