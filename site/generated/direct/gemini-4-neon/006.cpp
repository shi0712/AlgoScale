#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

using namespace std;

using u64 = uint64_t;
using u32 = uint32_t;
using u128 = unsigned __int128;

static int pow2_mod11[10];
static int w_dlog[11];
static int alpha2[11], alpha5[11];
static int w2[11], w5[11];
static int C5[5][5];
static int mul5[5][5];

static void init_tables() {
    // Powers of 2 mod 11 and discrete log
    int dlog[11];
    int cur = 1;
    for (int e = 0; e < 10; e++) {
        pow2_mod11[e] = cur;
        dlog[cur] = e;
        cur = (cur * 2) % 11;
    }

    // Central trinomial coefficients a_0 .. a_10 mod 11 via (1 + x + x^2)^d
    int poly[21] = {0};
    poly[0] = 1;
    w_dlog[0] = dlog[1];
    for (int d = 1; d <= 10; d++) {
        int nxt[21] = {0};
        for (int i = 0; i <= 2 * (d - 1); i++) {
            nxt[i] = (nxt[i] + poly[i]) % 11;
            nxt[i + 1] = (nxt[i + 1] + poly[i]) % 11;
            nxt[i + 2] = (nxt[i + 2] + poly[i]) % 11;
        }
        memcpy(poly, nxt, sizeof(poly));
        w_dlog[d] = dlog[poly[d]];
    }

    for (int d = 0; d <= 10; d++) {
        w2[d] = w_dlog[d] % 2;
        w5[d] = w_dlog[d] % 5;
    }
    alpha2[0] = (w2[0] - w2[10] + 2) % 2;
    alpha5[0] = (w5[0] - w5[10] + 5) % 5;
    for (int d = 1; d <= 10; d++) {
        alpha2[d] = (w2[d] - w2[d - 1] + 2) % 2;
        alpha5[d] = (w5[d] - w5[d - 1] + 5) % 5;
    }

    for (int i = 0; i < 5; i++) {
        C5[i][0] = 1;
        for (int j = 1; j <= i; j++) {
            C5[i][j] = (C5[i - 1][j - 1] + C5[i - 1][j]) % 5;
        }
        for (int j = i + 1; j < 5; j++) C5[i][j] = 0;
    }
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            mul5[i][j] = (i * j) % 5;
}

static u32 mod_inv(u32 a, u32 mod) {
    int64_t t = 0, newt = 1;
    int64_t r = mod, newr = a;
    while (newr != 0) {
        int64_t q = r / newr;
        int64_t tmp = t - q * newt; t = newt; newt = tmp;
        tmp = r - q * newr; r = newr; newr = tmp;
    }
    if (t < 0) t += mod;
    return (u32)t;
}

static void radix_sort_u32(vector<u32>& a, vector<u32>& b) {
    size_t n = a.size();
    if (n <= 1) return;
    b.resize(n);
    u32 cnt[1024];
    for (int shift = 0; shift < 30; shift += 10) {
        memset(cnt, 0, sizeof(cnt));
        for (size_t i = 0; i < n; i++) cnt[(a[i] >> shift) & 1023]++;
        u32 sum = 0;
        for (int i = 0; i < 1024; i++) {
            u32 t = cnt[i];
            cnt[i] = sum;
            sum += t;
        }
        for (size_t i = 0; i < n; i++) {
            b[cnt[(a[i] >> shift) & 1023]++] = a[i];
        }
        a.swap(b);
    }
}

static void radix_sort_u64_key3(vector<u64>& a, vector<u64>& b) {
    size_t n = a.size();
    if (n <= 1) return;
    b.resize(n);
    u32 cnt[2048];
    const int shifts[3] = {3, 14, 25};
    for (int p = 0; p < 3; p++) {
        int shift = shifts[p];
        memset(cnt, 0, sizeof(cnt));
        for (size_t i = 0; i < n; i++) cnt[(a[i] >> shift) & 2047]++;
        u32 sum = 0;
        for (int i = 0; i < 2048; i++) {
            u32 t = cnt[i];
            cnt[i] = sum;
            sum += t;
        }
        for (size_t i = 0; i < n; i++) {
            b[cnt[(a[i] >> shift) & 2047]++] = a[i];
        }
        a.swap(b);
    }
}

