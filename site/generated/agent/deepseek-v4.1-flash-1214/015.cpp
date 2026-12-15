#include <bits/stdc++.h>
using namespace std;
using u32 = uint32_t;
using u64 = uint64_t;

// ---------- fast input ----------
static const int BUFSZ = 1 << 20;
static char inbuf[BUFSZ];
static int inpos = 0, inlen = 0;
static inline char readChar() {
    if (inpos >= inlen) {
        inlen = (int)fread(inbuf, 1, BUFSZ, stdin);
        inpos = 0;
        if (inlen <= 0) return 0;
    }
    return inbuf[inpos++];
}
static inline u32 readU32() {
    char c = readChar();
    while (c < '0' || c > '9') c = readChar();
    u32 x = 0;
    while (c >= '0' && c <= '9') {
        x = x * 10u + (u32)(c - '0');
        c = readChar();
    }
    return x;
}

// ---------- fast output ----------
static char outbuf[BUFSZ];
static int outpos = 0;
static inline void flushOut() {
    if (outpos) { fwrite(outbuf, 1, outpos, stdout); outpos = 0; }
}
static inline void writeInt(u64 x) {
    if (outpos + 32 > BUFSZ) flushOut();
    char tmp[24];
    int l = 0;
    if (x == 0) tmp[l++] = '0';
    while (x) { tmp[l++] = char('0' + x % 10); x /= 10; }
    while (l) outbuf[outpos++] = tmp[--l];
    outbuf[outpos++] = '\n';
}

// ---------- GF(2^64) arithmetic, polynomial x^64+x^4+x^3+x+1 ----------
static u64 RED[16];
static inline u64 gfmul_soft(u64 a, u64 b) {
    // 4-bit window Horner
    u64 m[16];
    m[0] = 0;
    m[1] = a;
    // xtime
    auto xt = [](u64 v) -> u64 {
        u64 top = v >> 63;
        v <<= 1;
        if (top) v ^= 0x1BULL;
        return v;
    };
    m[2] = xt(a);
    m[4] = xt(m[2]);
    m[8] = xt(m[4]);
    for (int i = 1; i < 16; ++i)
        if ((i & (i - 1)) != 0) m[i] = m[i & (i - 1)] ^ m[i & -i];
    // note: above recurrence uses lowest set bit and rest
    u64 res = 0;
    // b has 64 bits = 16 nibbles, process from highest nibble to lowest
    for (int sh = 60; sh >= 0; sh -= 4) {
        // res = res * x^4 mod P
        u64 hi = res >> 60;
        res = (res << 4) ^ RED[hi];
        res ^= m[(b >> sh) & 15];
    }
    return res;
}

#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
__attribute__((target("pclmul,sse2")))
static u64 gfmul_hw(u64 a, u64 b) {
    __m128i va = _mm_set_epi64x(0, (long long)a);
    __m128i vb = _mm_set_epi64x(0, (long long)b);
    __m128i p = _mm_clmulepi64_si128(va, vb, 0x00);
    u64 lo = (u64)_mm_cvtsi128_si64(p);
    u64 hi = (u64)_mm_cvtsi128_si64(_mm_srli_si128(p, 8));
    u64 lowpart = hi ^ (hi << 1) ^ (hi << 3) ^ (hi << 4);
    u64 hpart = (hi >> 63) ^ (hi >> 61) ^ (hi >> 60);
    return lo ^ lowpart ^ RED[hpart & 15];
}
#endif

static bool useHw = false;
static inline u64 gfmul(u64 a, u64 b) {
#if defined(__x86_64__) || defined(__i386__)
    if (useHw) return gfmul_hw(a, b);
#endif
    return gfmul_soft(a, b);
}

// ---------- random tables for subspace hash ----------
static u64 TA1[4][256], TB1[4][256];
static u64 TA2[4][256], TB2[4][256];

