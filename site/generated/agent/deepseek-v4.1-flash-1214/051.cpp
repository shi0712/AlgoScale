#include <bits/stdc++.h>
using namespace std;
static const int MOD = 1000000007;

static inline int addmod(int a, int b) {
    int s = a + b;
    s -= (s >= MOD) ? MOD : 0;
    return s;
}

int main() {
    int n, Q;
    if (scanf("%d %d", &n, &Q) != 2) return 0;
    static char sbuf[2005];
    if (scanf("%s", sbuf) != 1) return 0;
    string s(sbuf);

    int m = 0;
    for (char ch : s) if (ch == '?') m++;

    int W = m + 2;
    size_t SZ = (size_t)W * W;
    vector<int> A(SZ, 0), B(SZ, 0), C(SZ, 0);
    vector<int> nA(SZ, 0), nB(SZ, 0), nC(SZ, 0);

    const int inv2 = (MOD + 1) / 2;
    A[0] = B[0] = C[0] = inv2;

    int *P[3] = {A.data(), B.data(), C.data()};
    int *NP[3] = {nA.data(), nB.data(), nC.data()};
    int q = 0; // number of '?' processed so far

    for (int t = 0; t < n; t++) {
        char ch = s[t];
        if (ch == '?') {
            int qn = q + 1;
            int *pa = P[0], *pb = P[1], *pc = P[2];
            int *na = NP[0], *nb = NP[1], *nc = NP[2];
            for (int i = 0; i <= qn; i++) {
                int jmax = qn - i;
                int rowN = i * W;
                if (i >= 1) {
                    int rowP = (i - 1) * W;
                    for (int j = 0; j <= jmax; j++)
                        na[rowN + j] = addmod(pb[rowP + j], pc[rowP + j]);
                } else {
                    for (int j = 0; j <= jmax; j++) na[rowN + j] = 0;
                }
                nb[rowN] = 0;
                if (i <= q) {
                    for (int j = 1; j <= jmax; j++)
                        nb[rowN + j] = addmod(pa[rowN + j - 1], pc[rowN + j - 1]);
                    for (int j = 0; j < jmax; j++)
                        nc[rowN + j] = addmod(pa[rowN + j], pb[rowN + j]);
                    nc[rowN + jmax] = 0;
                } else {
                    nc[rowN] = 0;
                }
            }
            swap(pa, na); swap(pb, nb); swap(pc, nc);
            P[0] = pa; P[1] = pb; P[2] = pc;
            NP[0] = na; NP[1] = nb; NP[2] = nc;
            q = qn;
        } else {
            int col = (ch == 'a') ? 0 : (ch == 'b' ? 1 : 2);
            int o1 = (col + 1) % 3, o2 = (col + 2) % 3;
            int *ps1 = P[o1], *ps2 = P[o2];
            int *dst = NP[col];
            int *z1 = NP[o1], *z2 = NP[o2];
            for (int i = 0; i <= q; i++) {
                int jmax = q - i;
                int rowN = i * W;
                for (int j = 0; j <= jmax; j++) {
                    dst[rowN + j] = addmod(ps1[rowN + j], ps2[rowN + j]);
                    z1[rowN + j] = 0;
                    z2[rowN + j] = 0;
                }
            }
            // new arrays: P[col] = dst, others zeroed
            int *np0 = NP[0], *np1 = NP[1], *np2 = NP[2];
            swap(P[0], np0); swap(P[1], np1); swap(P[2], np2);
            NP[0] = np0; NP[1] = np1; NP[2] = np2;
        }
    }

    // F[i][j] = total ways with i a's, j b's among '?'
    int M2 = m + 2;
    vector<int> Sf((size_t)(m + 1) * M2, 0);
    for (int i = 0; i <= m; i++) {
        int row = i * W;
        long long run = 0;
        int jmax = m - i;
        for (int j = 0; j < M2; j++) {
            if (j <= jmax) {
                int v = addmod(addmod(P[0][row + j], P[1][row + j]), P[2][row + j]);
                run += v;
                if (run >= MOD) run -= MOD;
            }
            Sf[(size_t)i * M2 + j] = (int)run;
        }
    }
    // P2[x][y] = sum_{i<=x} Sf[i][y]
    vector<int> P2((size_t)(m + 1) * M2, 0);
    for (int x = 0; x <= m; x++) {
        for (int y = 0; y < M2; y++) {
            int v = Sf[(size_t)x * M2 + y];
            if (x > 0) v = addmod(v, P2[(size_t)(x - 1) * M2 + y]);
            P2[(size_t)x * M2 + y] = v;
        }
    }
    // H[x][c] = sum_{i<=x} Sf[i][c-i], c in 0..m-1
    vector<int> H((size_t)(m + 1) * M2, 0);
    for (int x = 0; x <= m; x++) {
        for (int c = 0; c <= m; c++) {
            int v = 0;
            if (x > 0) v = H[(size_t)(x - 1) * M2 + c];
            int j = c - x;
            if (j >= 0 && j < M2) v = addmod(v, Sf[(size_t)x * M2 + j]);
            H[(size_t)x * M2 + c] = v;
        }
    }

    // Queries
    string out;
    out.reserve((size_t)Q * 12);
    char tmp[16];
    for (int qi = 0; qi < Q; qi++) {
        int x, y, z;
        if (scanf("%d %d %d", &x, &y, &z) != 3) break;
        if (x > m) x = m;
        if (y > m) y = m;
        int ans = P2[(size_t)x * M2 + y];
        int c = m - z - 1;
        if (c >= 0) {
            int t = c - y;
            if (t < 0) {
                ans -= H[(size_t)x * M2 + c];
            } else {
                int tm = (t > m) ? m : t;
                int xm = (t < x) ? t : x;
                ans -= P2[(size_t)xm * M2 + y];
                ans -= H[(size_t)x * M2 + c];
                ans += H[(size_t)tm * M2 + c];
            }
            ans %= MOD;
            if (ans < 0) ans += MOD;
        }
        int len = sprintf(tmp, "%d\n", ans);
        out.append(tmp, len);
    }
    fwrite(out.data(), 1, out.size(), stdout);
    return 0;
}
