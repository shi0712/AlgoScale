#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace std;

namespace FastIO {
    static constexpr size_t BUF_SIZE = 1 << 16;
    char in_buf[BUF_SIZE];
    size_t in_pos = 0, in_len = 0;

    inline char next_char() {
        if (in_pos >= in_len) {
            in_len = fread(in_buf, 1, BUF_SIZE, stdin);
            in_pos = 0;
            if (in_len == 0) return 0;
        }
        return in_buf[in_pos++];
    }

    template <typename T>
    inline bool read_int(T& out) {
        char c = next_char();
        while (c && c <= ' ') c = next_char();
        if (!c) return false;
        T res = 0;
        while (c > ' ') {
            res = res * 10 + (c - '0');
            c = next_char();
        }
        out = res;
        return true;
    }

    char out_buf[BUF_SIZE];
    size_t out_pos = 0;

    inline void flush_out() {
        if (out_pos > 0) {
            fwrite(out_buf, 1, out_pos, stdout);
            out_pos = 0;
        }
    }

    inline void write_str(const char* s, size_t len) {
        if (out_pos + len > BUF_SIZE) {
            flush_out();
        }
        for (size_t i = 0; i < len; ++i) {
            out_buf[out_pos++] = s[i];
        }
    }
}  // namespace FastIO

int main() {
    int N, Q;
    if (!FastIO::read_int(N)) return 0;
    FastIO::read_int(Q);

    vector<int> suf(1000001, 0);
    int M = 0;
    long long S = 0;

    for (int i = 0; i < N; ++i) {
        int a;
        FastIO::read_int(a);
        suf[a]++;
        if (a > M) M = a;
        S += a;
    }

    // suf[x] = count of topping types with a_i >= x
    for (int x = M - 1; x >= 1; --x) {
        suf[x] += suf[x + 1];
    }

    // Mark covered K in [1, M] using a difference array
    vector<int> diff(M + 2, 0);
    for (int T = 1; T <= M; ++T) {
        int c = 0;
        for (int k = T; k <= M; k += T) {
            c += suf[k];
            if (c >= M) {
                c = M;
                break;
            }
        }
        int l = (M + T - 1) / T;
        if (l <= c) {
            diff[l]++;
            diff[c + 1]--;
        }
    }

    vector<uint8_t> ok(M + 1, 0);
    int cur = 0;
    for (int k = 1; k <= M; ++k) {
        cur += diff[k];
        if (cur > 0) ok[k] = 1;
    }

    for (int j = 0; j < Q; ++j) {
        long long K;
        FastIO::read_int(K);
        if (K <= S && (K >= M || ok[K])) {
            FastIO::write_str("YES\n", 4);
        } else {
            FastIO::write_str("NO\n", 3);
        }
    }

    FastIO::flush_out();
    return 0;
}
