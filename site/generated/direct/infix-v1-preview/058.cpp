#include <cstdio>
#include <cstring>
#include <algorithm>
using namespace std;

const int MAXA = 1000000;
int cnt[MAXA + 1];
int pref[MAXA + 1];
long long F[MAXA + 1];

class FastInput {
    static const int BUFSIZE = 1 << 20;
    int idx, size;
    char buf[BUFSIZE];
public:
    FastInput() : idx(0), size(0) {}
    inline char getChar() {
        if (idx >= size) {
            size = fread(buf, 1, BUFSIZE, stdin);
            idx = 0;
            if (size == 0) return 0;
        }
        return buf[idx++];
    }
    template<typename T>
    bool readInt(T &out) {
        char c = getChar();
        if (!c) return false;
        while (c <= ' ') {
            c = getChar();
            if (!c) return false;
        }
        T sign = 1;
        if (c == '-') {
            sign = -1;
            c = getChar();
        }
        T num = 0;
        while (c > ' ') {
            num = num * 10 + (c - '0');
            c = getChar();
        }
        out = num * sign;
        return true;
    }
};

class FastOutput {
    static const int BUFSIZE = 1 << 20;
    int idx;
    char buf[BUFSIZE];
public:
    FastOutput() : idx(0) {}
    ~FastOutput() { flush(); }
    inline void flush() {
        if (idx) {
            fwrite(buf, 1, idx, stdout);
            idx = 0;
        }
    }
    inline void writeChar(char c) {
        if (idx == BUFSIZE) flush();
        buf[idx++] = c;
    }
    void writeString(const char* s) {
        while (*s) writeChar(*s++);
    }
};

int main() {
    FastInput in;
    FastOutput out;
    
    int N, Q;
    in.readInt(N);
    in.readInt(Q);
    
    int M = 0;
    long long S = 0;
    for (int i = 0; i < N; ++i) {
        int a;
        in.readInt(a);
        cnt[a]++;
        if (a > M) M = a;
        S += a;
    }
    
    pref[0] = 0;
    for (int i = 1; i <= M; ++i) {
        pref[i] = pref[i-1] + cnt[i];
    }
    
    for (int T = 1; T <= M; ++T) {
        long long sum = 0;
        int l = T;
        for (int m = 1; l <= M; ++m, l += T) {
            int r = l + T - 1;
            if (r > M) r = M;
            int c = pref[r] - pref[l-1];
            sum += 1LL * c * m;
        }
        F[T] = sum;
    }
    
    for (int q = 0; q < Q; ++q) {
        long long K;
        in.readInt(K);
        long long L = (M + K - 1) / K;
        if (F[(int)L] >= K) {
            out.writeString("YES\n");
        } else {
            out.writeString("NO\n");
        }
    }
    
    out.flush();
    return 0;
}
