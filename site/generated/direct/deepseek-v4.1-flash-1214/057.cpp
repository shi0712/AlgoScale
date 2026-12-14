#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;
static constexpr int MAXN = 1000000;

class FastScanner {
    static constexpr int BUFSIZE = 1 << 20;
    char buf[BUFSIZE];
    int pos = 0, len = 0;

    char getChar() {
        if (pos >= len) {
            len = (int)fread(buf, 1, BUFSIZE, stdin);
            pos = 0;
            if (len == 0) return 0;
        }
        return buf[pos++];
    }

public:
    int nextInt() {
        char c;
        do {
            c = getChar();
        } while (c <= ' ');

        int x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return x;
    }
};

long long modPow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

struct Frame {
    int v;
    int nextChild;
    int fHere;
};

int main() {
    FastScanner fs;
    int t = fs.nextInt();

    vector<int> fact(MAXN + 1), invFact(MAXN + 1);
    fact[0] = 1;
    for (int i = 1; i <= MAXN; ++i) {
        fact[i] = (long long)fact[i - 1] * i % MOD;
    }
    invFact[MAXN] = (int)modPow(fact[MAXN], MOD - 2);
    for (int i = MAXN; i >= 1; --i) {
        invFact[i - 1] = (long long)invFact[i] * i % MOD;
    }

    vector<int> parent, head, nxt, height, offset, profile, comb, hist;
    vector<Frame> st;
    string output;
    output.reserve((size_t)t * 12);

    while (t--) {
        int n = fs.nextInt();
        int k = fs.nextInt();

        // k = 1: one empty set for every center.
        // k = 2: one other vertex for every ordered pair of distinct vertices.
        if (k <= 2) {
            for (int i = 2; i <= n; ++i) fs.nextInt();

            long long answer;
            if (k == 1) {
                answer = n;
            } else {
                answer = (long long)n * (n - 1) % MOD;
            }

            output += to_string(answer);
            output.push_back('\n');
            continue;
        }

        const int r = k - 1; // r >= 2

        parent.resize(n + 1);
        head.assign(n + 1, -1);
        nxt.resize(n + 1);
        parent[1] = 0;

        for (int i = 2; i <= n; ++i) {
            int p = fs.nextInt();
            parent[i] = p;
            nxt[i] = head[p];
            head[p] = i;
        }

        // height[v] = maximum distance from v to a descendant in its rooted subtree.
        height.assign(n + 1, 0);
        for (int v = n; v >= 2; --v) {
            int p = parent[v];
            height[p] = max(height[p], height[v] + 1);
        }

        // Compact storage for downward depth profiles:
        // profile[offset[v] + d] = number of descendants of v at distance d.
        offset.resize(n + 1);
        int total = 0;
        for (int v = 1; v <= n; ++v) {
            offset[v] = total;
            total += height[v] + 1;
        }

        profile.assign(total, 0);
        for (int v = 1; v <= n; ++v) {
            profile[offset[v]] = 1; // v itself
        }

        // Since parent indices are smaller, descending order is bottom-up.
        for (int v = n; v >= 2; --v) {
            int p = parent[v];
            int src = offset[v];
            int dst = offset[p] + 1;
            int len = height[v] + 1;
            for (int d = 0; d < len; ++d) {
                profile[dst + d] += profile[src + d];
            }
        }

        // comb[c] = C(c, r)
        comb.assign(n + 1, 0);
        int invFactR = invFact[r];
        for (int c = r; c <= n; ++c) {
            comb[c] = (int)((long long)fact[c] * invFact[c - r] % MOD * invFactR % MOD);
        }

        const int H = height[1];
        const int initialBase = H + 5;

        // Direct-indexed histogram with a movable base.
        // Current histogram value for distance d is stored at hist[base + d].
        hist.assign(3 * H + 30, 0);

        int rootOffset = offset[1];
        for (int d = 0; d <= H; ++d) {
            hist[initialBase + d] = profile[rootOffset + d];
        }

        long long rootSum = 0;
        for (int d = 1; d <= H; ++d) {
            rootSum += comb[hist[initialBase + d]];
        }

        int currentF = (int)(rootSum % MOD);
        int answer = currentF;

        int base = initialBase;

        st.clear();
        if ((int)st.capacity() < H + 2) st.reserve(H + 2);
        st.push_back({1, head[1], currentF});

        while (!st.empty()) {
            int topIndex = (int)st.size() - 1;

            if (st[topIndex].nextChild != -1) {
                int u = st[topIndex].nextChild;
                st[topIndex].nextChild = nxt[u];

                // Move center from parent to child u.
                // New base histogram satisfies new[d] = old[d-1] for d >= 1.
                --base;
                hist[base] = 1; // distance 0 from u

                int hv = height[u];
                const int* pu = profile.data() + offset[u];
                long long diffSum = 0;

                // delta[d] = a_u[d] - a_u[d-2]
                if (hv >= 1) {
                    int delta = pu[1];
                    if (delta != 0) {
                        int idx = base + 1;
                        int oldCount = hist[idx];
                        int newCount = oldCount + delta;
                        hist[idx] = newCount;
                        diffSum += (long long)comb[newCount] - comb[oldCount];
                    }

                    for (int d = 2; d <= hv; ++d) {
                        delta = pu[d] - pu[d - 2];
                        if (delta != 0) {
                            int idx = base + d;
                            int oldCount = hist[idx];
                            int newCount = oldCount + delta;
                            hist[idx] = newCount;
                            diffSum += (long long)comb[newCount] - comb[oldCount];
                        }
                    }

                    delta = -pu[hv - 1];
                    if (delta != 0) {
                        int idx = base + hv + 1;
                        int oldCount = hist[idx];
                        int newCount = oldCount + delta;
                        hist[idx] = newCount;
                        diffSum += (long long)comb[newCount] - comb[oldCount];
                    }
                }

                {
                    int delta = -pu[hv];
                    if (delta != 0) {
                        int idx = base + hv + 2;
                        int oldCount = hist[idx];
                        int newCount = oldCount + delta;
                        hist[idx] = newCount;
                        diffSum += (long long)comb[newCount] - comb[oldCount];
                    }
                }

                // For r >= 2, C(1, r) = 0, so the global shifted sum
                // starts equal to the parent's sum; only delta positions matter.
                long long dm = diffSum % MOD;
                long long nf = (long long)currentF + dm;
                if (nf < 0) nf += MOD;
                if (nf >= MOD) nf -= MOD;
                currentF = (int)nf;

                answer += currentF;
                if (answer >= MOD) answer -= MOD;

                st.push_back({u, head[u], currentF});
            } else {
                int v = st.back().v;
                st.pop_back();

                if (v == 1) break;

                // Undo all histogram modifications made when entering v.
                int hv = height[v];
                const int* pu = profile.data() + offset[v];

                if (hv >= 1) {
                    int delta = pu[1];
                    if (delta != 0) hist[base + 1] -= delta;

                    for (int d = 2; d <= hv; ++d) {
                        delta = pu[d] - pu[d - 2];
                        if (delta != 0) hist[base + d] -= delta;
                    }

                    delta = -pu[hv - 1];
                    if (delta != 0) hist[base + hv + 1] -= delta;
                }

                {
                    int delta = -pu[hv];
                    if (delta != 0) hist[base + hv + 2] -= delta;
                }

                ++base; // return to parent's shifted representation
                currentF = st.back().fHere;
            }
        }

        output += to_string(answer);
        output.push_back('\n');
    }

    fwrite(output.data(), 1, output.size(), stdout);
    return 0;
}