static int solve_mod2(u64 n, u64 c) {
    int k = 0;
    while ((1ULL << k) <= c) k++;
    u32 pk = 1U << k;
    u32 mask = pk - 1;
    u32 c32 = (u32)c;
    int G_pk = (c + 1 == pk) ? 1 : 0;

    vector<int> zero_bits, one_bits;
    for (int t = 0; t < k; t++) {
        if ((c32 >> t) & 1) one_bits.push_back(t);
        else zero_bits.push_back(t);
    }
    int z = (int)zero_bits.size();
    int z1 = z / 2;
    vector<int> bitsU(zero_bits.begin(), zero_bits.begin() + z1);
    vector<int> bitsV(zero_bits.begin() + z1, zero_bits.end());
    size_t nU = 1ULL << bitsU.size();
    size_t nV = 1ULL << bitsV.size();

    vector<u32> U, V, tmp;
    U.reserve(nU);
    V.reserve(nV);
    tmp.reserve(nV);

    vector<int> active_d;
    for (int d = 0; d <= 10; d++) if (alpha2[d]) active_d.push_back(d);

    auto binom2 = [&](u64 N) -> int {
        return (((u32)(N & mask) & c32) == c32) ? 1 : 0;
    };

    int ans = 0;
    u64 B = 1;
    while (B <= n) {
        u64 M = B * 11;
        u64 q_n = n / M;
        u64 r_n = n % M;

        // 1. Partial block
        u64 base_pos = q_n * M;
        for (int d = 0; d <= 10; d++) {
            u64 L = base_pos + (u64)d * B;
            if (L > n) break;
            u64 R = min(n, L + B - 1);
            if (w2[d]) {
                ans ^= binom2(n - L + c) ^ binom2(n - R - 1 + c);
            }
        }

        // 2. Full blocks
        if (q_n > 0) {
            if (w2[10]) {
                ans ^= binom2(n + c) ^ binom2(r_n + c);
            }
            u32 Q = (u32)(q_n & mask);
            if (Q > 0) {
                u32 Mp = (u32)(M & mask);
                if ((u64)Q * active_d.size() <= (nU + nV) * 4) {
                    // Direct evaluation
                    for (int d : active_d) {
                        u32 val = (u32)((n + c - (u64)d * B) & mask);
                        int par = 0;
                        for (u32 q = 0; q < Q; q++) {
                            par ^= ((val & c32) == c32);
                            val = (val - Mp) & mask;
                        }
                        ans ^= par;
                    }
                } else {
                    // Meet-in-the-middle
                    u32 negM = (pk - Mp) & mask;
                    u32 A = mod_inv(negM, pk);

                    u32 offset = 0;
                    for (int t : one_bits) {
                        offset = (offset + ((A << t) & mask)) & mask;
                    }

                    U.clear();
                    U.push_back(offset);
                    for (int t : bitsU) {
                        u32 step = (A << t) & mask;
                        size_t sz = U.size();
                        U.resize(sz * 2);
                        for (size_t i = 0; i < sz; i++) {
                            U[sz + i] = (U[i] + step) & mask;
                        }
                    }

                    V.clear();
                    V.push_back(0);
                    for (int t : bitsV) {
                        u32 step = (A << t) & mask;
                        size_t sz = V.size();
                        V.resize(sz * 2);
                        for (size_t i = 0; i < sz; i++) {
                            V[sz + i] = (V[i] + step) & mask;
                        }
                    }

                    radix_sort_u32(U, tmp);
                    radix_sort_u32(V, tmp);

                    auto tildeG = [&](u32 T) -> int {
                        size_t i0 = lower_bound(U.begin(), U.end(), T) - U.begin();
                        size_t j = nV;
                        size_t parity = (nV & 1) ? i0 : 0;
                        for (size_t i = i0; i < nU; i++) {
                            u32 lim = pk + T - U[i];
                            while (j > 0 && V[j - 1] >= lim) j--;
                            parity ^= j;
                        }
                        for (size_t i = 0; i < i0; i++) {
                            u32 lim = T - U[i];
                            while (j > 0 && V[j - 1] >= lim) j--;
                            parity ^= j;
                        }
                        return (int)(parity & 1);
                    };

                    for (int d : active_d) {
                        u32 Xd = (u32)((n + c - (u64)d * B) & mask);
                        u32 sd = (u32)(((u64)A * Xd) & mask);
                        u32 rd = (sd + Q) & mask;
                        int fd = tildeG(rd) ^ tildeG(sd);
                        if ((u64)sd + Q >= pk) fd ^= G_pk;
                        ans ^= fd;
                    }
                }
            }
        }

        if (B > n / 11) break;
        B = M;
    }
    return ans & 1;
}

