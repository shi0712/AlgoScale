#include <bits/stdc++.h>
using namespace std;

/*
    Median Replacement

    For a fixed sequence a, consider a threshold x and replace each a_i by
    h_i = [a_i >= x].  An operation replaces an odd-length segment by its
    majority bit.  All ones can be obtained iff some length-3 window contains
    at least two ones, i.e. iff there are two positions at distance <= 2 with
    a_i >= x.  Therefore

        value(a) = max_{|i-j|<=2} min(a_i, a_j).

    For a threshold x, let F(x) be the number of sequences with value < x,
    equivalently those for which the set {i : a_i >= x} has pairwise distances
    at least 3.  Then

        sum value(a) = sum_{x=1}^{max r_i} (Total - F(x)).

    F(x) is non-trivial only for value(l)+1 <= x <= value(r).
    On every interval between consecutive breakpoints l_i+1 and r_i+2, each
    position is in one of three phases:
        H (x <= l_i)            : c_i = len_i,   d_i = 0
        M (l_i < x <= r_i+1)    : c_i = r_i+1-x, d_i = x-l_i
        L (x > r_i+1)           : c_i = 0,       d_i = len_i
    where c_i counts values >= x and d_i counts values < x.
    The transfer matrix chain computing F(x) has affine entries in x, so F is
    a polynomial of degree <= n on each such interval.

    We maintain the segment-tree product of the 3x3 transfer matrices evaluated
    at the n+1 fixed points x = 0,1,...,n.  Point updates are simple pointwise
    matrix multiplications.  For each interval [lo,hi], summing the polynomial
    from its values at 0..n is done in O(n) with precomputed/discrete
    antiderivatives of Lagrange basis polynomials.
*/

static const uint32_t MOD = 1000000007u;

struct Solver {
    int n;
    int P;  // evaluation points j = 0..n, count n+1
    int N;  // n+1, interpolation nodes for the discrete antiderivative Q_j

    vector<int> l, r;
    vector<uint32_t> lmod, rmod, lenmod; // 1-indexed
    vector<int> phase;                   // 0=H, 1=M, 2=L

    vector<int> lc, rc, nl, nr, leafPos;
    vector<long long> off;
    unique_ptr<uint32_t[]> pool;
    long long nextOff = 0;

    vector<uint32_t> invfact, Acoef;
    vector<uint32_t> pref, suff, tail, Qcur, Qnext;

    // Dense matrix layout: m[(row*3 + col)*P + j]
    inline uint32_t* mat(int id) { return pool.get() + off[id]; }

    inline void getCD(int pos, int j, uint32_t &c, uint32_t &d) const {
        int ph = phase[pos];
        if (ph == 0) {
            c = lenmod[pos];
            d = 0;
        } else if (ph == 1) {
            long long cc = (long long)rmod[pos] - j;
            if (cc < 0) cc += MOD;
            long long dd = (long long)j - (long long)lmod[pos];
            if (dd < 0) dd += MOD;
            c = (uint32_t)cc;
            d = (uint32_t)dd;
        } else {
            c = 0;
            d = lenmod[pos];
        }
    }

