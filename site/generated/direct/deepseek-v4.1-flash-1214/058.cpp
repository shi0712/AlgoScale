#include <bits/stdc++.h>
using namespace std;

class FastInput {
    static constexpr int BUF_SIZE = 1 << 20;
    char buf[BUF_SIZE];
    int pos = 0, len = 0;

    inline char getChar() {
        if (pos == len) {
            len = static_cast<int>(fread(buf, 1, BUF_SIZE, stdin));
            pos = 0;
            if (len == 0) return 0;
        }
        return buf[pos++];
    }

public:
    template <class T>
    inline void readInt(T& out) {
        char c = getChar();
        while (c < '0' || c > '9') c = getChar();

        T value = 0;
        while (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            c = getChar();
        }
        out = value;
    }
};

static constexpr int MAX_A = 1'000'000 + 2;
static int cnt[MAX_A];
static long long F[MAX_A];

int main() {
    FastInput in;

    int N, Q;
    in.readInt(N);
    in.readInt(Q);

    int M = 0;
    long long S = 0;

    for (int i = 0; i < N; ++i) {
        int x;
        in.readInt(x);
        ++cnt[x];
        if (x > M) M = x;
        S += x;
    }

    // cnt[x] becomes the number of topping types with a_i >= x.
    for (int x = M - 1; x >= 1; --x) {
        cnt[x] += cnt[x + 1];
    }

    // F(t) = sum_i floor(a_i / t)
    //      = sum_{q >= 1} count(a_i >= q * t).
    F[1] = S;
    for (int t = 2; t <= M; ++t) {
        long long sum = 0;
        for (int y = t; y <= M; y += t) {
            sum += cnt[y];
        }
        F[t] = sum;
    }

    string output;
    output.reserve(static_cast<size_t>(Q) * 4);

    for (int qi = 0; qi < Q; ++qi) {
        long long K;
        in.readInt(K);

        // The smallest possible common tastiness is ceil(M / K).
        long long T = (static_cast<long long>(M) - 1) / K + 1;

        // Feasible iff each cake can get a topping entry equal to T.
        bool ok = (F[T] >= K);
        output += ok ? "YES\n" : "NO\n";
    }

    fwrite(output.data(), 1, output.size(), stdout);
    return 0;
}
