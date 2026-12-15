#include <bits/stdc++.h>
using namespace std;

static const int NEG = -1000000000;

// DP over positions with 3 states:
//   A: previous position is NOT absorbed (x-1 uncovered)
//   B: previous position is absorbed, no requirement on x
//   C: previous position is absorbed, AND position x MUST be absorbed
//
// We run the DP in the Lagrangian / penalty form: each interval absorbs L chars
// and costs 1 operation, so its weight is (L - lambda) for lambda = 0..4.
// The optimal value h(lambda) = max ( absorbed - lambda * ops ).
// Since g(k) (max absorbed with at most k ops) is concave with integer slopes in
// {0,...,5}, g(K) = min_{lambda=0..5} ( h(lambda) + lambda * K ), where h(5)=0.

int main() {
    // Fast input
    static char buf[(1 << 25) + 1];
    size_t len = fread(buf, 1, sizeof(buf), stdin);
    buf[len] = 0;
    char* p = buf;

    auto readInt = [&]() -> int {
        while (*p && (*p < '0' || *p > '9') && *p != '-') ++p;
        int sign = 1;
        if (*p == '-') { sign = -1; ++p; }
        int x = 0;
        while (*p >= '0' && *p <= '9') { x = x * 10 + (*p - '0'); ++p; }
        return x * sign;
    };

    int T = readInt();
    string out;
    out.reserve(T * 10);

    // ring buffer of size 8 for forward transitions (max jump 5)
    static int A[8][5], B[8][5], C[8][5];

    for (int tc = 0; tc < T; ++tc) {
        // read string token
        while (*p && (*p < 'a' || *p > 'z')) ++p;
        char* st = p;
        while (*p >= 'a' && *p <= 'z') ++p;
        int n = (int)(p - st);
        string S(st, n);
        int K = readInt();

        if (n < 3) {
            out += "0\n";
            continue;
        }

        for (int i = 0; i < 8; ++i)
            for (int l = 0; l < 5; ++l)
                A[i][l] = B[i][l] = C[i][l] = NEG;
        for (int l = 0; l < 5; ++l) A[0][l] = 0;

        const char* s = S.data();

        for (int x = 0; x < n; ++x) {
            int slot = x & 7;
            int a[5], b[5], c[5];
            for (int l = 0; l < 5; ++l) { a[l] = A[slot][l]; b[l] = B[slot][l]; c[l] = C[slot][l]; }
            for (int l = 0; l < 5; ++l) { A[slot][l] = B[slot][l] = C[slot][l] = NEG; }

            // Option: leave position x unabsorbed (allowed from A and B)
            {
                int t = (x + 1) & 7;
                for (int l = 0; l < 5; ++l) {
                    int v = a[l] > b[l] ? a[l] : b[l];
                    if (v > A[t][l]) A[t][l] = v;
                }
            }

            // helper lambda to place an interval [x, x+L-1] with target letter d
            auto place = [&](int L, char d) {
                bool leftReq = (x > 0 && s[x - 1] == d);
                int y = x + L; // right neighbor index (== x + L)
                bool rightReq = (y < n && s[y] == d);
                int t = y & 7;
                int (*dst)[5] = rightReq ? C : B;
                if (leftReq) {
                    for (int l = 0; l < 5; ++l) {
                        int v = b[l] + (L - l);
                        if (v > dst[t][l]) dst[t][l] = v;
                    }
                } else {
                    for (int l = 0; l < 5; ++l) {
                        int v = a[l] > b[l] ? a[l] : b[l];
                        if (c[l] > v) v = c[l];
                        v += (L - l);
                        if (v > dst[t][l]) dst[t][l] = v;
                    }
                }
            };

            char s0 = s[x];
            // L = 3
            if (x + 2 < n) {
                char s1 = s[x + 1], s2 = s[x + 2];
                if (s0 == s1) place(3, s0);
                else if (s0 == s2) place(3, s0);
                else if (s1 == s2) place(3, s1);
            }
            // L = 4
            if (x + 3 < n) {
                char s1 = s[x + 1], s2 = s[x + 2], s3 = s[x + 3];
                if (s0 == s1 && s1 == s3) place(4, s0);
                else if (s0 == s2 && s2 == s3) place(4, s0);
            }
            // L = 5
            if (x + 4 < n) {
                char s1 = s[x + 1], s3 = s[x + 3], s4 = s[x + 4];
                if (s0 == s1 && s0 == s3 && s0 == s4) place(5, s0);
            }
        }

        int slot = n & 7;
        long long ans = (long long)5 * K;
        for (int l = 0; l < 5; ++l) {
            int h = A[slot][l];
            if (B[slot][l] > h) h = B[slot][l];
            if (C[slot][l] > h) h = C[slot][l];
            long long cand = (long long)h + (long long)l * K;
            if (cand < ans) ans = cand;
        }
        if (ans < 0) ans = 0;
        out += to_string(ans);
        out += '\n';
    }
    fwrite(out.data(), 1, out.size(), stdout);
    return 0;
}