    // O = R * L  (matrices are evaluated pointwise at j = 0..n)
    void mulNodes(int outId, int LId, int RId) {
        uint32_t *O = mat(outId);
        bool Lleaf = (leafPos[LId] >= 0);
        bool Rleaf = (leafPos[RId] >= 0);
        const int P_ = P;

        if (!Lleaf && !Rleaf) {
            const uint32_t *A = mat(LId); // left
            const uint32_t *B = mat(RId); // right
            for (int j = 0; j < P_; ++j) {
                uint64_t a00 = A[0*P_+j], a01 = A[1*P_+j], a02 = A[2*P_+j];
                uint64_t a10 = A[3*P_+j], a11 = A[4*P_+j], a12 = A[5*P_+j];
                uint64_t a20 = A[6*P_+j], a21 = A[7*P_+j], a22 = A[8*P_+j];
                uint64_t b00 = B[0*P_+j], b01 = B[1*P_+j], b02 = B[2*P_+j];
                uint64_t b10 = B[3*P_+j], b11 = B[4*P_+j], b12 = B[5*P_+j];
                uint64_t b20 = B[6*P_+j], b21 = B[7*P_+j], b22 = B[8*P_+j];
                O[0*P_+j] = (uint32_t)((b00*a00 + b01*a10 + b02*a20) % MOD);
                O[1*P_+j] = (uint32_t)((b00*a01 + b01*a11 + b02*a21) % MOD);
                O[2*P_+j] = (uint32_t)((b00*a02 + b01*a12 + b02*a22) % MOD);
                O[3*P_+j] = (uint32_t)((b10*a00 + b11*a10 + b12*a20) % MOD);
                O[4*P_+j] = (uint32_t)((b10*a01 + b11*a11 + b12*a21) % MOD);
                O[5*P_+j] = (uint32_t)((b10*a02 + b11*a12 + b12*a22) % MOD);
                O[6*P_+j] = (uint32_t)((b20*a00 + b21*a10 + b22*a20) % MOD);
                O[7*P_+j] = (uint32_t)((b20*a01 + b21*a11 + b22*a21) % MOD);
                O[8*P_+j] = (uint32_t)((b20*a02 + b21*a12 + b22*a22) % MOD);
            }
        } else if (Lleaf && Rleaf) {
            int pl = leafPos[LId], pr = leafPos[RId];
            for (int j = 0; j < P_; ++j) {
                uint32_t cL, dL, cR, dR;
                getCD(pl, j, cL, dL);
                getCD(pr, j, cR, dR);
                // Leaf matrix is [[0,0,c],[d,0,0],[0,d,d]]
                uint64_t t1 = (uint64_t)cR * dL % MOD;
                uint64_t t2 = (uint64_t)dR * cL % MOD;
                uint64_t t3 = (uint64_t)dL * dR % MOD;
                O[0*P_+j] = 0;
                O[1*P_+j] = (uint32_t)t1;
                O[2*P_+j] = (uint32_t)t1;
                O[3*P_+j] = 0;
                O[4*P_+j] = 0;
                O[5*P_+j] = (uint32_t)t2;
                O[6*P_+j] = (uint32_t)t3;
                O[7*P_+j] = (uint32_t)t3;
                O[8*P_+j] = (uint32_t)t3;
            }
        } else if (Lleaf) {
            // O = B * M_L
            const uint32_t *B = mat(RId);
            int pl = leafPos[LId];
            for (int j = 0; j < P_; ++j) {
                uint32_t c, d;
                getCD(pl, j, c, d);
                for (int i = 0; i < 3; ++i) {
                    uint64_t b0 = B[(i*3+0)*P_+j];
                    uint64_t b1 = B[(i*3+1)*P_+j];
                    uint64_t b2 = B[(i*3+2)*P_+j];
                    O[(i*3+0)*P_+j] = (uint32_t)(b1 * d % MOD);
                    O[(i*3+1)*P_+j] = (uint32_t)(b2 * d % MOD);
                    O[(i*3+2)*P_+j] = (uint32_t)((b0 * c + b2 * d) % MOD);
                }
            }
        } else {
            // O = M_R * A
            const uint32_t *A = mat(LId);
            int pr = leafPos[RId];
            for (int j = 0; j < P_; ++j) {
                uint32_t c, d;
                getCD(pr, j, c, d);
                for (int k = 0; k < 3; ++k) {
                    uint64_t a0 = A[(0*3+k)*P_+j];
                    uint64_t a1 = A[(1*3+k)*P_+j];
                    uint64_t a2 = A[(2*3+k)*P_+j];
                    O[(0*3+k)*P_+j] = (uint32_t)(a2 * c % MOD);
                    O[(1*3+k)*P_+j] = (uint32_t)(a0 * d % MOD);
                    O[(2*3+k)*P_+j] = (uint32_t)(((a1 + a2) % MOD) * d % MOD);
                }
            }
        }
    }

    void updatePos(int id, int pos) {
        if (leafPos[id] >= 0) return;
        int mid = (nl[id] + nr[id]) >> 1;
        if (pos <= mid) updatePos(lc[id], pos);
        else updatePos(rc[id], pos);
        if (id != 0) mulNodes(id, lc[id], rc[id]); // root is id 0, not stored
    }

