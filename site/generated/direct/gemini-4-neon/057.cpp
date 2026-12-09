#include <algorithm>
#include <cstdio>
#include <cstring>

using namespace std;

namespace {

constexpr int MOD = 998244353;
constexpr int MAXN = 1000005;

// Fast buffered input
struct FastScanner {
    static constexpr int BUF_SIZE = 1 << 20;
    char buf[BUF_SIZE];
    int idx = 0, len = 0;

    inline char next_char() {
        if (idx >= len) {
            len = static_cast<int>(fread(buf, 1, BUF_SIZE, stdin));
            idx = 0;
            if (len == 0) return EOF;
        }
        return buf[idx++];
    }

    inline int next_int() {
        char c = next_char();
        while (c <= ' ') {
            if (c == EOF) return 0;
            c = next_char();
        }
        int x = 0;
        while (c > ' ') {
            x = x * 10 + (c - '0');
            c = next_char();
        }
        return x;
    }
} scanner;

int fact[MAXN], invfact[MAXN];
int p[MAXN], ht[MAXN], head[MAXN], nxt[MAXN];
int D_start[MAXN];
int D_buf[2 * MAXN];
int cnt[2 * MAXN];

int m_cur;
int inv_m_cur;
int total_ans;

long long mod_pow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

void precompute() {
    fact[0] = 1;
    for (int i = 1; i < MAXN; ++i) {
        fact[i] = static_cast<int>(1LL * fact[i - 1] * i % MOD);
    }
    invfact[MAXN - 1] = static_cast<int>(mod_pow(fact[MAXN - 1], MOD - 2));
    for (int i = MAXN - 1; i >= 1; --i) {
        invfact[i - 1] = static_cast<int>(1LL * invfact[i] * i % MOD);
    }
}

inline int choose_m(int x) {
    if (x < m_cur) return 0;
    return static_cast<int>(1LL * fact[x] * inv_m_cur % MOD * invfact[x - m_cur] % MOD);
}

void dfs(int u, int off, int cur_A) {
    for (int v = head[u]; v; v = nxt[v]) {
        int hv = ht[v];
        if (hv == 0) {
            // Leaf fast path: N(v, 1) = 1 (C(1, m) = 0 for m >= 2),
            // N(v, 2) = N(u, 1) - 1, and N(v, d) = N(u, d - 1) for d >= 3.
            int old_val = cnt[off + 1];
            int leaf_A = cur_A - choose_m(old_val);
            if (leaf_A < 0) leaf_A += MOD;
            leaf_A += choose_m(old_val - 1);
            if (leaf_A >= MOD) leaf_A -= MOD;
            total_ans += leaf_A;
            if (total_ans >= MOD) total_ans -= MOD;
            continue;
        }

        int v_off = off - 1;
        const int* dv = D_buf + D_start[v];

        // d = 0: N(v, 0) = 1
        cnt[v_off] = 1;

        // d = 1: N(v, 1) = N(u, 0) + D(v, 1) = 1 + dv[1]
        cnt[v_off + 1] += dv[1];
        int next_A = cur_A + choose_m(cnt[v_off + 1]);
        if (next_A >= MOD) next_A -= MOD;

        // d = 2 .. hv + 2: N(v, d) = N(u, d - 1) + D(v, d) - D(v, d - 2)
        for (int d = 2; d <= hv + 2; ++d) {
            int delta = (d <= hv ? dv[d] : 0) - dv[d - 2];
            if (delta != 0) {
                int old_val = cnt[v_off + d];
                int new_val = old_val + delta;
                cnt[v_off + d] = new_val;
                next_A -= choose_m(old_val);
                if (next_A < 0) next_A += MOD;
                next_A += choose_m(new_val);
                if (next_A >= MOD) next_A -= MOD;
            }
        }

        total_ans += next_A;
        if (total_ans >= MOD) total_ans -= MOD;

        dfs(v, v_off, next_A);

        // Undo modifications to restore cnt for u
        for (int d = 2; d <= hv + 2; ++d) {
            int delta = (d <= hv ? dv[d] : 0) - dv[d - 2];
            cnt[v_off + d] -= delta;
        }
        cnt[v_off + 1] -= dv[1];
        cnt[v_off] = 0;
    }
}

void solve() {
    int n = scanner.next_int();
    int k = scanner.next_int();

    for (int i = 2; i <= n; ++i) {
        p[i] = scanner.next_int();
    }

    if (k == 1) {
        printf("%d\n", n);
        return;
    }
    if (k == 2) {
        printf("%d\n", static_cast<int>(1LL * n * (n - 1) % MOD));
        return;
    }

    memset(head + 1, 0, n * sizeof(int));
    memset(ht + 1, 0, n * sizeof(int));

    for (int i = n; i >= 2; --i) {
        int pi = p[i];
        nxt[i] = head[pi];
        head[pi] = i;
        if (ht[i] + 1 > ht[pi]) {
            ht[pi] = ht[i] + 1;
        }
    }

    int total_D = 0;
    for (int i = 1; i <= n; ++i) {
        D_start[i] = total_D;
        total_D += ht[i] + 1;
    }

    memset(D_buf, 0, total_D * sizeof(int));
    for (int i = 1; i <= n; ++i) {
        D_buf[D_start[i]] = 1;
    }
    for (int i = n; i >= 2; --i) {
        const int* di = D_buf + D_start[i];
        int* dp = D_buf + D_start[p[i]] + 1;
        int hi = ht[i];
        for (int r = 0; r <= hi; ++r) {
            dp[r] += di[r];
        }
    }

    m_cur = k - 1;
    inv_m_cur = invfact[m_cur];

    int H = ht[1];
    memset(cnt, 0, (2 * H + 3) * sizeof(int));

    const int* d1 = D_buf + D_start[1];
    int root_A = 0;
    cnt[H] = d1[0];
    for (int d = 1; d <= H; ++d) {
        cnt[H + d] = d1[d];
        root_A += choose_m(d1[d]);
        if (root_A >= MOD) root_A -= MOD;
    }

    total_ans = root_A;
    dfs(1, H, root_A);

    printf("%d\n", total_ans);
}

}  // namespace

int main() {
    precompute();
    int t = scanner.next_int();
    while (t--) {
        solve();
    }
    return 0;
}
