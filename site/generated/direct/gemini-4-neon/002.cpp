#include <algorithm>
#include <bit>
#include <cstdint>
#include <iostream>
#include <map>
#include <numeric>
#include <vector>

using namespace std;

constexpr uint32_t MOD = 1000000007;
constexpr uint32_t INV2 = (MOD + 1) / 2;

uint32_t pw2[405], ipw2[405], inv_small[25];
uint8_t popcnt[1 << 20];

uint32_t mod_pow(uint32_t a, uint32_t e) {
    uint64_t r = 1, b = a;
    while (e) {
        if (e & 1) r = r * b % MOD;
        b = b * b % MOD;
        e >>= 1;
    }
    return (uint32_t)r;
}

void init_tables() {
    pw2[0] = ipw2[0] = 1;
    for (int i = 1; i <= 400; ++i) {
        pw2[i] = (pw2[i - 1] * 2U) % MOD;
        ipw2[i] = (uint64_t)ipw2[i - 1] * INV2 % MOD;
    }
    for (int i = 1; i <= 24; ++i) {
        inv_small[i] = mod_pow(i, MOD - 2);
    }
    for (int i = 1; i < (1 << 20); ++i) {
        popcnt[i] = popcnt[i >> 1] + (i & 1);
    }
}

inline void fmt(uint32_t* a, int n) {
    int N = 1 << n;
    for (int i = 0; i < n; ++i) {
        int step = 1 << i;
        for (int j = 0; j < N; j += (step << 1)) {
            uint32_t* p1 = a + j;
            uint32_t* p2 = a + j + step;
            for (int k = 0; k < step; ++k) {
                uint32_t v = p2[k] + p1[k];
                if (v >= MOD) v -= MOD;
                p2[k] = v;
            }
        }
    }
}

inline void ifmt(uint32_t* a, int n) {
    int N = 1 << n;
    for (int i = 0; i < n; ++i) {
        int step = 1 << i;
        for (int j = 0; j < N; j += (step << 1)) {
            uint32_t* p1 = a + j;
            uint32_t* p2 = a + j + step;
            for (int k = 0; k < step; ++k) {
                uint32_t v = p2[k] + MOD - p1[k];
                if (v >= MOD) v -= MOD;
                p2[k] = v;
            }
        }
    }
}

struct Component {
    vector<int> verts;
    vector<uint32_t> prob; // size 1 << verts.size()
};

struct Edge {
    int u, v, w;
};