static inline u64 splitmix64(u64 &x) {
    u64 z = (x += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static void initHash() {
    for (int h = 0; h < 16; ++h) {
        u64 r = 0;
        for (int i = 0; i < 4; ++i)
            if ((h >> i) & 1) r ^= 0x1BULL << i;
        RED[h] = r;
    }
    u64 seed = (u64)chrono::steady_clock::now().time_since_epoch().count();
    seed ^= (u64)(uintptr_t)&seed * 0x9e3779b97f4a7c15ULL;
    u64 A1[32], B1[32], A2[32], B2[32];
    for (int i = 0; i < 32; ++i) {
        A1[i] = splitmix64(seed);
        B1[i] = splitmix64(seed);
        A2[i] = splitmix64(seed);
        B2[i] = splitmix64(seed);
    }
    for (int pos = 0; pos < 4; ++pos) {
        for (int v = 0; v < 256; ++v) {
            u64 a1 = 0, b1 = 0, a2 = 0, b2 = 0;
            for (int bit = 0; bit < 8; ++bit) {
                if ((v >> bit) & 1) {
                    int idx = pos * 8 + bit;
                    a1 ^= A1[idx]; b1 ^= B1[idx];
                    a2 ^= A2[idx]; b2 ^= B2[idx];
                }
            }
            TA1[pos][v] = a1; TB1[pos][v] = b1;
            TA2[pos][v] = a2; TB2[pos][v] = b2;
        }
    }
#if defined(__x86_64__) || defined(__i386__)
    __builtin_cpu_init();
    useHw = __builtin_cpu_supports("pclmul") != 0;
#endif
}

static inline u64 sumT(u64 tab[4][256], u32 x) {
    return tab[0][x & 255] ^ tab[1][(x >> 8) & 255] ^
           tab[2][(x >> 16) & 255] ^ tab[3][x >> 24];
}

// ---------- state of one subspace in RREF ----------
struct State {
    u32 row[32];
    u32 col[32];
    u32 mask;
    u64 h1, h2;
};

static State pool[32];

struct Key {
    u64 a, b;
};

static inline void insertState(State &st, u32 r) {
    int p = 31 - __builtin_clz(r);
    u32 u = st.col[p] | (1u << p);
    u64 sa1 = sumT(TA1, u), sb1 = sumT(TB1, r);
    u64 sa2 = sumT(TA2, u), sb2 = sumT(TB2, r);
    st.h1 ^= gfmul(sa1, sb1);
    st.h2 ^= gfmul(sa2, sb2);
    u32 t = u;
    while (t) {
        int q = __builtin_ctz(t);
        st.row[q] ^= r;
        t &= t - 1;
    }
    t = r;
    while (t) {
        int j = __builtin_ctz(t);
        st.col[j] ^= u;
        t &= t - 1;
    }
    st.mask |= (1u << p);
}

static inline void resetState(State &st) {
    for (int i = 0; i < 32; ++i) { st.row[i] = 0; st.col[i] = 0; }
    st.mask = 0;
    st.h1 = st.h2 = 0;
}

// ---------- bucket sorting/counting ----------
static vector<Key> buckets[33];
static vector<Key> tmpBuf;
static u32 cnt16[1 << 16];

static bool keyLess(const Key &x, const Key &y) {
    return x.a < y.a || (x.a == y.a && x.b < y.b);
}
static inline bool keyEq(const Key &x, const Key &y) {
    return x.a == y.a && x.b == y.b;
}
static inline u32 getDigit(const Key &k, int pass) {
    switch (pass) {
        case 0: return (u32)(k.a & 0xFFFF);
        case 1: return (u32)((k.a >> 16) & 0xFFFF);
        case 2: return (u32)((k.a >> 32) & 0xFFFF);
        case 3: return (u32)(k.a >> 48);
        case 4: return (u32)(k.b & 0xFFFF);
        case 5: return (u32)((k.b >> 16) & 0xFFFF);
        case 6: return (u32)((k.b >> 32) & 0xFFFF);
        default: return (u32)(k.b >> 48);
    }
}

static u64 countDistinct(vector<Key> &v) {
    size_t n = v.size();
    if (n == 0) return 0;
    if (n == 1) { v.clear(); return 1; }
    if (n < 16384) {
        sort(v.begin(), v.end(), keyLess);
        u64 ans = 1;
        for (size_t i = 1; i < n; ++i)
            if (!keyEq(v[i], v[i - 1])) ++ans;
        v.clear();
        return ans;
    }
    // radix sort 8 passes of 16 bits, ending in sortedBuf
    if (tmpBuf.size() < n) tmpBuf.resize(n);
    Key *src = v.data();
    Key *dst = tmpBuf.data();
    for (int pass = 0; pass < 8; ++pass) {
        memset(cnt16, 0, sizeof(cnt16));
        for (size_t i = 0; i < n; ++i) ++cnt16[getDigit(src[i], pass)];
        u32 sum = 0;
        for (int i = 0; i < (1 << 16); ++i) {
            u32 c = cnt16[i];
            cnt16[i] = sum;
            sum += c;
        }
        for (size_t i = 0; i < n; ++i) {
            u32 d = getDigit(src[i], pass);
            dst[cnt16[d]++] = src[i];
        }
        swap(src, dst);
    }
    u64 ans = 1;
    for (size_t i = 1; i < n; ++i)
        if (!keyEq(src[i], src[i - 1])) ++ans;
    v.clear();
    return ans;
}

// ---------- generate candidates for one test ----------
int main() {
    initHash();
    u32 T = readU32();
    for (u32 tc = 0; tc < T; ++tc) {
        u32 n = readU32();
        // reserve buckets if needed
        for (int d = 1; d <= 32; ++d) {
            if (buckets[d].capacity() < n)
                buckets[d].reserve(n);
        }
        int m = 0;
        int ord[32];
        u32 usedMask = 0;
        bool seenZero = false;

        u32 rems[33];

        for (u32 ri = 0; ri < n; ++ri) {
            u32 a = readU32();
            if (a == 0) {
                seenZero = true;
                continue;
            }
            // reduction pass over current chain
            u32 rem = a;
            rems[0] = a;
            int j = -1;
            u32 prevMask = 0;
            for (int d = 1; d <= m; ++d) {
                State &st = pool[ord[d - 1]];
                int p = __builtin_ctz(st.mask ^ prevMask);
                if ((rem >> p) & 1u) rem ^= st.row[p];
                prevMask = st.mask;
                rems[d] = rem;
                if (rem == 0) { j = d; break; }
            }
            bool found = (j != -1);
            if (!found) j = m + 1;

            if (found && j == 1) {
                // chain unchanged
                continue;
            }

            if (found) {
                // j <= m
                // mutate old U_1 .. U_{j-2}
                for (int d = 1; d <= j - 2; ++d) {
                    State &st = pool[ord[d - 1]];
                    insertState(st, rems[d]);
                    buckets[d + 1].push_back({st.h1, st.h2});
                }
                int dropSlot = ord[j - 2];
                // reset dropSlot for B1
                resetState(pool[dropSlot]);
                insertState(pool[dropSlot], a);
                buckets[1].push_back({pool[dropSlot].h1, pool[dropSlot].h2});
                // reorder prefix ord[0..j-2] rotate right by 1
                for (int i = j - 2; i >= 1; --i) ord[i] = ord[i - 1];
                ord[0] = dropSlot;
                // m unchanged
            } else {
                // j == m+1, a not in U_m
                // mutate all old states U_1..U_m
                for (int d = 1; d <= m; ++d) {
                    State &st = pool[ord[d - 1]];
                    insertState(st, rems[d]);
                    buckets[d + 1].push_back({st.h1, st.h2});
                }
                // allocate new slot for B1
                int newSlot = __builtin_ctz(~usedMask);
                usedMask |= (1u << newSlot);
                resetState(pool[newSlot]);
                insertState(pool[newSlot], a);
                buckets[1].push_back({pool[newSlot].h1, pool[newSlot].h2});
                // shift ord right by 1
                for (int i = m; i >= 1; --i) ord[i] = ord[i - 1];
                ord[0] = newSlot;
                ++m;
            }
        }

        u64 answer = 0;
        // count distinct per dimension
        for (int d = 1; d <= 32; ++d) {
            if (!buckets[d].empty()) answer += countDistinct(buckets[d]);
        }
        if (seenZero) ++answer;
        writeInt(answer);
    }
    flushOut();
    return 0;
}
