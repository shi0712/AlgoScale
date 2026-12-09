#include <algorithm>
#include <array>
#include <bit>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

struct FastInput {
    static constexpr int BUF_SIZE = 1 << 20;
    char buf[BUF_SIZE];
    int idx = 0, len = 0;

    inline char nextChar() {
        if (idx >= len) {
            len = static_cast<int>(fread(buf, 1, BUF_SIZE, stdin));
            idx = 0;
            if (len == 0) return 0;
        }
        return buf[idx++];
    }

    inline int readInt() {
        char c = nextChar();
        while (c <= ' ' && c != 0) c = nextChar();
        int x = 0;
        while (c > ' ') {
            x = x * 10 + (c - '0');
            c = nextChar();
        }
        return x;
    }
};

static void radixSortEdges(std::vector<uint64_t>& a) {
    const int n = static_cast<int>(a.size());
    if (n <= 4096) {
        std::sort(a.begin(), a.end());
        return;
    }
    std::vector<uint64_t> tmp(n);
    int cnt[1024];

    auto pass = [&](const std::vector<uint64_t>& src, std::vector<uint64_t>& dst, int shift) {
        std::memset(cnt, 0, sizeof(cnt));
        for (int i = 0; i < n; ++i) {
            ++cnt[(src[i] >> shift) & 1023u];
        }
        int sum = 0;
        for (int b = 0; b < 1024; ++b) {
            int c = cnt[b];
            cnt[b] = sum;
            sum += c;
        }
        for (int i = 0; i < n; ++i) {
            uint64_t x = src[i];
            dst[cnt[(x >> shift) & 1023u]++] = x;
        }
    };

    pass(a, tmp, 34);
    pass(tmp, a, 44);
    pass(a, tmp, 54);
    a.swap(tmp);
}

struct KEdge {
    int w;
    uint8_t u, v;
};

struct IncEdge {
    uint8_t id;
    uint8_t other;
};

