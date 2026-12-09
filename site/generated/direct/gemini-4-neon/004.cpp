#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <utility>

namespace {

constexpr int MAXN = 500005;

struct FastInput {
    static constexpr size_t BUF_SIZE = 1 << 20;
    char buf[BUF_SIZE];
    size_t idx = 0, size = 0;

    inline char nextChar() {
        if (idx >= size) {
            size = std::fread(buf, 1, BUF_SIZE, stdin);
            idx = 0;
            if (size == 0) return 0;
        }
        return buf[idx++];
    }

    inline int readInt() {
        char c = nextChar();
        while (c <= ' ') {
            if (!c) return 0;
            c = nextChar();
        }
        int x = 0;
        while (c > ' ') {
            x = x * 10 + (c - '0');
            c = nextChar();
        }
        return x;
    }
} fin;

// Original tree arrays
int par[MAXN];
int orig_d[MAXN];
int orig_ht[MAXN];
int orig_sz[MAXN];
int orig_e[MAXN];
int long_ch[MAXN];
int orig_leaf_cnt[MAXN];
int l_cnt[MAXN];
int l_start[MAXN + 1];
int l_cur[MAXN];
int l_child[MAXN];

int dfn[MAXN];
int order[MAXN];
int stk[MAXN];

// Relabeled (long-chain DFS order) arrays
int d[MAXN];
int ht[MAXN];
int sz[MAXN];
int e[MAXN];
int leaf_cnt[MAXN];
int lc_start[MAXN];
int lc_end[MAXN];
int lc_list[MAXN];

// DP arrays
int f_buf[MAXN];
int f_next_buf[MAXN];
int g[MAXN];
int D[MAXN];
int add_off[MAXN];
int dp[MAXN];

void solve() {
    int n = fin.readInt();
    int m = fin.readInt();
    (void)m;

    par[1] = 0;
    orig_d[1] = 0;
    for (int i = 2; i <= n; ++i) {
        int p = fin.readInt();
        par[i] = p;
        orig_d[i] = orig_d[p] + 1;
    }

    for (int i = 1; i <= n; ++i) {
        orig_ht[i] = 0;
        orig_sz[i] = 1;
        orig_e[i] = 0;
        long_ch[i] = 0;
        orig_leaf_cnt[i] = 0;
        l_cnt[i] = 0;
    }

    for (int i = n; i >= 2; --i) {
        int p = par[i];
        orig_sz[p] += orig_sz[i];
        int cand_e = orig_sz[i] + orig_e[i];
        if (cand_e > orig_e[p]) orig_e[p] = cand_e;
        if (orig_ht[i] + 1 > orig_ht[p]) {
            orig_ht[p] = orig_ht[i] + 1;
            long_ch[p] = i;
        }
    }

    // Separate leaf light children (compressed into count) from non-leaf light children
    for (int i = 2; i <= n; ++i) {
        int p = par[i];
        if (i == long_ch[p]) continue;
        if (orig_ht[i] == 0) {
            ++orig_leaf_cnt[p];
        } else {
            ++l_cnt[p];
        }
    }

    l_start[1] = 0;
    for (int i = 1; i <= n; ++i) {
        l_cur[i] = l_start[i];
        l_start[i + 1] = l_start[i] + l_cnt[i];
    }
    for (int i = 2; i <= n; ++i) {
        int p = par[i];
        if (i != long_ch[p] && orig_ht[i] > 0) {
            l_child[l_cur[p]++] = i;
        }
    }

    // Iterative long-chain DFS so dfn[long_ch[u]] == dfn[u] + 1
    int n_rem = 0;
    int top = 0;
    stk[top++] = 1;
    while (top > 0) {
        int u = stk[--top];
        dfn[u] = ++n_rem;
        order[n_rem] = u;
        for (int idx = l_start[u]; idx < l_start[u + 1]; ++idx) {
            stk[top++] = l_child[idx];
        }
        if (long_ch[u]) {
            stk[top++] = long_ch[u];
        }
    }

    int lc_pos = 0;
    for (int u = 1; u <= n_rem; ++u) {
        int orig = order[u];
        d[u] = orig_d[orig];
        ht[u] = orig_ht[orig];
        sz[u] = orig_sz[orig];
        e[u] = orig_e[orig];
        leaf_cnt[u] = orig_leaf_cnt[orig];
        lc_start[u] = lc_pos;
        for (int idx = l_start[orig]; idx < l_start[orig + 1]; ++idx) {
            lc_list[lc_pos++] = dfn[l_child[idx]];
        }
        lc_end[u] = lc_pos;
    }

    int H = ht[1];
    int H_max = H / 2;
    if (H_max < 1) H_max = 1;

    int* f = f_buf;
    int* f_next = f_next_buf;
    int h_init = H_max + 1;
    for (int u = 1; u <= n_rem; ++u) {
        f_next[u] = h_init * sz[u] + e[u];
    }

    for (int h = H_max; h >= 2; --h) {
        const int min_d = h - 1;
        const int max_k = h - 2;
        for (int u = n_rem; u >= 1; --u) {
            if (d[u] < min_d) continue;
            const int hu = ht[u];
            if (hu == 0) {
                f[u] = h;
                g[u] = h;
                D[u] = 0;
                add_off[u] = 0;
                dp[u] = 0;
                continue;
            }

            const int c = u + 1;
            int S = h + g[c];
            int best_diff = f_next[c] - g[c];
            const int add_u = add_off[c] + D[c];

            const int lc = leaf_cnt[u];
            if (lc > 0) {
                S += lc * h;
                if (1 > best_diff) best_diff = 1;
                if (-add_u > dp[c]) dp[c] = -add_u;
            }

            const int st = lc_start[u];
            const int en = lc_end[u];
            if (st < en) {
                int* dst = dp + c;
                for (int idx = st; idx < en; ++idx) {
                    const int w = lc_list[idx];
                    const int gw = g[w];
                    S += gw;
                    const int diff = f_next[w] - gw;
                    if (diff > best_diff) best_diff = diff;

                    int len = ht[w];
                    if (len > max_k) len = max_k;
                    const int off = add_off[w] + D[w] - add_u;
                    const int* src = dp + w;
                    for (int k = 0; k <= len; ++k) {
                        const int val = src[k] + off;
                        if (val > dst[k]) dst[k] = val;
                    }
                }
            }

            const int f_u = S + best_diff;
            int g_u = S;
            if (hu >= h) {
                const int M = dp[u + h - 1] + add_u;
                if (M > 0) g_u += M;
            }
            const int D_u = S - g_u;
            f[u] = f_u;
            g[u] = g_u;
            D[u] = D_u;
            add_off[u] = add_u;
            dp[u] = (f_u - g_u) - D_u - add_u;
        }
        std::swap(f, f_next);
    }

    // Final layer h = 1 (g(u, 1) = f(u, 1))
    for (int u = n_rem; u >= 1; --u) {
        if (ht[u] == 0) {
            g[u] = 1;
            continue;
        }
        const int c = u + 1;
        int S = 1 + g[c] + leaf_cnt[u];
        int best_diff = f_next[c] - g[c];
        if (leaf_cnt[u] > 0 && 1 > best_diff) best_diff = 1;
        const int st = lc_start[u];
        const int en = lc_end[u];
        for (int idx = st; idx < en; ++idx) {
            const int w = lc_list[idx];
            const int gw = g[w];
            S += gw;
            const int diff = f_next[w] - gw;
            if (diff > best_diff) best_diff = diff;
        }
        g[u] = S + best_diff;
    }

    std::printf("%d\n", g[1]);
}

}  // namespace

int main() {
    int t = fin.readInt();
    while (t--) {
        solve();
    }
    return 0;
}