static int solve_mod5(u64 n, u64 c) {
    u32 pow5[15];
    pow5[0] = 1;
    int k = 0;
    u64 tmp_c = c;
    int c_dig[15] = {0};
    while (tmp_c > 0) {
        c_dig[k] = (int)(tmp_c % 5);
        tmp_c /= 5;
        k++;
        pow5[k] = pow5[k - 1] * 5;
    }
    u32 pk = pow5[k];
    int G_pk = (c + 1 == pk) ? 1 : 0;

    // Optimal partition of digits into I1, I2 minimizing 2*nU + nV (with nU <= nV)
    int best_mask = 0;
    u64 best_cost = ~0ULL;
    int total_masks = 1 << k;
    for (int msk = 0; msk < total_masks; msk++) {
        u64 p1 = 1, p2 = 1;
        for (int t = 0; t < k; t++) {
            int ch = 5 - c_dig[t];
            if ((msk >> t) & 1) p1 *= ch;
            else p2 *= ch;
        }
        if (p1 <= p2) {
            u64 cost = 2 * p1 + p2;
            if (cost < best_cost) {
                best_cost = cost;
                best_mask = msk;
            }
        }
    }

    vector<int> digU, digV;
    size_t nU = 1, nV = 1;
    for (int t = 0; t < k; t++) {
        if ((best_mask >> t) & 1) {
            digU.push_back(t);
            nU *= (5 - c_dig[t]);
        } else {
            digV.push_back(t);
            nV *= (5 - c_dig[t]);
        }
    }

    vector<u64> rawU, rawV, tmp;
    rawU.reserve(nU);
    rawV.reserve(nV);
    tmp.reserve(nV);
    vector<u32> U_val(nU), V_val(nV);
    vector<uint8_t> U_w(nU), prefU(nU + 1), prefV(nV + 1);

    vector<int> active_d;
    for (int d = 0; d <= 10; d++) if (alpha5[d]) active_d.push_back(d);

    auto binom5_u32 = [&](u32 N) -> int {
        int res = 1;
        for (int t = 0; t < k; t++) {
            int nd = N % 5;
            N /= 5;
            int ct = c_dig[t];
            if (nd < ct) return 0;
            res = mul5[res][C5[nd][ct]];
        }
        return res;
    };
    auto binom5 = [&](u64 N) -> int {
        return binom5_u32((u32)(N % pk));
    };

    auto build_set5 = [&](const vector<int>& digits, u32 A, vector<u64>& out) {
        out.clear();
        out.push_back(1); // val = 0, w = 1
        for (int t : digits) {
            int ct = c_dig[t];
            u32 step = (u32)((u64)A * pow5[t] % pk);
            size_t sz = out.size();
            int choices = 5 - ct;
            if (choices == 1) {
                u32 add = (u32)((u64)4 * step % pk);
                if (add != 0) {
                    for (size_t i = 0; i < sz; i++) {
                        u32 val = (u32)(out[i] >> 3) + add;
                        if (val >= pk) val -= pk;
                        out[i] = ((u64)val << 3) | (out[i] & 7);
                    }
                }
            } else {
                out.resize(sz * choices);
                u32 add_d = (u32)((u64)ct * step % pk);
                u32 cur_add = add_d;
                for (int k_idx = 1; k_idx < choices; k_idx++) {
                    cur_add += step;
                    if (cur_add >= pk) cur_add -= pk;
                    int d = ct + k_idx;
                    int m = C5[d][ct];
                    size_t base = (size_t)k_idx * sz;
                    for (size_t i = 0; i < sz; i++) {
                        u32 val = (u32)(out[i] >> 3) + cur_add;
                        if (val >= pk) val -= pk;
                        u64 w = mul5[out[i] & 7][m];
                        out[base + i] = ((u64)val << 3) | w;
                    }
                }
                if (add_d != 0) {
                    for (size_t i = 0; i < sz; i++) {
                        u32 val = (u32)(out[i] >> 3) + add_d;
                        if (val >= pk) val -= pk;
                        out[i] = ((u64)val << 3) | (out[i] & 7);
                    }
                }
            }
        }
    };

    int ans = 0;
    u64 B = 1;
    while (B <= n) {
        u64 M = B * 11;
        u64 q_n = n / M;
        u64 r_n = n % M;

        // 1. Partial block
        u64 base_pos = q_n * M;
        for (int d = 0; d <= 10; d++) {
            u64 L = base_pos + (u64)d * B;
            if (L > n) break;
            u64 R = min(n, L + B - 1);
            if (w5[d]) {
                int term = binom5(n - L + c) - binom5(n - R - 1 + c);
                if (term < 0) term += 5;
                ans = (ans + mul5[w5[d]][term]) % 5;
            }
        }

        // 2. Full blocks
        if (q_n > 0) {
            if (w5[10]) {
                int bterm = binom5(n + c) - binom5(r_n + c);
                if (bterm < 0) bterm += 5;
                ans = (ans + mul5[w5[10]][bterm]) % 5;
            }
            u32 Q = (u32)(q_n % pk);
            if (Q > 0) {
                u32 Mp = (u32)(M % pk);
                if ((u64)Q * active_d.size() * k <= (nU + nV) * 8) {
                    // Direct evaluation
                    for (int d : active_d) {
                        u32 val = (u32)((n + c - (u64)d * B) % pk);
                        int sum_d = 0;
                        for (u32 q = 0; q < Q; q++) {
                            sum_d += binom5_u32(val);
                            val = (val >= Mp) ? (val - Mp) : (val + pk - Mp);
                        }
                        ans = (ans + mul5[alpha5[d]][sum_d % 5]) % 5;
                    }
                } else {
                    // Meet-in-the-middle
                    u32 negM = pk - Mp;
                    u32 A = mod_inv(negM, pk);

                    build_set5(digU, A, rawU);
                    build_set5(digV, A, rawV);
                    radix_sort_u64_key3(rawU, tmp);
                    radix_sort_u64_key3(rawV, tmp);

                    prefU[0] = 0;
                    for (size_t i = 0; i < nU; i++) {
                        U_val[i] = (u32)(rawU[i] >> 3);
                        U_w[i] = (uint8_t)(rawU[i] & 7);
                        uint8_t s = prefU[i] + U_w[i];
                        prefU[i + 1] = (s >= 5) ? (s - 5) : s;
                    }
                    prefV[0] = 0;
                    for (size_t i = 0; i < nV; i++) {
                        V_val[i] = (u32)(rawV[i] >> 3);
                        uint8_t s = prefV[i] + (uint8_t)(rawV[i] & 7);
                        prefV[i + 1] = (s >= 5) ? (s - 5) : s;
                    }

                    auto tildeG = [&](u32 T) -> int {
                        size_t i0 = lower_bound(U_val.begin(), U_val.end(), T) - U_val.begin();
                        size_t j = nV;
                        u32 sum = (u32)prefU[i0] * prefV[nV];
                        for (size_t i = i0; i < nU; i++) {
                            u32 lim = pk + T - U_val[i];
                            while (j > 0 && V_val[j - 1] >= lim) j--;
                            sum += (u32)U_w[i] * prefV[j];
                        }
                        for (size_t i = 0; i < i0; i++) {
                            u32 lim = T - U_val[i];
                            while (j > 0 && V_val[j - 1] >= lim) j--;
                            sum += (u32)U_w[i] * prefV[j];
                        }
                        return (int)(sum % 5);
                    };

                    for (int d : active_d) {
                        u32 Xd = (u32)((n + c - (u64)d * B) % pk);
                        u32 sd = (u32)((u64)A * Xd % pk);
                        u64 sr = (u64)sd + Q;
                        u32 rd = (sr >= pk) ? (u32)(sr - pk) : (u32)sr;
                        int fd = tildeG(rd) - tildeG(sd);
                        if (sr >= pk) fd += G_pk;
                        fd %= 5;
                        if (fd < 0) fd += 5;
                        ans = (ans + mul5[alpha5[d]][fd]) % 5;
                    }
                }
            }
        }

        if (B > n / 11) break;
        B = M;
    }
    return ans;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init_tables();

    int T;
    if (!(cin >> T)) return 0;
    while (T--) {
        u64 n, c;
        cin >> n >> c;
        int e2 = solve_mod2(n, c);
        int e5 = solve_mod5(n, c);
        int e = (e5 % 2 == e2) ? e5 : (e5 + 5);
        cout << pow2_mod11[e] << '\n';
    }
    return 0;
}