int main() {
    FastInput in;
    int n = in.readInt();
    int m = in.readInt();
    int k = in.readInt();

    std::vector<uint64_t> edges(m);
    for (int i = 0; i < m; ++i) {
        uint64_t u = static_cast<uint64_t>(in.readInt() - 1);
        uint64_t v = static_cast<uint64_t>(in.readInt() - 1);
        uint64_t w = static_cast<uint64_t>(in.readInt());
        edges[i] = (w << 34) | (u << 17) | v;
    }

    if (m > 1) {
        radixSortEdges(edges);
    }

    // Build MST T_0 and its Kruskal Reconstruction Tree (KRT)
    const int tot_nodes = 2 * n - 1;
    std::vector<int> dsu_par(n), dsu_sz(n, 1), comp_node(n);
    for (int i = 0; i < n; ++i) {
        dsu_par[i] = i;
        comp_node[i] = i;
    }

    auto find_dsu = [&](int x) {
        while (dsu_par[x] != x) {
            dsu_par[x] = dsu_par[dsu_par[x]];
            x = dsu_par[x];
        }
        return x;
    };

    std::vector<int> L(tot_nodes, 0), R(tot_nodes, INT_MAX);
    std::vector<int> ch0(tot_nodes, -1), ch1(tot_nodes, -1);

    int cur_node = n;
    long long mst0 = 0;
    for (int i = 0; i < m && cur_node < tot_nodes; ++i) {
        uint64_t e = edges[i];
        int u = static_cast<int>((e >> 17) & 131071u);
        int v = static_cast<int>(e & 131071u);
        int ru = find_dsu(u);
        int rv = find_dsu(v);
        if (ru == rv) continue;

        int w = static_cast<int>(e >> 34);
        mst0 += w;

        int p = cur_node++;
        int nu = comp_node[ru];
        int nv = comp_node[rv];
        ch0[p] = nu;
        ch1[p] = nv;
        L[p] = w;
        R[nu] = w;
        R[nv] = w;

        if (dsu_sz[ru] < dsu_sz[rv]) std::swap(ru, rv);
        dsu_par[rv] = ru;
        dsu_sz[ru] += dsu_sz[rv];
        comp_node[ru] = p;
    }
    R[tot_nodes - 1] = INT_MAX;

    // Free edge memory early
    {
        std::vector<uint64_t>().swap(edges);
    }

    if (k == 0) {
        std::printf("%lld\n", mst0);
        return 0;
    }

    // Read town activation costs and town-to-city road costs into KRT leaves
    int c[16];
    std::vector<std::array<int, 16>> d(tot_nodes);
    for (int j = 0; j < k; ++j) {
        c[j] = in.readInt();
        for (int i = 0; i < n; ++i) {
            d[i][j] = in.readInt();
        }
    }

    // Bottom-up pass over KRT to compute d(u, j), pairwise town distances D, and SOS contributions
    int D[16][16];
    for (int i = 0; i < k; ++i) {
        for (int j = 0; j < k; ++j) {
            D[i][j] = INT_MAX;
        }
    }

    const int full = (1 << k) - 1;
    std::vector<long long> dp(1 << k, 0);

    for (int u = 0; u < tot_nodes; ++u) {
        if (u >= n) {
            const auto& d0 = d[ch0[u]];
            const auto& d1 = d[ch1[u]];
            auto& du = d[u];
            for (int j = 0; j < k; ++j) {
                du[j] = d0[j] < d1[j] ? d0[j] : d1[j];
            }
        }

        const int Lu = L[u];
        const int Ru = R[u];
        const auto& du = d[u];

        // Update pairwise bottleneck distance D[i][j]
        int v[16];
        for (int j = 0; j < k; ++j) {
            v[j] = du[j] > Lu ? du[j] : Lu;
        }
        for (int i = 0; i < k; ++i) {
            int vi = v[i];
            int* Di = D[i];
            for (int j = i + 1; j < k; ++j) {
                int mx = v[j] > vi ? v[j] : vi;
                if (mx < Di[j]) Di[j] = mx;
            }
        }

        // Accumulate f_u into dp for superset SOS DP
        if (Lu == Ru) continue;

        const bool is_root = (u == tot_nodes - 1);
        const int gap = is_root ? INT_MAX : (Ru - Lu);

        uint64_t arr[16];
        int m_cnt = 0;
        int sat_cnt = 0;
        int rem = full;

        for (int j = 0; j < k; ++j) {
            int x = du[j];
            if (x <= Lu) {
                rem ^= (1 << j);
            } else if (!is_root && x >= Ru) {
                ++sat_cnt;
            } else {
                arr[m_cnt++] = (static_cast<uint64_t>(x - Lu) << 4) | static_cast<uint64_t>(j);
            }
        }

        // Insertion sort on strictly intermediate entries
        for (int i = 1; i < m_cnt; ++i) {
            uint64_t key = arr[i];
            int j = i - 1;
            while (j >= 0 && arr[j] > key) {
                arr[j + 1] = arr[j];
                --j;
            }
            arr[j + 1] = key;
        }

        int prev = 0;
        for (int t = 0; t < m_cnt; ++t) {
            int cur = static_cast<int>(arr[t] >> 4);
            if (cur > prev) {
                dp[rem] += (cur - prev);
                prev = cur;
            }
            rem ^= (1 << (arr[t] & 15u));
        }
        if (sat_cnt > 0) {
            dp[rem] += (gap - prev);
        }
    }

    // Superset SOS DP: dp[S] = sum_{T >= S} old_dp[T]
    for (int b = 0; b < k; ++b) {
        int bit = 1 << b;
        for (int mask = 0; mask <= full; ++mask) {
            if (!(mask & bit)) {
                dp[mask] += dp[mask | bit];
            }
        }
    }

    // Sort all edges of complete graph K_k on towns
    std::vector<KEdge> kedges;
    kedges.reserve(k * (k - 1) / 2);
    for (int i = 0; i < k; ++i) {
        for (int j = i + 1; j < k; ++j) {
            kedges.push_back({D[i][j], static_cast<uint8_t>(i), static_cast<uint8_t>(j)});
        }
    }
    std::sort(kedges.begin(), kedges.end(), [](const KEdge& a, const KEdge& b) {
        return a.w < b.w;
    });

    std::vector<IncEdge> inc[16];
    for (int idx = 0; idx < static_cast<int>(kedges.size()); ++idx) {
        inc[kedges[idx].u].push_back({static_cast<uint8_t>(idx), kedges[idx].v});
    }

    // Incremental MST on K_S for all non-empty masks S
    std::vector<std::array<uint8_t, 16>> mst_edges(1 << k);
    std::vector<long long> cost_c(1 << k, 0);

    long long ans = mst0;
    for (int S = 1; S <= full; ++S) {
        int v = std::countr_zero(static_cast<unsigned>(S));
        int prevS = S ^ (1 << v);
        cost_c[S] = cost_c[prevS] + c[v];

        int popcnt = std::popcount(static_cast<unsigned>(S));
        long long mst_k_cost = 0;

        if (popcnt >= 2) {
            uint8_t par[16];
            for (int i = 0; i < k; ++i) par[i] = static_cast<uint8_t>(i);
            auto find_p = [&](uint8_t x) {
                while (par[x] != x) {
                    par[x] = par[par[x]];
                    x = par[x];
                }
                return x;
            };

            const uint8_t* src = mst_edges[prevS].data();
            uint8_t* dst = mst_edges[S].data();
            const auto& inc_v = inc[v];
            int lenA = popcnt - 2;
            int lenB = static_cast<int>(inc_v.size());
            int pA = 0, pB = 0;
            int added = 0;
            int need = popcnt - 1;

            while (added < need) {
                while (pB < lenB && !((prevS >> inc_v[pB].other) & 1)) ++pB;
                uint8_t eid;
                if (pA < lenA && (pB >= lenB || src[pA] < inc_v[pB].id)) {
                    eid = src[pA++];
                } else {
                    eid = inc_v[pB++].id;
                }
                uint8_t ru = find_p(kedges[eid].u);
                uint8_t rv = find_p(kedges[eid].v);
                if (ru != rv) {
                    par[ru] = rv;
                    dst[added++] = eid;
                    mst_k_cost += kedges[eid].w;
                }
            }
        }

        long long total = cost_c[S] + dp[S] + mst_k_cost;
        if (total < ans) ans = total;
    }

    std::printf("%lld\n", ans);
    return 0;
}
