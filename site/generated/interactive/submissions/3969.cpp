#include <bits/stdc++.h>
#include <unistd.h>
using namespace std;

static char TBL[256][8];
static inline void initTbl() {
    for (int b = 0; b < 256; ++b)
        for (int j = 0; j < 8; ++j)
            TBL[b][j] = char('0' + ((b >> j) & 1));
}

static inline void writeAll(const char* p, size_t n) {
    while (n) {
        ssize_t r = ::write(1, p, n);
        if (r < 0) { if (errno == EINTR) continue; break; }
        p += r; n -= (size_t)r;
    }
}

static char inbuf[1 << 16];
static int inPos = 0, inLen = 0;
static inline int readInt() {
    int c;
    for (;;) {
        if (inPos >= inLen) {
            { ssize_t r; do { r = ::read(0, inbuf, sizeof(inbuf)); } while (r < 0 && errno == EINTR); inLen = (int)r; }
            inPos = 0;
            if (inLen <= 0) return INT_MIN;
        }
        c = inbuf[inPos];
        if (c != ' ' && c != '\n' && c != '\r' && c != '\t') break;
        ++inPos;
    }
    int sign = 1;
    if (c == '-') { sign = -1; ++inPos; }
    int val = 0;
    for (;;) {
        if (inPos >= inLen) {
            { ssize_t r; do { r = ::read(0, inbuf, sizeof(inbuf)); } while (r < 0 && errno == EINTR); inLen = (int)r; }
            inPos = 0;
            if (inLen <= 0) break;
        }
        c = inbuf[inPos];
        if (c < '0' || c > '9') break;
        val = val * 10 + (c - '0');
        ++inPos;
    }
    return sign * val;
}

