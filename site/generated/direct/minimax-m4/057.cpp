#include <bits/stdc++.h>
using namespace std;

constexpr int MOD = 998244353;
constexpr int MAXN = 1000000;

int par_[MAXN + 5];
int first_[MAXN + 5];
int next_[MAXN + 5];

int height_[MAXN + 5];
int sub_[MAXN + 5];
int offset_[MAXN + 5];

int down_[2 * MAXN + 5];
int outside_[2 * MAXN + 5];

int fact_[MAXN + 5];
int invfact_[MAXN + 5];
int choose_[MAXN + 5];

int layer_[MAXN + 5];
int zero_[MAXN + 5];
int acc_[MAXN + 5];

int currentN;

struct FastInput {
    static constexpr int BUFFER_SIZE = 1 << 20;
    char buffer[BUFFER_SIZE];
    int pos = 0;
    int len = 0;

    char getChar() {
        if (pos == len) {
            len = static_cast<int>(fread(buffer, 1, BUFFER_SIZE, stdin));
            pos = 0;
            if (len == 0) return 0;
        }
        return buffer[pos++];
    }

    int readInt() {
        char c = getChar();
        while (c && (c < '0' || c > '9')) c = getChar();

        int x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return x;
    }
};

int modPow(int a, int e) {
    long long result = 1;
    long long base = a;

    while (e > 0) {
        if (e & 1) result = result * base % MOD;
        base = base * base % MOD;
        e >>= 1;
    }

    return static_cast<int>(result);
}

void initFactorials() {
    fact_[0] = 1;
    for (int i = 1; i <= MAXN; ++i) {
        fact_[i] = static_cast<int>(1LL * fact_[i - 1] * i % MOD);
    }

    invfact_[MAXN] = modPow(fact_[MAXN], MOD - 2);
    for (int i = MAXN; i >= 1; --i) {
        invfact_[i - 1] = static_cast<int>(1LL * invfact_[i] * i % MOD);
    }
}

inline void addComponent(int d, int componentSize, int layerCount) {
    long long value = acc_[d];

    value += 1LL * componentSize * choose_[layer_[d] - layerCount];
    value -= 1LL * (currentN - componentSize) * choose_[layerCount];

    value %= MOD;
    if (value < 0) value += MOD;

    acc_[d] = static_cast<int>(value);
}

int main() {
    initFactorials();

    static FastInput input;
    int t = input.readInt();

    string output;
    output.reserve(static_cast<size_t>(t) * 12);

    while (t--) {
        int n = input.readInt();
        int k = input.readInt();

        fill(first_ + 1, first_ + n + 1, 0);

        for (int i = 2; i <= n; ++i) {
            int p = input.readInt();
            par_[i] = p;
            next_[i] = first_[p];
            first_[p] = i;
        }

        if (k == 1) {
            output += to_string(n % MOD);
            output.push_back('\n');
            continue;
        }

        if (k == 2) {
            int answer = static_cast<int>(1LL * n * (n - 1) % MOD);
            output += to_string(answer);
            output.push_back('\n');
            continue;
        }

        for (int i = 1; i <= n; ++i) {
            height_[i] = 0;
            sub_[i] = 1;
        }

        // Children have larger labels than their parents.
        for (int i = n; i >= 2; --i) {
            int p = par_[i];
            sub_[p] += sub_[i];
            if (height_[i] + 1 > height_[p]) {
                height_[p] = height_[i] + 1;
            }
        }

        offset_[1] = 0;
        for (int i = 1; i <= n; ++i) {
            offset_[i + 1] = offset_[i] + height_[i] + 1;
        }

        int total = offset_[n + 1];
        fill(down_, down_ + total, 0);

        // down_[offset[v] + d] = number of vertices in v's subtree
        // at distance d from v.
        for (int v = n; v >= 1; --v) {
            int ov = offset_[v];
            down_[ov] = 1;

            for (int c = first_[v]; c != 0; c = next_[c]) {
                int oc = offset_[c];
                int hc = height_[c];

                for (int d = 0; d <= hc; ++d) {
                    down_[ov + d + 1] += down_[oc + d];
                }
            }
        }

        int r = k - 1;

        for (int x = 0; x < r; ++x) {
            choose_[x] = 0;
        }

        long long invR = invfact_[r];
        for (int x = r; x <= n; ++x) {
            choose_[x] = static_cast<int>(
                1LL * fact_[x] * invR % MOD * invfact_[x - r] % MOD
            );
        }

        // outside_[offset[v] + d] = number of vertices outside v's subtree
        // at distance d from v. Only distances up to height[v] are needed.
        int rootOffset = offset_[1];
        for (int d = 0; d <= height_[1]; ++d) {
            outside_[rootOffset + d] = 0;
        }

        for (int v = 2; v <= n; ++v) {
            int ov = offset_[v];
            int op = offset_[par_[v]];

            outside_[ov] = 0;

            for (int d = 1; d <= height_[v]; ++d) {
                int value = outside_[op + d - 1] + down_[op + d - 1];

                if (d >= 2) {
                    value -= down_[ov + d - 2];
                }

                outside_[ov + d] = value;
            }
        }

        currentN = n;
        int answer = 0;

        for (int v = 1; v <= n; ++v) {
            int hv = height_[v];
            if (hv == 0) continue;

            int ov = offset_[v];

            for (int d = 1; d <= hv; ++d) {
                layer_[d] = down_[ov + d] + outside_[ov + d];
                zero_[d] = n - 1;
                acc_[d] = 0;
            }

            // Component containing the parent of v.
            if (v != 1) {
                int componentSize = n - sub_[v];

                if (componentSize > 0) {
                    for (int d = 1; d <= hv; ++d) {
                        int a = outside_[ov + d];

                        if (a > 0) {
                            zero_[d] -= componentSize;
                            addComponent(d, componentSize, a);
                        }
                    }
                }
            }

            // Components corresponding to child subtrees.
            for (int c = first_[v]; c != 0; c = next_[c]) {
                int componentSize = sub_[c];
                int oc = offset_[c];
                int limit = height_[c] + 1;

                for (int d = 1; d <= limit; ++d) {
                    int a = down_[oc + d - 1];

                    if (a > 0) {
                        zero_[d] -= componentSize;
                        addComponent(d, componentSize, a);
                    }
                }
            }

            for (int d = 1; d <= hv; ++d) {
                long long value = acc_[d];
                value += 1LL * (zero_[d] + 1) * choose_[layer_[d]] % MOD;

                value %= MOD;
                if (value < 0) value += MOD;

                answer += static_cast<int>(value);
                if (answer >= MOD) answer -= MOD;
            }
        }

        output += to_string(answer);
        output.push_back('\n');
    }

    fwrite(output.data(), 1, output.size(), stdout);
    return 0;
}
