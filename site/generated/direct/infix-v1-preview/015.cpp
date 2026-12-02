#include <bits/stdc++.h>
using namespace std;

class FastScanner {
    static const int BUFSIZE = 1 << 20;
    char buf[BUFSIZE];
    int idx, size;
    char getChar() {
        if (idx >= size) {
            size = fread(buf, 1, BUFSIZE, stdin);
            idx = 0;
            if (size == 0) return 0;
        }
        return buf[idx++];
    }
public:
    template<typename T>
    bool readInt(T &out) {
        char c;
        do {
            c = getChar();
            if (!c) return false;
        } while (c <= ' ');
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

uint64_t R[32];

void initR() {
    uint64_t seed = 123456789;
    for (int i = 0; i < 32; ++i) {
        seed += 0x9e3779b97f4a7c15;
        uint64_t z = seed;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9;
        z = (z ^ (z >> 27)) * 0x94d049bb133111eb;
        z = z ^ (z >> 31);
        R[i] = z;
    }
}

int main() {
    initR();
    FastScanner fs;
    int T;
    fs.readInt(T);
    vector<uint64_t> hashes;
    hashes.reserve(32000000);
    while (T--) {
        int n;
        fs.readInt(n);
        bool has_zero = false;
        hashes.clear();
        uint32_t basis[32] = {0};
        int pos[32] = {0};
        for (int r = 1; r <= n; ++r) {
            uint32_t a;
            fs.readInt(a);
            if (a == 0) has_zero = true;
            uint32_t x = a;
            int i = r;
            for (int bit = 31; bit >= 0; --bit) {
                if ((x >> bit) & 1) {
                    if (basis[bit] == 0) {
                        basis[bit] = x;
                        pos[bit] = i;
                        break;
                    }
                    if (pos[bit] < i) {
                        swap(x, basis[bit]);
                        swap(i, pos[bit]);
                    }
                    x ^= basis[bit];
                }
            }
            int m = 0;
            uint64_t keys[32];
            for (int bit = 0; bit < 32; ++bit) {
                if (basis[bit]) {
                    keys[m++] = ((uint64_t)pos[bit] << 32) | basis[bit];
                }
            }
            sort(keys, keys + m, greater<uint64_t>());
            uint32_t can[32] = {0};
            uint64_t H = 0;
            for (int k = 0; k < m; ++k) {
                uint32_t v = keys[k] & 0xFFFFFFFF;
                uint32_t xx = v;
                for (int bit = 31; bit >= 0; --bit) {
                    if ((xx >> bit) & 1) {
                        if (can[bit]) xx ^= can[bit];
                    }
                }
                if (xx == 0) continue;
                int p = 31 - __builtin_clz(xx);
                for (int j = p + 1; j < 32; ++j) {
                    if ((can[j] >> p) & 1) {
                        uint32_t old = can[j];
                        uint32_t nw = old ^ xx;
                        H += ((uint64_t)nw - old) * R[j];
                        can[j] = nw;
                    }
                }
                uint32_t old = can[p];
                uint32_t nw = xx;
                H += ((uint64_t)nw - old) * R[p];
                can[p] = nw;
                hashes.push_back(H);
            }
        }
        sort(hashes.begin(), hashes.end());
        long long ans = 0;
        for (size_t i = 0; i < hashes.size(); ++i) {
            if (i == 0 || hashes[i] != hashes[i-1]) ans++;
        }
        if (has_zero) ans++;
        printf("%lld\n", ans);
    }
    return 0;
}