// Merges `comps` (k >= 2) using `edges_w` (edges between vertices of comps).
// If `is_final`, returns the final answer in `final_ans` and leaves result Component empty.
Component solve_merge(vector<Component>& comps, const vector<pair<int, int>>& edges_w,
                      int n_total, bool is_final, uint32_t& final_ans) {
    // Partition into L (size 1) and M (size >= 2)
    vector<int> order_L, order_M;
    for (int i = 0; i < (int)comps.size(); ++i) {
        if (comps[i].verts.size() == 1) order_L.push_back(i);
        else order_M.push_back(i);
    }
    int l = (int)order_L.size();
    int m = (int)order_M.size();
    int k = l + m;

    vector<Component> ordered;
    ordered.reserve(k);
    for (int idx : order_L) ordered.push_back(move(comps[idx]));
    for (int idx : order_M) ordered.push_back(move(comps[idx]));

    vector<int> H_verts;
    vector<int> v_to_local(n_total, -1);
    vector<int> comp_of_v;
    vector<int> offset(m), sz(m);

    for (int i = 0; i < l; ++i) {
        int u = ordered[i].verts[0];
        v_to_local[u] = (int)H_verts.size();
        H_verts.push_back(u);
        comp_of_v.push_back(i);
    }
    int s = 0;
    for (int i = 0; i < m; ++i) {
        offset[i] = s;
        sz[i] = (int)ordered[l + i].verts.size();
        for (int u : ordered[l + i].verts) {
            v_to_local[u] = (int)H_verts.size();
            H_verts.push_back(u);
            comp_of_v.push_back(l + i);
        }
        s += sz[i];
    }

    int H_sz = l + s;
    int Lmask = 1 << l;
    int Smask = 1 << s;
    int Hmask = 1 << H_sz;
    int Kmask = 1 << k;

    vector<int> adj_L(l, 0);
    vector<int> adj_L_to_M(l, 0);
    vector<int> tot_deg(H_sz, 0);
    vector<vector<int>> e_comp_v(k, vector<int>(H_sz, 0));

    for (auto [u_orig, v_orig] : edges_w) {
        int u = v_to_local[u_orig];
        int v = v_to_local[v_orig];
        int cu = comp_of_v[u];
        int cv = comp_of_v[v];
        if (cu == cv) continue;
        tot_deg[u]++;
        tot_deg[v]++;
        e_comp_v[cu][v]++;
        e_comp_v[cv][u]++;
        if (u < l && v < l) {
            adj_L[u] |= (1 << v);
            adj_L[v] |= (1 << u);
        } else if (u < l && v >= l) {
            adj_L_to_M[u] |= (1 << (v - l));
        } else if (v < l && u >= l) {
            adj_L_to_M[v] |= (1 << (u - l));
        }
    }

    // e_L[sl] = number of weight-w edges inside sl
    vector<int> e_L(Lmask, 0);
    for (int sl = 1; sl < Lmask; ++sl) {
        int b = __builtin_ctz(sl);
        int prev = sl ^ (1 << b);
        e_L[sl] = e_L[prev] + popcnt[adj_L[b] & prev];
    }

    // tot_deg_L[sl] and tot_deg_M[sm]
    vector<int> tot_deg_L(Lmask, 0);
    for (int sl = 1; sl < Lmask; ++sl) {
        int b = __builtin_ctz(sl);
        tot_deg_L[sl] = tot_deg_L[sl ^ (1 << b)] + tot_deg[b];
    }
    vector<int> tot_deg_M(Smask, 0);
    for (int sm = 1; sm < Smask; ++sm) {
        int b = __builtin_ctz(sm);
        tot_deg_M[sm] = tot_deg_M[sm ^ (1 << b)] + tot_deg[l + b];
    }

    // Precompute M-related tables
    vector<uint32_t> P_M(Smask, 0);
    vector<int> comp_of_sm(Smask, 0);
    P_M[0] = 1;
    for (int i = 0; i < m; ++i) {
        int off = offset[i];
        int sub_lim = 1 << sz[i];
        int prev_lim = 1 << off;
        for (int sub = 1; sub < sub_lim; ++sub) {
            uint32_t p_sub = ordered[l + i].prob[sub];
            int shift_sub = sub << off;
            for (int base = 0; base < prev_lim; ++base) {
                P_M[base | shift_sub] = (uint64_t)P_M[base] * p_sub % MOD;
                comp_of_sm[base | shift_sub] = comp_of_sm[base] | (1 << i);
            }
        }
    }

    vector<int> comp_bitmask(1 << m, 0);
    for (int km = 1; km < (1 << m); ++km) {
        int b = __builtin_ctz(km);
        int bits = ((1 << sz[b]) - 1) << offset[b];
        comp_bitmask[km] = comp_bitmask[km ^ (1 << b)] | bits;
    }

    vector<vector<int>> sm_by_km(1 << m);
    for (int sm = 0; sm < Smask; ++sm) {
        if (P_M[sm] != 0) {
            sm_by_km[comp_of_sm[sm]].push_back(sm);
        }
    }

    vector<vector<int>> e_comp_sm(m, vector<int>(Smask, 0));
    for (int b = 0; b < m; ++b) {
        for (int sm = 1; sm < Smask; ++sm) {
            int bit = __builtin_ctz(sm);
            e_comp_sm[b][sm] = e_comp_sm[b][sm ^ (1 << bit)] + e_comp_v[l + b][l + bit];
        }
    }

    vector<int> w_M(Smask, 0);
    for (int sm = 1; sm < Smask; ++sm) {
        int sum = 0;
        for (int km = comp_of_sm[sm]; km; km &= km - 1) {
            sum += e_comp_sm[__builtin_ctz(km)][sm];
        }
        w_M[sm] = sum;
    }

    // Group km by popcount
    vector<vector<int>> km_by_pc(m + 1);
    for (int km = 0; km < (1 << m); ++km) {
        km_by_pc[popcnt[km]].push_back(km);
    }

    // Group sl by popcount
    vector<vector<int>> sl_by_pc(l + 1);
    for (int sl = 0; sl < Lmask; ++sl) {
        sl_by_pc[popcnt[sl]].push_back(sl);
    }

    // ---------------- PHASE 1: Compute g_scaled[sm, sl] ----------------
    vector<uint32_t> g_scaled(Hmask, 0);
    for (int sm = 0; sm < Smask; ++sm) {
        if (P_M[sm] == 0) continue;
        uint32_t pm = P_M[sm];
        uint32_t* dst = g_scaled.data() + ((size_t)sm << l);
        for (int sl = 0; sl < Lmask; ++sl) {
            dst[sl] = (uint64_t)pm * pw2[e_L[sl]] % MOD;
        }
    }
    g_scaled[0] = 0;

    {
        vector<uint32_t> beta_fmt((size_t)(l + 1) << l);
        vector<uint32_t> alpha_fmt((size_t)(l + 1) << l);
        vector<uint64_t> acc(Lmask);
        vector<uint32_t> acc32(Lmask);
        vector<uint32_t> conv(Lmask);
        vector<int> e_BL_SAM(Lmask, 0);
        vector<int> e_BM_AL(Lmask, 0);
        vector<int> deg_L(l);

        int full_M = (1 << m) - 1;

        for (int pc_am = 0; pc_am <= m; ++pc_am) {
            for (int am : km_by_pc[pc_am]) {
                int rem_M = full_M ^ am;
                for (int s_am : sm_by_km[am]) {
                    // 1) Build beta_fmt for s_am
                    for (int j = 0; j < l; ++j) {
                        deg_L[j] = popcnt[adj_L_to_M[j] & s_am];
                    }
                    e_BL_SAM[0] = 0;
                    for (int sl = 1; sl < Lmask; ++sl) {
                        int b = __builtin_ctz(sl);
                        e_BL_SAM[sl] = e_BL_SAM[sl ^ (1 << b)] + deg_L[b];
                    }
                    fill(beta_fmt.begin(), beta_fmt.end(), 0);
                    for (int sl = 0; sl < Lmask; ++sl) {
                        int r = popcnt[sl];
                        beta_fmt[((size_t)r << l) | sl] =
                            (uint64_t)pw2[e_L[sl]] * ipw2[e_BL_SAM[sl]] % MOD;
                    }
                    for (int r = 0; r <= l; ++r) {
                        fmt(beta_fmt.data() + ((size_t)r << l), l);
                    }

                    // 2) Self-convolution (B_M = 0) to finalize g_scaled[s_am, :]
                    uint32_t* g_row = g_scaled.data() + ((size_t)s_am << l);
                    fill(alpha_fmt.begin(), alpha_fmt.end(), 0); // reuse alpha_fmt as g_self_fmt
                    for (int r = 0; r <= l; ++r) {
                        if (r > 0) {
                            fill(acc.begin(), acc.end(), 0);
                            int cnt = 0;
                            for (int r1 = 0; r1 < r; ++r1) {
                                const uint32_t* pa = alpha_fmt.data() + ((size_t)r1 << l);
                                const uint32_t* pb = beta_fmt.data() + ((size_t)(r - r1) << l);
                                for (int mask = 0; mask < Lmask; ++mask) {
                                    acc[mask] += (uint64_t)pa[mask] * pb[mask];
                                }
                                if (++cnt == 16) {
                                    for (int mask = 0; mask < Lmask; ++mask) acc[mask] %= MOD;
                                    cnt = 0;
                                }
                            }
                            for (int mask = 0; mask < Lmask; ++mask) acc32[mask] = (uint32_t)(acc[mask] % MOD);
                            ifmt(acc32.data(), l);
                            for (int sl : sl_by_pc[r]) {
                                uint32_t v = g_row[sl] + MOD - acc32[sl];
                                if (v >= MOD) v -= MOD;
                                g_row[sl] = v;
                            }
                        }
                        uint32_t* dst_r = alpha_fmt.data() + ((size_t)r << l);
                        for (int sl : sl_by_pc[r]) {
                            dst_r[sl] = g_row[sl];
                        }
                        fmt(dst_r, l);
                    }

                    // 3) Propagate to non-empty bm <= rem_M
                    for (int bm = rem_M; bm > 0; bm = (bm - 1) & rem_M) {
                        if (sm_by_km[bm].empty()) continue;

                        for (int j = 0; j < l; ++j) {
                            int d = 0;
                            for (int tmp = bm; tmp; tmp &= tmp - 1) {
                                d += e_comp_v[l + __builtin_ctz(tmp)][j];
                            }
                            deg_L[j] = d;
                        }
                        e_BM_AL[0] = 0;
                        for (int sl = 1; sl < Lmask; ++sl) {
                            int b = __builtin_ctz(sl);
                            e_BM_AL[sl] = e_BM_AL[sl ^ (1 << b)] + deg_L[b];
                        }

                        fill(alpha_fmt.begin(), alpha_fmt.end(), 0);
                        for (int sl = 0; sl < Lmask; ++sl) {
                            if (g_row[sl] == 0) continue;
                            int r = popcnt[sl];
                            alpha_fmt[((size_t)r << l) | sl] =
                                (uint64_t)g_row[sl] * ipw2[e_BM_AL[sl]] % MOD;
                        }
                        for (int r = 0; r <= l; ++r) {
                            fmt(alpha_fmt.data() + ((size_t)r << l), l);
                        }

                        int e_bm_sam = 0;
                        for (int tmp = bm; tmp; tmp &= tmp - 1) {
                            e_bm_sam += e_comp_sm[__builtin_ctz(tmp)][s_am];
                        }
                        uint32_t factor_bm = ipw2[e_bm_sam];

                        for (int r = 0; r <= l; ++r) {
                            fill(acc.begin(), acc.end(), 0);
                            int cnt = 0;
                            for (int r1 = 0; r1 <= r; ++r1) {
                                const uint32_t* pa = alpha_fmt.data() + ((size_t)r1 << l);
                                const uint32_t* pb = beta_fmt.data() + ((size_t)(r - r1) << l);
                                for (int mask = 0; mask < Lmask; ++mask) {
                                    acc[mask] += (uint64_t)pa[mask] * pb[mask];
                                }
                                if (++cnt == 16) {
                                    for (int mask = 0; mask < Lmask; ++mask) acc[mask] %= MOD;
                                    cnt = 0;
                                }
                            }
                            for (int mask = 0; mask < Lmask; ++mask) acc32[mask] = (uint32_t)(acc[mask] % MOD);
                            ifmt(acc32.data(), l);
                            for (int sl : sl_by_pc[r]) {
                                conv[sl] = (uint64_t)acc32[sl] * factor_bm % MOD;
                            }
                        }

                        for (int s_bm : sm_by_km[bm]) {
                            uint64_t pm_bm = P_M[s_bm];
                            uint32_t* dst = g_scaled.data() + ((size_t)(s_am | s_bm) << l);
                            for (int sl = 0; sl < Lmask; ++sl) {
                                uint32_t sub = (uint32_t)(pm_bm * conv[sl] % MOD);
                                uint32_t v = dst[sl] + MOD - sub;
                                if (v >= MOD) v -= MOD;
                                dst[sl] = v;
                            }
                        }
                    }
                }
            }
        }
    }

    // Convert g_scaled[sm, sl] = g * 2^{e_L} into hat_g[sm, sl] = g * 2^{w(K, S)}
    vector<uint32_t> hat_g(Hmask, 0);
    {
        vector<int> e_KM_SL(Lmask, 0);
        vector<int> e_SL_SM(Lmask, 0);
        vector<int> deg_L(l);
        for (int km = 0; km < (1 << m); ++km) {
            if (sm_by_km[km].empty()) continue;
            for (int j = 0; j < l; ++j) {
                int d = 0;
                for (int tmp = km; tmp; tmp &= tmp - 1) {
                    d += e_comp_v[l + __builtin_ctz(tmp)][j];
                }
                deg_L[j] = d;
            }
            e_KM_SL[0] = 0;
            for (int sl = 1; sl < Lmask; ++sl) {
                int b = __builtin_ctz(sl);
                e_KM_SL[sl] = e_KM_SL[sl ^ (1 << b)] + deg_L[b];
            }
            for (int sm : sm_by_km[km]) {
                for (int j = 0; j < l; ++j) {
                    deg_L[j] = popcnt[adj_L_to_M[j] & sm];
                }
                e_SL_SM[0] = 0;
                for (int sl = 1; sl < Lmask; ++sl) {
                    int b = __builtin_ctz(sl);
                    e_SL_SM[sl] = e_SL_SM[sl ^ (1 << b)] + deg_L[b];
                }
                int wm = w_M[sm];
                const uint32_t* src = g_scaled.data() + ((size_t)sm << l);
                uint32_t* dst = hat_g.data() + ((size_t)sm << l);
                for (int sl = 0; sl < Lmask; ++sl) {
                    if (src[sl] == 0) continue;
                    int exp_diff = wm + e_KM_SL[sl] + e_SL_SM[sl] + e_L[sl];
                    dst[sl] = (uint64_t)src[sl] * pw2[exp_diff] % MOD;
                }
            }
        }
    }
    vector<uint32_t>().swap(g_scaled); // free g_scaled

    // ---------------- PHASE 2: Compute hat_f[sm, sl] ----------------
    vector<uint32_t> hat_f(Hmask, 0);
    {
        vector<uint64_t> acc(Lmask);
        vector<uint32_t> acc32(Lmask);

        if (m == 0) {
            vector<uint32_t> hat_g_fmt((size_t)(l + 1) << l, 0);
            vector<uint32_t> hat_f_fmt((size_t)(l + 1) << l, 0);
            for (int sl = 1; sl < Lmask; ++sl) {
                hat_g_fmt[((size_t)popcnt[sl] << l) | sl] = hat_g[sl];
            }
            for (int r = 1; r <= l; ++r) {
                fmt(hat_g_fmt.data() + ((size_t)r << l), l);
            }
            for (int r = 1; r <= l; ++r) {
                fill(acc.begin(), acc.end(), 0);
                int cnt = 0;
                for (int r1 = 1; r1 < r; ++r1) {
                    const uint32_t* pa = hat_f_fmt.data() + ((size_t)r1 << l);
                    const uint32_t* pb = hat_g_fmt.data() + ((size_t)(r - r1) << l);
                    for (int mask = 0; mask < Lmask; ++mask) {
                        acc[mask] += (uint64_t)pa[mask] * pb[mask];
                    }
                    if (++cnt == 16) {
                        for (int mask = 0; mask < Lmask; ++mask) acc[mask] %= MOD;
                        cnt = 0;
                    }
                }
                for (int mask = 0; mask < Lmask; ++mask) acc32[mask] = (uint32_t)(acc[mask] % MOD);
                ifmt(acc32.data(), l);
                uint32_t* dst_r = hat_f_fmt.data() + ((size_t)r << l);
                uint64_t inv_r = inv_small[r];
                for (int sl : sl_by_pc[r]) {
                    uint32_t val = (uint32_t)((hat_g[sl] + acc32[sl] * inv_r) % MOD);
                    hat_f[sl] = val;
                    dst_r[sl] = (uint32_t)((uint64_t)val * r % MOD);
                }
                fmt(dst_r, l);
            }
        } else {
            size_t stride_sm = (size_t)(l + 1) << l;
            vector<uint32_t> hat_g_fmt((size_t)Smask * stride_sm, 0);
            for (int sm = 0; sm < Smask; ++sm) {
                if (P_M[sm] == 0) continue;
                const uint32_t* src = hat_g.data() + ((size_t)sm << l);
                uint32_t* base = hat_g_fmt.data() + (size_t)sm * stride_sm;
                for (int sl = 0; sl < Lmask; ++sl) {
                    if (src[sl] == 0) continue;
                    base[((size_t)popcnt[sl] << l) | sl] = src[sl];
                }
                for (int r = 0; r <= l; ++r) {
                    fmt(base + ((size_t)r << l), l);
                }
            }

            // First handle sm == 0 (K_M == 0)
            {
                vector<uint32_t> tmp_f_fmt(stride_sm, 0);
                const uint32_t* g0_fmt = hat_g_fmt.data();
                for (int r = 1; r <= l; ++r) {
                    fill(acc.begin(), acc.end(), 0);
                    int cnt = 0;
                    for (int r1 = 1; r1 < r; ++r1) {
                        const uint32_t* pa = tmp_f_fmt.data() + ((size_t)r1 << l);
                        const uint32_t* pb = g0_fmt + ((size_t)(r - r1) << l);
                        for (int mask = 0; mask < Lmask; ++mask) {
                            acc[mask] += (uint64_t)pa[mask] * pb[mask];
                        }
                        if (++cnt == 16) {
                            for (int mask = 0; mask < Lmask; ++mask) acc[mask] %= MOD;
                            cnt = 0;
                        }
                    }
                    for (int mask = 0; mask < Lmask; ++mask) acc32[mask] = (uint32_t)(acc[mask] % MOD);
                    ifmt(acc32.data(), l);
                    uint32_t* dst_r = tmp_f_fmt.data() + ((size_t)r << l);
                    uint64_t inv_r = inv_small[r];
                    for (int sl : sl_by_pc[r]) {
                        uint32_t val = (uint32_t)((hat_g[sl] + acc32[sl] * inv_r) % MOD);
                        hat_f[sl] = val;
                        dst_r[sl] = (uint32_t)((uint64_t)val * r % MOD);
                    }
                    fmt(dst_r, l);
                }
            }

            // Now handle sm > 0 (K_M != 0)
            vector<uint32_t> hat_f_fmt((size_t)Smask * stride_sm, 0);
            const uint32_t* g0_fmt = hat_g_fmt.data();

            for (int pc_km = 1; pc_km <= m; ++pc_km) {
                for (int km : km_by_pc[pc_km]) {
                    if (sm_by_km[km].empty()) continue;
                    int v0_bit = km & -km;
                    int rest = km ^ v0_bit;
                    vector<int> proper_am;
                    for (int sub = rest; ; sub = (sub - 1) & rest) {
                        int am = sub | v0_bit;
                        if (am != km) proper_am.push_back(am);
                        if (sub == 0) break;
                    }

                    for (int sm : sm_by_km[km]) {
                        const uint32_t* g_row = hat_g.data() + ((size_t)sm << l);
                        uint32_t* f_row = hat_f.data() + ((size_t)sm << l);
                        uint32_t* f_fmt_base = hat_f_fmt.data() + (size_t)sm * stride_sm;

                        for (int r = 0; r <= l; ++r) {
                            fill(acc.begin(), acc.end(), 0);
                            int cnt = 0;
                            for (int am : proper_am) {
                                int s_am = sm & comp_bitmask[am];
                                int s_bm = sm ^ s_am;
                                const uint32_t* fa_base = hat_f_fmt.data() + (size_t)s_am * stride_sm;
                                const uint32_t* gb_base = hat_g_fmt.data() + (size_t)s_bm * stride_sm;
                                for (int r1 = 0; r1 <= r; ++r1) {
                                    const uint32_t* pa = fa_base + ((size_t)r1 << l);
                                    const uint32_t* pb = gb_base + ((size_t)(r - r1) << l);
                                    for (int mask = 0; mask < Lmask; ++mask) {
                                        acc[mask] += (uint64_t)pa[mask] * pb[mask];
                                    }
                                    if (++cnt == 16) {
                                        for (int mask = 0; mask < Lmask; ++mask) acc[mask] %= MOD;
                                        cnt = 0;
                                    }
                                }
                            }
                            for (int r1 = 0; r1 < r; ++r1) {
                                const uint32_t* pa = f_fmt_base + ((size_t)r1 << l);
                                const uint32_t* pb = g0_fmt + ((size_t)(r - r1) << l);
                                for (int mask = 0; mask < Lmask; ++mask) {
                                    acc[mask] += (uint64_t)pa[mask] * pb[mask];
                                }
                                if (++cnt == 16) {
                                    for (int mask = 0; mask < Lmask; ++mask) acc[mask] %= MOD;
                                    cnt = 0;
                                }
                            }
                            for (int mask = 0; mask < Lmask; ++mask) acc32[mask] = (uint32_t)(acc[mask] % MOD);
                            ifmt(acc32.data(), l);
                            uint32_t* dst_r = f_fmt_base + ((size_t)r << l);
                            for (int sl : sl_by_pc[r]) {
                                uint32_t val = g_row[sl] + acc32[sl];
                                if (val >= MOD) val -= MOD;
                                f_row[sl] = val;
                                dst_r[sl] = val;
                            }
                            fmt(dst_r, l);
                        }
                    }
                }
            }
        }
    }
    vector<uint32_t>().swap(hat_g); // free hat_g

    // ---------------- STEP 3: Compute f_ext[S] and E_U[K] ----------------
    vector<uint32_t> f_ext(Hmask, 0);
    vector<uint32_t> E_U(Kmask, 0);

    for (int sm = 0; sm < Smask; ++sm) {
        if (P_M[sm] == 0) continue;
        int km_shift = comp_of_sm[sm] << l;
        int deg_m = tot_deg_M[sm];
        const uint32_t* src = hat_f.data() + ((size_t)sm << l);
        uint32_t* dst = f_ext.data() + ((size_t)sm << l);
        for (int sl = 0; sl < Lmask; ++sl) {
            if (sm == 0 && sl == 0) continue;
            if (src[sl] == 0) continue;
            uint32_t val = (uint64_t)src[sl] * ipw2[deg_m + tot_deg_L[sl]] % MOD;
            dst[sl] = val;
            int K = km_shift | sl;
            E_U[K] += val;
            if (E_U[K] >= MOD) E_U[K] -= MOD;
        }
    }
    vector<uint32_t>().swap(hat_f); // free hat_f

    for (int i = 0; i < m; ++i) {
        int K = 1 << (l + i);
        E_U[K] += ordered[l + i].prob[0];
        if (E_U[K] >= MOD) E_U[K] -= MOD;
    }

    // ---------------- STEP 4: Compute Q[X] ----------------
    vector<uint32_t> Q(Kmask, 0);
    {
        vector<uint32_t> E_fmt((size_t)(k + 1) << k, 0);
        vector<uint32_t> h_fmt((size_t)(k + 1) << k, 0);
        vector<uint64_t> acc(Kmask);
        vector<uint32_t> acc32(Kmask);

        for (int mask = 1; mask < Kmask; ++mask) {
            if (E_U[mask] == 0) continue;
            int r = popcnt[mask];
            uint32_t neg_e = MOD - E_U[mask];
            E_fmt[((size_t)r << k) | mask] = (uint32_t)((uint64_t)neg_e * r % MOD);
        }
        for (int r = 1; r <= k; ++r) {
            fmt(E_fmt.data() + ((size_t)r << k), k);
        }

        Q[0] = 1;
        fill(h_fmt.begin(), h_fmt.begin() + Kmask, 1);

        vector<vector<int>> k_by_pc(k + 1);
        for (int mask = 1; mask < Kmask; ++mask) {
            k_by_pc[popcnt[mask]].push_back(mask);
        }

        for (int r = 1; r <= k; ++r) {
            fill(acc.begin(), acc.end(), 0);
            int cnt = 0;
            for (int r1 = 1; r1 <= r; ++r1) {
                const uint32_t* pa = E_fmt.data() + ((size_t)r1 << k);
                const uint32_t* pb = h_fmt.data() + ((size_t)(r - r1) << k);
                for (int mask = 0; mask < Kmask; ++mask) {
                    acc[mask] += (uint64_t)pa[mask] * pb[mask];
                }
                if (++cnt == 16) {
                    for (int mask = 0; mask < Kmask; ++mask) acc[mask] %= MOD;
                    cnt = 0;
                }
            }
            for (int mask = 0; mask < Kmask; ++mask) acc32[mask] = (uint32_t)(acc[mask] % MOD);
            ifmt(acc32.data(), k);
            uint32_t* dst_r = h_fmt.data() + ((size_t)r << k);
            uint64_t inv_r = inv_small[r];
            for (int mask : k_by_pc[r]) {
                uint32_t val = (uint32_t)(acc32[mask] * inv_r % MOD);
                Q[mask] = val;
                dst_r[mask] = val;
            }
            fmt(dst_r, k);
        }
        fmt(Q.data(), k);
    }

    // ---------------- STEP 5: Compute P_H[S] ----------------
    int full_U = Kmask - 1;
    uint32_t total = 0;

    if (is_final) {
        for (int sm = 0; sm < Smask; ++sm) {
            if (P_M[sm] == 0) continue;
            int km_shift = comp_of_sm[sm] << l;
            const uint32_t* src = f_ext.data() + ((size_t)sm << l);
            for (int sl = 0; sl < Lmask; ++sl) {
                if (sm == 0 && sl == 0) continue;
                if (src[sl] == 0) continue;
                int K = km_shift | sl;
                total = (total + (uint64_t)src[sl] * Q[full_U ^ K]) % MOD;
            }
        }
        final_ans = total;
        return {};
    }

    Component res;
    res.verts = move(H_verts);
    res.prob.assign(Hmask, 0);
    for (int sm = 0; sm < Smask; ++sm) {
        if (P_M[sm] == 0) continue;
        int km_shift = comp_of_sm[sm] << l;
        const uint32_t* src = f_ext.data() + ((size_t)sm << l);
        uint32_t* dst = res.prob.data() + ((size_t)sm << l);
        for (int sl = 0; sl < Lmask; ++sl) {
            if (sm == 0 && sl == 0) continue;
            if (src[sl] == 0) continue;
            int K = km_shift | sl;
            uint32_t val = (uint64_t)src[sl] * Q[full_U ^ K] % MOD;
            dst[sl] = val;
            total += val;
            if (total >= MOD) total -= MOD;
        }
    }
    res.prob[0] = (1 + MOD - total) % MOD;
    return res;
}

