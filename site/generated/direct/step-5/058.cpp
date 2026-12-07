#include <bits/stdc++.h>
using namespace std;

class FastInput {
    static constexpr int SIZE = 1 << 20;
    char buffer[SIZE];
    int pos = 0, len = 0;

    inline char getChar() {
        if (pos == len) {
            len = static_cast<int>(fread(buffer, 1, SIZE, stdin));
            pos = 0;
            if (len == 0) return 0;
        }
        return buffer[pos++];
    }

public:
    template <typename T>
    bool read(T &x) {
        char c = getChar();
        while (c != 0 && c <= ' ') c = getChar();
        if (c == 0) return false;

        x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return true;
    }
};

int main() {
    FastInput input;

    int N, Q;
    if (!input.read(N)) return 0;
    input.read(Q);

    const int LIMIT = 1'000'000;
    vector<int> ge(LIMIT + 2, 0);

    int A = 0;
    for (int i = 0; i < N; ++i) {
        int a;
        input.read(a);
        ++ge[a];
        A = max(A, a);
    }

    // ge[v] = number of i such that a_i >= v
    for (int v = A - 1; v >= 1; --v) {
        ge[v] += ge[v + 1];
    }

    // F[t] = sum_i floor(a_i / t)
    vector<long long> F(A + 1);
    for (int t = 1; t <= A; ++t) {
        long long sum = 0;
        for (int m = t; m <= A; m += t) {
            sum += ge[m];
        }
        F[t] = sum;
    }

    string output;
    output.reserve(static_cast<size_t>(Q) * 4);

    for (int i = 0; i < Q; ++i) {
        long long K;
        input.read(K);

        long long T = (static_cast<long long>(A) + K - 1) / K;

        if (F[static_cast<int>(T)] >= K) {
            output.append("YES\n", 4);
        } else {
            output.append("NO\n", 3);
        }
    }

    fwrite(output.data(), 1, output.size(), stdout);
    return 0;
}
