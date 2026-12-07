#include <bits/stdc++.h>
using namespace std;

constexpr int MOD = 998244353;
constexpr int MAXN = 1'000'000;

int fact[MAXN + 1], invfact[MAXN + 1];

int mod_pow(int a, int e) {
    int result = 1;
    while (e > 0) {
        if (e & 1) result = 1LL * result * a % MOD;
        a = 1LL * a * a % MOD;
        e >>= 1;
    }
    return result;
}

struct FastInput {
    static constexpr int SIZE = 1 << 20;
    char buffer[SIZE];
    int pos = 0, len = 0;

    inline char getChar() {
        if (pos == len) {
            len = (int)fread(buffer, 1, SIZE, stdin);
            pos = 0;
            if (len == 0) return 0;
        }
        return buffer[pos++];
    }

    int nextInt() {
        char c;
        do {
            c = getChar();
        } while (c <= ' ');

        int x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return x;
    }
};

int main() {
    fact[0] = 1;
    for (int i = 1; i <= MAXN; ++i) {
        fact[i] = 1LL * fact[i - 1] * i % MOD;
    }
    invfact[MAXN] = mod_pow(fact[MAXN], MOD - 2);
    for (int i = MAXN; i >= 1; --i) {
        invfact[i - 1] = 1LL * invfact[i] * i % MOD;
    }

    FastInput input;
    int t = input.nextInt();

    string output;
    output.reserve(t * 16);

    while (t--) {
        int n = input.nextInt();
        int k = input.nextInt();

        vector<int> parent(n + 1);
        vector<int> children(n + 1, 0);
        vector<int> height(n + 1, 0);

        for (int v = 2; v <= n; ++v) {
            parent[v] = input.nextInt();
            ++children[parent[v]];
        }

        if (k == 1) {
            output += to_string(n);
            output.push_back('\n');
            continue;
        }

        if (k == 2) {
            int answer = 1LL * n * (n - 1) % MOD;
            output += to_string(answer);
            output.push_back('\n');
            continue;
        }

        int r = k - 1;

        // Heights. Parents have smaller indices.
        for (int v = n; v >= 2; --v) {
            int p = parent[v];
            height[p] = max(height[p], height[v] + 1);
        }

        vector<int> offH(n + 2), offF(n + 2);
        int totalH = 0, totalF = 0;

        for (int v = 1; v <= n; ++v) {
            offH[v] = totalH;
            totalH += height[v] + 1;

            offF[v] = totalF;
            totalF += height[v] + 2;
        }

        // H[v][d]: number of vertices in v's subtree at distance d from v.
        vector<int> H(totalH, 0);
        for (int v = 1; v <= n; ++v) {
            H[offH[v]] = 1;
        }

        for (int v = n; v >= 2; --v) {
            int p = parent[v];
            int* dst = H.data() + offH[p];
            const int* src = H.data() + offH[v];

            for (int d = 0; d <= height[v]; ++d) {
                dst[d + 1] += src[d];
            }
        }

        // choose[x] = C(x, r)
        vector<int> choose(n + 1, 0);
        for (int x = r; x <= n; ++x) {
            choose[x] = 1LL * fact[x] * invfact[r] % MOD
                      * invfact[x - r] % MOD;
        }

        // F[v][d]: number of all vertices at distance d from v.
        // B[v][d] = C(F[v][d], r).
        vector<int> F(totalF, 0), B(totalF, 0);
        vector<int> G(n + 1, 0);

        // Root: every vertex is in its subtree.
        int rootG = 0;
        for (int d = 1; d <= height[1]; ++d) {
            rootG += choose[H[offH[1] + d]];
            if (rootG >= MOD) rootG -= MOD;
        }
        G[1] = rootG;

        for (int d = 1; d <= height[1] + 1; ++d) {
            int x = (d <= height[1] ? H[offH[1] + d] : 0);
            F[offF[1] + d] = x;
            B[offF[1] + d] = choose[x];
        }

        for (int v = 2; v <= n; ++v) {
            int p = parent[v];
            int hv = height[v];

            int ohv = offH[v];
            int ofv = offF[v];
            int ofp = offF[p];

            int degree = children[v] + 1;
            int bDegree = choose[degree];

            int gv = G[p] + bDegree;
            if (gv >= MOD) gv -= MOD;

            F[ofv + 1] = degree;
            B[ofv + 1] = bDegree;

            for (int d = 2; d <= hv + 2; ++d) {
                // F_v[d] = H_v[d] + F_p[d-1] - H_v[d-2]
                int x = F[ofp + d - 1] - H[ohv + d - 2];
                if (d <= hv) {
                    x += H[ohv + d];
                }

                int bx = choose[x];
                int delta = bx - B[ofp + d - 1];
                if (delta < 0) delta += MOD;

                gv += delta;
                if (gv >= MOD) gv -= MOD;

                if (d <= hv + 1) {
                    F[ofv + d] = x;
                    B[ofv + d] = bx;
                }
            }

            G[v] = gv;
        }

        int answer = 0;
        for (int v = 1; v <= n; ++v) {
            answer += G[v];
            if (answer >= MOD) answer -= MOD;
        }

        output += to_string(answer);
        output.push_back('\n');
    }

    fwrite(output.data(), 1, output.size(), stdout);
    return 0;
}