    // Compute Q_j(T) = sum_{x=0}^{T-1} L_j(x), j=0..n, where L_j are the
    // Lagrange basis polynomials at nodes 0..n.
    void computeQ(uint32_t T, vector<uint32_t> &out) {
        int NN = N;
        pref[0] = 1;
        for (int t = 0; t <= NN; ++t) {
            long long f = (long long)T - t;
            if (f < 0) f += MOD;
            pref[t+1] = (uint32_t)((uint64_t)pref[t] * (uint32_t)f % MOD);
        }
        suff[NN+1] = 1;
        for (int t = NN; t >= 0; --t) {
            long long f = (long long)T - t;
            if (f < 0) f += MOD;
            suff[t] = (uint32_t)((uint64_t)suff[t+1] * (uint32_t)f % MOD);
        }
        tail[NN+1] = 0;
        for (int t = NN; t >= 0; --t) {
            uint64_t V = (uint64_t)pref[t] * suff[t+1] % MOD * Acoef[t] % MOD;
            tail[t] = (uint32_t)((tail[t+1] + V) % MOD);
        }
        // Q_j = tail[j+1]
        for (int j = 0; j <= n; ++j) out[j] = tail[j+1];
    }

    // returns sum_j F(j) * (Qnext[j] - Qcur[j])
    uint32_t sumOverInterval() {
        int LId = lc[0], RId = rc[0];
        bool Lleaf = (leafPos[LId] >= 0);
        bool Rleaf = (leafPos[RId] >= 0);
        const uint32_t *Lm = Lleaf ? nullptr : mat(LId);
        const uint32_t *Rm = Rleaf ? nullptr : mat(RId);
        int pl = Lleaf ? leafPos[LId] : -1;
        int pr = Rleaf ? leafPos[RId] : -1;
        const int P_ = P;
        uint64_t res = 0;
        for (int j = 0; j <= n; ++j) {
            uint64_t y0, y1, y2; // third column of left product
            if (Lleaf) {
                uint32_t c, d;
                getCD(pl, j, c, d);
                y0 = c; y1 = 0; y2 = d;
            } else {
                y0 = Lm[2*P_+j]; y1 = Lm[5*P_+j]; y2 = Lm[8*P_+j];
            }
            uint64_t s0, s1, s2; // column sums of right product
            if (Rleaf) {
                uint32_t c, d;
                getCD(pr, j, c, d);
                s0 = d; s1 = d; s2 = (uint64_t)c + d;
            } else {
                s0 = (uint64_t)Rm[0*P_+j] + Rm[3*P_+j] + Rm[6*P_+j];
                s1 = (uint64_t)Rm[1*P_+j] + Rm[4*P_+j] + Rm[7*P_+j];
                s2 = (uint64_t)Rm[2*P_+j] + Rm[5*P_+j] + Rm[8*P_+j];
            }
            uint32_t F = (uint32_t)((y0*s0 + y1*s1 + y2*s2) % MOD);
            uint32_t w = Qnext[j] - Qcur[j];
            if (Qnext[j] < Qcur[j]) w += MOD;
            res += (uint64_t)F * w % MOD;
            if (res >= (1ULL << 62)) res %= MOD;
        }
        return (uint32_t)(res % MOD);
    }

    static uint32_t modpow(uint64_t a, uint64_t e) {
        uint64_t res = 1;
        while (e) {
            if (e & 1) res = res * a % MOD;
            a = a * a % MOD;
            e >>= 1;
        }
        return (uint32_t)res;
    }