void solve_case() {
    int n, m;
    cin >> n >> m;
    map<int, vector<pair<int, int>>> edges_by_w;
    for (int i = 0; i < m; ++i) {
        int u, v, w;
        cin >> u >> v >> w;
        --u;
        --v;
        edges_by_w[w].push_back({u, v});
    }

    vector<Component> comps(n);
    vector<int> vert_comp(n);
    for (int i = 0; i < n; ++i) {
        comps[i].verts = {i};
        comps[i].prob = {0, 1};
        vert_comp[i] = i;
    }

    uint32_t ans = 0;
    for (auto& [w, elist] : edges_by_w) {
        int num_c = (int)comps.size();
        vector<int> parent(num_c);
        iota(parent.begin(), parent.end(), 0);
        auto find_p = [&](auto&& self, int x) -> int {
            return parent[x] == x ? x : parent[x] = self(self, parent[x]);
        };

        for (auto [u, v] : elist) {
            int cu = find_p(find_p, vert_comp[u]);
            int cv = find_p(find_p, vert_comp[v]);
            if (cu != cv) parent[cu] = cv;
        }

        vector<vector<int>> groups(num_c);
        for (int i = 0; i < num_c; ++i) {
            groups[find_p(find_p, i)].push_back(i);
        }

        vector<vector<pair<int, int>>> group_edges(num_c);
        for (auto [u, v] : elist) {
            int r = find_p(find_p, vert_comp[u]);
            group_edges[r].push_back({u, v});
        }

        vector<Component> next_comps;
        for (int r = 0; r < num_c; ++r) {
            if (groups[r].empty()) continue;
            if (groups[r].size() == 1) {
                next_comps.push_back(move(comps[groups[r][0]]));
            } else {
                vector<Component> to_merge;
                to_merge.reserve(groups[r].size());
                int merged_sz = 0;
                for (int idx : groups[r]) {
                    merged_sz += (int)comps[idx].verts.size();
                    to_merge.push_back(move(comps[idx]));
                }
                bool is_final = (merged_sz == n);
                Component merged = solve_merge(to_merge, group_edges[r], n, is_final, ans);
                if (is_final) {
                    cout << ans << '\n';
                    return;
                }
                next_comps.push_back(move(merged));
            }
        }

        comps = move(next_comps);
        for (int i = 0; i < (int)comps.size(); ++i) {
            for (int u : comps[i].verts) vert_comp[u] = i;
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init_tables();

    int c, T;
    if (!(cin >> c >> T)) return 0;
    while (T--) {
        solve_case();
    }
    return 0;
}