int main() {
    initTbl();
    int N = readInt();
    if (N == INT_MIN) return 0;
    int NW = (N + 63) >> 6;

    vector<uint64_t> cand((size_t)N * NW, ~0ULL);
    vector<uint64_t> refT((size_t)N * NW, 0);
    vector<int> cnt(N, N);
    vector<unsigned char> hasRef(N, 0), resolved(N, 0);
    vector<int> refC(N, 0);
    vector<int> resItem(N, -1), resBit(N, 0);
    vector<unsigned char> itemResolved(N, 0);
    vector<int> itemBit(N, 0);
    vector<int> ptr(N, 0);
    vector<uint64_t> T(NW, 0);
    vector<char> line((size_t)N + 16);
    vector<uint64_t> resMask(NW, 0), resBitMask(NW, 0), parityMask(NW, 0), validMask(NW, ~0ULL);

    // clear padding bits in candidate sets
    uint64_t lastMask = (N & 63) ? ((1ULL << (N & 63)) - 1) : ~0ULL;
    validMask[NW - 1] = lastMask;
    if (N & 63) {
        for (int d = 0; d < N; ++d) cand[(size_t)d * NW + (NW - 1)] &= lastMask;
    }
    for (int i = 0; i < N; ++i) if (i & 1) parityMask[i >> 6] |= 1ULL << (i & 63);

    vector<int> q;
    q.reserve(N + 8);

    auto resolveQueue = [&]() {
        size_t qh = 0;
        while (qh < q.size()) {
            int d = q[qh++];
            if (resolved[d] || !hasRef[d] || cnt[d] != 1) continue;
            uint64_t* cd = &cand[(size_t)d * NW];
            int it = -1;
            for (int w = 0; w < NW; ++w) {
                if (cd[w]) { it = w * 64 + __builtin_ctzll(cd[w]); break; }
            }
            int bit = (int)((refT[(size_t)d * NW + (it >> 6)] >> (it & 63)) & 1ULL) ^ refC[d];
            resolved[d] = 1;
            resItem[d] = it; resBit[d] = bit;
            itemResolved[it] = 1; itemBit[it] = bit;
            resMask[it >> 6] |= 1ULL << (it & 63);
            if (bit) resBitMask[it >> 6] |= 1ULL << (it & 63);
            else resBitMask[it >> 6] &= ~(1ULL << (it & 63));
            for (int e = 0; e < N; ++e) {
                if (resolved[e]) continue;
                uint64_t* ce = &cand[(size_t)e * NW];
                uint64_t mask = 1ULL << (it & 63);
                if (ce[it >> 6] & mask) {
                    ce[it >> 6] &= ~mask;
                    --cnt[e];
                    if (cnt[e] == 1 && hasRef[e]) q.push_back(e);
                }
            }
        }
        q.clear();
    };

    int kcur = 0;
    for (;;) {
        while (kcur < N && resolved[kcur]) ++kcur;
        if (kcur >= N) break;

        // Build query T
        if (!hasRef[kcur]) {
            for (int w = 0; w < NW; ++w) T[w] = parityMask[w];
        } else {
            uint64_t* rt = &refT[(size_t)kcur * NW];
            if (refC[kcur]) { for (int w = 0; w < NW; ++w) T[w] = ~rt[w]; }
            else { for (int w = 0; w < NW; ++w) T[w] = rt[w]; }
            int m = cnt[kcur];
            int s = m / 2;
            if (s < 1) s = 1;
            if (s >= m) s = m - 1;
            uint64_t* ck = &cand[(size_t)kcur * NW];
            int left = s;
            for (int w = 0; w < NW && left > 0; ++w) {
                uint64_t v = ck[w];
                while (v && left > 0) {
                    int b = __builtin_ctzll(v); v &= v - 1;
                    T[w] ^= (1ULL << b);
                    --left;
                }
            }
            int rc = refC[kcur];
            for (int w = 0; w < NW; ++w) {
                uint64_t freeBits = ~resMask[w] & ~ck[w] & validMask[w];
                while (freeBits) {
                    int b = __builtin_ctzll(freeBits); freeBits &= freeBits - 1;
                    int i = w * 64 + b;
                    int d = ptr[i];
                    while (d < N) {
                        if (!resolved[d] && (cand[(size_t)d * NW + w] & (1ULL << b))) break;
                        ++d;
                    }
                    ptr[i] = d;
                    int val;
                    if (d < N && hasRef[d]) {
                        val = (int)((refT[(size_t)d * NW + w] >> b) & 1ULL) ^ refC[d];
                    } else {
                        val = (int)((rt[w] >> b) & 1ULL) ^ rc;
                    }
                    if (val) T[w] |= (1ULL << b); else T[w] &= ~(1ULL << b);
                }
            }
        }
        for (int w = 0; w < NW; ++w) T[w] = (T[w] & ~resMask[w]) | resBitMask[w];

        // safety: ensure placed doors satisfied (they are set above, but double-check cheaply)
        // (itemResolved branch handles it)

        // write query
        line[0] = '?'; line[1] = ' ';
        int fullBytes = N >> 3;
        for (int bi = 0; bi < fullBytes; ++bi) {
            unsigned char bb = (unsigned char)((T[bi >> 3] >> ((bi & 7) * 8)) & 0xFF);
            memcpy(&line[2 + bi * 8], TBL[bb], 8);
        }
        for (int i = fullBytes * 8; i < N; ++i) {
            line[2 + i] = char('0' + ((T[i >> 6] >> (i & 63)) & 1ULL));
        }
        line[2 + N] = '\n';
        writeAll(line.data(), (size_t)N + 3);

        int a = readInt();
        if (a == INT_MIN) return 0;

        int lim = (a < 0) ? N - 1 : a;
        for (int d = kcur; d <= lim; ++d) {
            if (resolved[d]) continue;
            int c = (a < 0 || d < a) ? 0 : 1;
            if (!hasRef[d]) {
                hasRef[d] = 1;
                refC[d] = c;
                memcpy(&refT[(size_t)d * NW], T.data(), (size_t)NW * sizeof(uint64_t));
                if (cnt[d] == 1) q.push_back(d);
            } else {
                int rhs = refC[d] ^ c;
                uint64_t* cd = &cand[(size_t)d * NW];
                uint64_t* rt = &refT[(size_t)d * NW];
                int nc = 0;
                if (rhs) {
                    for (int w = 0; w < NW; ++w) {
                        uint64_t v = cd[w] & (T[w] ^ rt[w]);
                        cd[w] = v; nc += __builtin_popcountll(v);
                    }
                } else {
                    for (int w = 0; w < NW; ++w) {
                        uint64_t v = cd[w] & ~(T[w] ^ rt[w]);
                        cd[w] = v; nc += __builtin_popcountll(v);
                    }
                }
                cnt[d] = nc;
                if (nc == 1 && hasRef[d]) q.push_back(d);
            }
        }
        resolveQueue();
    }

    // output final answer
    string out;
    out.reserve((size_t)N * 6 + 8);
    out.push_back('!'); out.push_back(' ');
    for (int i = 0; i < N; ++i) out.push_back(char('0' + itemBit[i]));
    vector<int> doorOfItem(N, 0);
    for (int d = 0; d < N; ++d) doorOfItem[resItem[d]] = d;
    for (int i = 0; i < N; ++i) {
        out.push_back(' ');
        out += to_string(doorOfItem[i]);
    }
    out.push_back('\n');
    writeAll(out.data(), out.size());
    return 0;
}