    uint32_t solveCase(int n_, vector<int> l_, vector<int> r_) {
        n = n_; l = move(l_); r = move(r_);
        P = n + 1;
        N = n + 1;

        lmod.assign(n+1, 0); rmod.assign(n+1, 0); lenmod.assign(n+1, 0);
        phase.assign(n+1, 0);

        uint32_t total = 1;
        for (int i = 1; i <= n; ++i) {
            lmod[i] = (uint32_t)(l[i] % (int)MOD);
            rmod[i] = (uint32_t)(((long long)r[i] + 1) % MOD);
            uint32_t len = (uint32_t)((long long)r[i] - l[i] + 1);
            lenmod[i] = len % MOD;
            total = (uint32_t)((uint64_t)total * lenmod[i] % MOD);
        }

        int vL = 0, vR = 0;
        for (int i = 1; i <= n; ++i) {
            for (int j = i + 1; j <= n && j <= i + 2; ++j) {
                vL = max(vL, min(l[i], l[j]));
                vR = max(vR, min(r[i], r[j]));
            }
        }

        uint32_t ans = (uint32_t)((uint64_t)(vL % (int)MOD) * total % MOD);
        int A = vL + 1;
        int B = vR;
        if (A > B) return ans;

        // factorials and Lagrange denominators at nodes 0..N
        int maxF = N + 2;
        vector<uint32_t> fact(maxF + 1), invfactL(maxF + 1);
        fact[0] = 1;
        for (int i = 1; i <= maxF; ++i)
            fact[i] = (uint32_t)((uint64_t)fact[i-1] * i % MOD);
        invfactL[maxF] = modpow(fact[maxF], MOD - 2);
        for (int i = maxF; i > 0; --i)
            invfactL[i-1] = (uint32_t)((uint64_t)invfactL[i] * i % MOD);
        invfact = invfactL;
        Acoef.assign(N + 1, 0);
        for (int t = 0; t <= N; ++t) {
            uint32_t v = (uint32_t)((uint64_t)invfact[t] * invfact[N-t] % MOD);
            if ((N - t) & 1) v = v ? MOD - v : 0;
            Acoef[t] = v;
        }
        pref.assign(N + 2, 0); suff.assign(N + 2, 0); tail.assign(N + 2, 0);
        Qcur.assign(n + 1, 0); Qnext.assign(n + 1, 0);

        // phases at x = A
        for (int i = 1; i <= n; ++i) {
            if (A <= l[i]) phase[i] = 0;
            else if (A <= r[i] + 1) phase[i] = 1;
            else phase[i] = 2;
        }

        int maxNodes = 4 * n + 10;
        lc.assign(maxNodes, -1); rc.assign(maxNodes, -1);
        nl.assign(maxNodes, 0); nr.assign(maxNodes, 0);
        leafPos.assign(maxNodes, -1); off.assign(maxNodes, -1);

        // A full binary tree with n leaves has n-1 internal nodes;
        // the root (id 0) does not need a stored dense matrix.
        long long numInternalNonRoot = max(0, n - 2);
        size_t poolSz = (size_t)numInternalNonRoot * 9ULL * P;
        pool.reset(new uint32_t[poolSz]);
        nextOff = 0;

        int nodeCnt = 0;
        function<int(int,int)> buildRec = [&](int L, int R) -> int {
            int id = nodeCnt++;
            nl[id] = L; nr[id] = R;
            if (L == R) {
                leafPos[id] = L;
                return id;
            }
            int mid = (L + R) >> 1;
            int a = buildRec(L, mid);
            int b = buildRec(mid + 1, R);
            lc[id] = a; rc[id] = b;
            if (id != 0) {
                off[id] = nextOff;
                nextOff += 9LL * P;
                mulNodes(id, a, b);
            }
            return id;
        };
        buildRec(1, n);

        struct Ev { int p, pos, newph; };
        vector<Ev> evs;
        evs.reserve(2 * n);
        for (int i = 1; i <= n; ++i) {
            long long p1 = (long long)l[i] + 1; // H -> M
            if (p1 > A && p1 <= B) evs.push_back({(int)p1, i, 1});
            long long p2 = (long long)r[i] + 2; // M -> L
            if (p2 > A && p2 <= B) evs.push_back({(int)p2, i, 2});
        }
        sort(evs.begin(), evs.end(), [](const Ev &a, const Ev &b) {
            return a.p < b.p;
        });

        computeQ((uint32_t)A, Qcur);
        int cur = A;
        size_t ei = 0;
        while (ei < evs.size()) {
            int p = evs[ei].p;
            computeQ((uint32_t)p, Qnext);
            uint32_t sumF = sumOverInterval();
            uint32_t cnt = (uint32_t)((long long)p - cur);
            ans = (uint32_t)((ans + (uint64_t)cnt * total % MOD + MOD - sumF) % MOD);

            while (ei < evs.size() && evs[ei].p == p) {
                int pos = evs[ei].pos;
                phase[pos] = evs[ei].newph;
                updatePos(0, pos);
                ++ei;
            }
            Qcur.swap(Qnext);
            cur = p;
        }
        if (cur <= B) {
            computeQ((uint32_t)(B + 1), Qnext);
            uint32_t sumF = sumOverInterval();
            uint32_t cnt = (uint32_t)((long long)B + 1 - cur);
            ans = (uint32_t)((ans + (uint64_t)cnt * total % MOD + MOD - sumF) % MOD);
        }
        return ans;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int T;
    if (!(cin >> T)) return 0;
    while (T--) {
        int n; cin >> n;
        vector<int> l(n + 1), r(n + 1);
        for (int i = 1; i <= n; ++i) cin >> l[i];
        for (int i = 1; i <= n; ++i) cin >> r[i];
        Solver s;
        cout << s.solveCase(n, l, r) << '\n';
    }
    return 0;
}
