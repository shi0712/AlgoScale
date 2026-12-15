#include <bits/stdc++.h>
using namespace std;

class FastScanner {
    static constexpr int BUF_SIZE = 1 << 20;
    char buf[BUF_SIZE];
    int idx = 0, size = 0;

    char readChar() {
        if (idx >= size) {
            size = (int)fread(buf, 1, BUF_SIZE, stdin);
            idx = 0;
            if (size == 0) return 0;
        }
        return buf[idx++];
    }

public:
    template <class T>
    bool readInt(T &out) {
        char c;
        do {
            c = readChar();
            if (!c) return false;
        } while (c <= ' ');

        T sign = 1;
        if (c == '-') {
            sign = -1;
            c = readChar();
        }
        T val = 0;
        while (c >= '0' && c <= '9') {
            val = val * 10 + (c - '0');
            c = readChar();
        }
        out = val * sign;
        return true;
    }
};

int main() {
    FastScanner fs;

    int N, Q;
    if (!fs.readInt(N)) return 0;
    fs.readInt(Q);

    static int cnt[1000005];
    int A = 0;
    for (int i = 0; i < N; ++i) {
        int x;
        fs.readInt(x);
        ++cnt[x];
        if (x > A) A = x;
    }

    vector<int> suf(A + 2, 0);
    for (int x = A; x >= 1; --x) {
        suf[x] = suf[x + 1] + cnt[x];
    }

    // F[t] = sum_i floor(a_i / t) = sum_{m=t,2t,...} #{i : a_i >= m}
    vector<long long> F(A + 1, 0);
    for (int t = 1; t <= A; ++t) {
        long long s = 0;
        for (int m = t; m <= A; m += t) {
            s += suf[m];
        }
        F[t] = s;
    }

    string out;
    out.reserve((size_t)Q * 4);

    for (int j = 0; j < Q; ++j) {
        long long K;
        fs.readInt(K);

        // Smallest possible tastiness satisfying every a_i <= K*T.
        int T = (K >= (long long)A) ? 1 : (int)(((long long)A + K - 1) / K);

        if (F[T] >= K) {
            out += "YES\n";
        } else {
            out += "NO\n";
        }
    }

    fwrite(out.data(), 1, out.size(), stdout);
    return 0;
}
