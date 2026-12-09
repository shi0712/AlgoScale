#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

struct Key {
    uint32_t lo;
    uint32_t hi;
    uint32_t mask;
};

static uint64_t SEED;

static inline uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static inline uint64_t hash_row(uint8_t p, uint32_t v) {
    uint64_t x = (((uint64_t)p << 32) | v) ^ SEED;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static int64_t count_distinct(std::vector<Key>& v, std::vector<Key>& tmp) {
    size_t sz = v.size();
    if (sz <= 1) return (int64_t)sz;
    if (sz <= 64) {
        std::sort(v.begin(), v.end(), [](const Key& a, const Key& b) {
            if (a.lo != b.lo) return a.lo < b.lo;
            if (a.hi != b.hi) return a.hi < b.hi;
            return a.mask < b.mask;
        });
        int64_t cnt = 1;
        for (size_t i = 1; i < sz; ++i) {
            if (v[i].lo != v[i - 1].lo || v[i].hi != v[i - 1].hi || v[i].mask != v[i - 1].mask) {
                ++cnt;
            }
        }
        return cnt;
    }

    tmp.resize(sz);
    uint32_t cnt0[2048] = {};
    uint32_t cnt1[2048] = {};
    uint32_t cnt2[1024] = {};

    for (size_t i = 0; i < sz; ++i) {
        uint32_t x = v[i].lo;
        ++cnt0[x & 2047u];
        ++cnt1[(x >> 11) & 2047u];
        ++cnt2[x >> 22];
    }

    uint32_t sum0 = 0, sum1 = 0, sum2 = 0;
    for (int i = 0; i < 2048; ++i) {
        uint32_t t = cnt0[i]; cnt0[i] = sum0; sum0 += t;
        t = cnt1[i]; cnt1[i] = sum1; sum1 += t;
    }
    for (int i = 0; i < 1024; ++i) {
        uint32_t t = cnt2[i]; cnt2[i] = sum2; sum2 += t;
    }

    for (size_t i = 0; i < sz; ++i) {
        tmp[cnt0[v[i].lo & 2047u]++] = v[i];
    }
    for (size_t i = 0; i < sz; ++i) {
        v[cnt1[(tmp[i].lo >> 11) & 2047u]++] = tmp[i];
    }
    for (size_t i = 0; i < sz; ++i) {
        tmp[cnt2[v[i].lo >> 22]++] = v[i];
    }

    int64_t distinct = 0;
    size_t i = 0;
    while (i < sz) {
        size_t j = i + 1;
        uint32_t cur_lo = tmp[i].lo;
        while (j < sz && tmp[j].lo == cur_lo) ++j;
        if (j - i == 1) {
            ++distinct;
        } else {
            uint32_t h0 = tmp[i].hi, m0 = tmp[i].mask;
            bool all_same = true;
            for (size_t k = i + 1; k < j; ++k) {
                if (tmp[k].hi != h0 || tmp[k].mask != m0) {
                    all_same = false;
                    break;
                }
            }
            if (all_same) {
                ++distinct;
            } else {
                std::sort(tmp.begin() + i, tmp.begin() + j, [](const Key& a, const Key& b) {
                    if (a.hi != b.hi) return a.hi < b.hi;
                    return a.mask < b.mask;
                });
                ++distinct;
                for (size_t k = i + 1; k < j; ++k) {
                    if (tmp[k].hi != tmp[k - 1].hi || tmp[k].mask != tmp[k - 1].mask) {
                        ++distinct;
                    }
                }
            }
        }
        i = j;
    }
    return distinct;
}

static std::vector<uint32_t> a;
static std::vector<uint32_t> bucket1;
static std::vector<Key> buckets[32];
static std::vector<Key> tmp_buf;

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    SEED = splitmix64(
        (uint64_t)std::chrono::steady_clock::now().time_since_epoch().count() ^
        0x243f6a8885a308d3ULL
    );

    int T;
    if (!(std::cin >> T)) return 0;

    while (T--) {
        int n;
        std::cin >> n;
        a.resize(n + 1);
        for (int i = 1; i <= n; ++i) {
            std::cin >> a[i];
        }

        uint32_t basis[32] = {};
        int pos[32] = {};
        int order[32];
        int order_len = 0;

        bool has_zero = false;
        bool has_full = false;
        int max_dim = 0;
        bucket1.clear();

        uint32_t rref_b[32];
        uint32_t rref_pb[32];
        uint8_t rref_piv[32];
        uint64_t rref_rh[32];

        for (int r = 1; r <= n; ++r) {
            uint32_t val = a[r];
            if (val == 0) {
                has_zero = true;
                continue;
            }
            bucket1.push_back(val);

            uint32_t x = val;
            int p = r;
            while (x) {
                int bit = 31 - __builtin_clz(x);
                if (!basis[bit]) {
                    basis[bit] = x;
                    pos[bit] = p;
                    p = 0;
                    break;
                }
                if (p > pos[bit]) {
                    std::swap(x, basis[bit]);
                    std::swap(p, pos[bit]);
                }
                x ^= basis[bit];
            }
            int last_p = p;

            int m;
            if (last_p == 0) {
                for (int i = order_len; i > 0; --i) order[i] = order[i - 1];
                order[0] = r;
                ++order_len;
                m = order_len;
            } else {
                int idx = 0;
                while (order[idx] != last_p) ++idx;
                for (int i = idx; i > 0; --i) order[i] = order[i - 1];
                order[0] = r;
                m = idx + 1;
            }

            if (m == 32) has_full = true;
            if (m < 2) continue;

            int limit = (m == 32) ? 31 : m;
            if (limit > max_dim) max_dim = limit;

            uint8_t p0 = (uint8_t)__builtin_ctz(val);
            uint32_t pb0 = 1u << p0;
            rref_b[0] = val;
            rref_piv[0] = p0;
            rref_pb[0] = pb0;
            uint64_t cur_hash = hash_row(p0, val);
            rref_rh[0] = cur_hash;
            uint32_t piv_mask = pb0;

            for (int k = 1; k < limit; ++k) {
                uint32_t cur = a[order[k]];
                for (int j = 0; j < k; ++j) {
                    if (cur & rref_pb[j]) cur ^= rref_b[j];
                }
                uint8_t piv = (uint8_t)__builtin_ctz(cur);
                uint32_t pb = 1u << piv;
                for (int j = 0; j < k; ++j) {
                    if (rref_b[j] & pb) {
                        cur_hash ^= rref_rh[j];
                        rref_b[j] ^= cur;
                        uint64_t nh = hash_row(rref_piv[j], rref_b[j]);
                        rref_rh[j] = nh;
                        cur_hash ^= nh;
                    }
                }
                rref_b[k] = cur;
                rref_piv[k] = piv;
                rref_pb[k] = pb;
                uint64_t nh = hash_row(piv, cur);
                rref_rh[k] = nh;
                cur_hash ^= nh;
                piv_mask |= pb;

                buckets[k + 1].push_back({(uint32_t)cur_hash, (uint32_t)(cur_hash >> 32), piv_mask});
            }
        }

        int64_t ans = (has_zero ? 1 : 0) + (has_full ? 1 : 0);

        if (!bucket1.empty()) {
            std::sort(bucket1.begin(), bucket1.end());
            ans += (int64_t)(std::unique(bucket1.begin(), bucket1.end()) - bucket1.begin());
        }

        for (int d = 2; d <= max_dim; ++d) {
            ans += count_distinct(buckets[d], tmp_buf);
            buckets[d].clear();
        }

        std::cout << ans << '\n';
    }

    return 0;
}
