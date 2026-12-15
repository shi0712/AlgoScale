#include <bits/stdc++.h>
#include <unistd.h>
using namespace std;

static inline int pc64(uint64_t x) {
    x = x - ((x >> 1) & 0x5555555555555555ULL);
    x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    x = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
    return (int)((x * 0x0101010101010101ULL) >> 56);
}

static char inbuf[4096];
static int inpos = 0, inlen = 0;
static inline int getch() {
    if (inpos >= inlen) {
        inlen = (int)read(0, inbuf, sizeof(inbuf));
        if (inlen <= 0) return -1;
        inpos = 0;
    }
    return (unsigned char)inbuf[inpos++];
}
static inline int readInt() {
    int c;
    int sign = 1;
    int val = 0;
    while (true) {
        c = getch();
        if (c < 0) return -1;
        if (c == '-') { sign = -1; break; }
        if (c >= '0' && c <= '9') { val = c - '0'; break; }
    }
    while (true) {
        c = getch();
        if (c < 0) return -1;
        if (c >= '0' && c <= '9') val = val * 10 + (c - '0');
        else break;
    }
    return val * sign;
}

static char outbuf[64];
static inline void writeLine(const char *s, int len) {
    int off = 0;
    while (off < len) {
        ssize_t w = write(1, s + off, len - off);
        if (w <= 0) break;
        off += (int)w;
    }
}

static inline int appendInt(char *buf, int pos, int x) {
    if (x == 0) { buf[pos++] = '0'; return pos; }
    char tmp[12];
    int t = 0;
    while (x > 0) { tmp[t++] = char('0' + x % 10); x /= 10; }
    while (t > 0) buf[pos++] = tmp[--t];
    return pos;
}

int main() {
    int n = readInt();
    if (n <= 0) return 0;

    vector<int> rankAt(n, 0);
    vector<unsigned char> pref(n + 2, 0), newPref(n + 2, 0);

    int Wmax = (n + 64) / 64;
    vector<uint64_t> rows((size_t)(n + 1) * Wmax, 0);
    vector<uint64_t> cur(Wmax, 0);
    vector<uint64_t> S(Wmax, 0);

    for (int k = n - 1; k >= 0; --k) {
        int b = n - 1 - k; // size of already known suffix
        int v = 0;

        if (b > 0) {
            int W = (b + 64) / 64; // enough for b+1 candidate bits 0..b
            fill(cur.begin(), cur.begin() + W, 0ULL);

            for (int t = 1; t <= b; ++t) {
                int x = rankAt[k + t]; // rank in 0..b-1
                int start = x + 1;
                int wi = start >> 6;
                int off = start & 63;
                if (wi < W) {
                    if (off) cur[wi] ^= (~0ULL << off);
                    else cur[wi] ^= ~0ULL;
                    for (int w = wi + 1; w < W; ++w) cur[w] ^= ~0ULL;
                }
                memcpy(rows.data() + (size_t)t * W, cur.data(), (size_t)W * sizeof(uint64_t));
            }

            for (int w = 0; w < W; ++w) S[w] = ~0ULL;
            int rem = (b + 1) & 63;
            if (rem) S[W - 1] = (1ULL << rem) - 1;
            else S[W - 1] = ~0ULL;

            int m = b + 1;
            while (m > 1) {
                int bestDiff = INT_MAX;
                int bestT = -1;
                for (int t = 1; t <= b; ++t) {
                    const uint64_t *row = rows.data() + (size_t)t * W;
                    int c1 = 0;
                    for (int w = 0; w < W; ++w)
                        c1 += pc64(row[w] & S[w]);
                    int diff = (2 * c1 >= m) ? (2 * c1 - m) : (m - 2 * c1);
                    if (diff < bestDiff) {
                        bestDiff = diff;
                        bestT = t;
                        if (diff <= 1) break;
                    }
                }

                // Query interval [k, k + bestT] (0-indexed) -> 1-indexed
                int pos = 0;
                outbuf[pos++] = '?';
                outbuf[pos++] = ' ';
                pos = appendInt(outbuf, pos, k + 1);
                outbuf[pos++] = ' ';
                pos = appendInt(outbuf, pos, k + bestT + 1);
                outbuf[pos++] = '\n';
                writeLine(outbuf, pos);

                int resp = readInt();
                if (resp < 0) return 0;
                int q = resp ^ (int)pref[bestT];

                const uint64_t *row = rows.data() + (size_t)bestT * W;
                int newM = 0;
                if (q) {
                    for (int w = 0; w < W; ++w) {
                        S[w] &= row[w];
                        newM += pc64(S[w]);
                    }
                } else {
                    for (int w = 0; w < W; ++w) {
                        S[w] &= ~row[w];
                        newM += pc64(S[w]);
                    }
                }
                m = newM;
            }

            // extract v
            v = 0;
            for (int w = 0; w < W; ++w) {
                if (S[w]) {
                    v = w * 64 + __builtin_ctzll(S[w]);
                    break;
                }
            }

            // compute new prefix inversion parities for suffix starting at k
            newPref[0] = 0;
            for (int t = 1; t <= b + 1; ++t) {
                int s = t - 1;
                int C = 0;
                if (s > 0) {
                    const uint64_t *row = rows.data() + (size_t)s * W;
                    C = (int)((row[v >> 6] >> (v & 63)) & 1ULL);
                }
                newPref[t] = pref[s] ^ (unsigned char)C;
            }
            for (int t = 0; t <= b + 1; ++t) pref[t] = newPref[t];
        } else {
            // b == 0: suffix length becomes 1, prefix parities both 0
            pref[0] = 0;
            pref[1] = 0;
            v = 0;
        }

        rankAt[k] = v;
        for (int i = k + 1; i < n; ++i) {
            if (rankAt[i] >= v) ++rankAt[i];
        }
    }

    // output final permutation in one write
    static char ansbuf[20000];
    int pos = 0;
    ansbuf[pos++] = '!';
    for (int i = 0; i < n; ++i) {
        ansbuf[pos++] = ' ';
        pos = appendInt(ansbuf, pos, rankAt[i] + 1);
    }
    ansbuf[pos++] = '\n';
    writeLine(ansbuf, pos);
    return 0;
}
