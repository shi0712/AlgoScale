#include <algorithm>
#include <cstdio>
#include <vector>

using namespace std;

class FastInput {
    static constexpr int BUFSIZE = 1 << 20;
    char buffer[BUFSIZE];
    int index = 0, size = 0;

    char readChar() {
        if (index >= size) {
            size = static_cast<int>(fread(buffer, 1, BUFSIZE, stdin));
            index = 0;
            if (size == 0) return 0;
        }
        return buffer[index++];
    }

public:
    int readInt() {
        char c;
        do {
            c = readChar();
        } while (c <= ' ' && c != 0);

        int value = 0;
        while (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            c = readChar();
        }
        return value;
    }
};

int main() {
    FastInput in;

    int T = in.readInt();

    while (T--) {
        int n = in.readInt();
        int m = in.readInt();
        (void)m;

        vector<int> parent(n + 1, 0);
        for (int i = 2; i <= n; ++i) {
            parent[i] = in.readInt();
        }

        /*
         * Preprocessing:
         *   sz[v]    - subtree size
         *   height[v]- maximum downward distance from v
         *   heavy[v] - child with maximum height
         */
        vector<int> sz(n + 1, 1);
        vector<int> height(n + 1, 0);
        vector<int> heavy(n + 1, 0);

        for (int v = n; v >= 2; --v) {
            int p = parent[v];
            sz[p] += sz[v];

            int candidateHeight = height[v] + 1;
            if (candidateHeight > height[p] ||
                (candidateHeight == height[p] &&
                 (heavy[p] == 0 || sz[v] > sz[heavy[p]]))) {
                height[p] = candidateHeight;
                heavy[p] = v;
            }
        }

        /*
         * Store light children in linked lists.
         * Every node except the heavy child is a light child.
         */
        vector<int> lightFirst(n + 1, 0);
        vector<int> lightNext(n + 1, 0);

        for (int v = 2; v <= n; ++v) {
            int p = parent[v];
            if (heavy[p] != v) {
                lightNext[v] = lightFirst[p];
                lightFirst[p] = v;
            }
        }

        /*
         * Long-path decomposition.
         * Along a heavy path, positions are consecutive:
         *     pos[heavy[v]] = pos[v] + 1.
         * Thus all nodes on one heavy path can share a suffix of one buffer.
         */
        vector<int> chainId(n + 1, 0);
        vector<int> pos(n + 1, 0);

        int chainCount = 0;
        int totalPositions = 0;

        for (int v = 1; v <= n; ++v) {
            if (v == 1 || heavy[parent[v]] != v) {
                int cur = v;
                while (cur != 0) {
                    chainId[cur] = chainCount;
                    pos[cur] = totalPositions++;
                    cur = heavy[cur];
                }
                ++chainCount;
            }
        }

        /*
         * Initial R_v(T) for T > tree height:
         * it is the maximum sum of subtree sizes along a downward path.
         *
         * Rnext will hold R_v(T + 1), Rcur will be used for R_v(T).
         */
        vector<int> Rnext(n + 1, 0);
        vector<int> Rcur(n + 1, 0);

        // Temporarily use Rcur as the maximum child path sum accumulator.
        for (int v = n; v >= 1; --v) {
            Rnext[v] = sz[v] + Rcur[v];
            if (v > 1) {
                int p = parent[v];
                if (Rnext[v] > Rcur[p]) {
                    Rcur[p] = Rnext[v];
                }
            }
        }

        vector<int> W(n + 1, 0);           // S_v(T) - N_v(T)
        vector<int> S(n + 1, 0);           // sum of N_child(T)
        vector<int> maxGain(n + 1, 0);     // max(0, R_child(T+1) - N_child(T))
        vector<int> buffer(n, 0);          // shared long-path DP buffer
        vector<int> chainAdd(chainCount, 0);

        const int rootHeight = height[1];

        /*
         * Process thresholds T from high to low.
         *
         * R_v(T):
         *   value in subtree v when v is a record at level T.
         *
         * N_v(T):
         *   value in subtree v when v starts a new chain at position 1
         *   while the maximum record level in ancestors is T.
         */
        for (int threshold = rootHeight; threshold >= 1; --threshold) {
            fill(S.begin(), S.end(), 0);
            fill(maxGain.begin(), maxGain.end(), 0);
            fill(chainAdd.begin(), chainAdd.end(), 0);

            for (int v = n; v >= 1; --v) {
                const int cid = chainId[v];
                int addV = chainAdd[cid];

                // Heavy child is at the next position of the same chain.
                int hc = heavy[v];
                if (hc != 0) {
                    int wHeavy = W[hc];
                    if (wHeavy != 0) {
                        addV += wHeavy;
                        chainAdd[cid] = addV;
                    }
                }

                // Q_v[0] = R_v(T+1) - S_v(T)
                const int vPrime = Rnext[v] - S[v];
                buffer[pos[v]] = vPrime - addV;

                /*
                 * Merge light children into the shared heavy-path buffer.
                 *
                 * Q_v[l] = max over children c of (W_c + Q_c[l-1]).
                 */
                for (int c = lightFirst[v]; c != 0; c = lightNext[c]) {
                    int limit = height[c] + 1;
                    if (limit > threshold) limit = threshold;

                    const int delta =
                        W[c] + chainAdd[chainId[c]] - addV;

                    const int src = pos[c];
                    const int dst = pos[v] + 1;

                    #pragma GCC ivdep
                    for (int i = 0; i < limit; ++i) {
                        int candidate = buffer[src + i] + delta;
                        if (candidate > buffer[dst + i]) {
                            buffer[dst + i] = candidate;
                        }
                    }
                }

                /*
                 * A new record can be reached only after exactly T selected
                 * edges, so Q_v[T] exists only if height[v] >= T.
                 */
                int extra = 0;
                if (height[v] >= threshold) {
                    int q = buffer[pos[v] + threshold] + addV;
                    if (q > 0) extra = q;
                }

                const int sv = S[v];
                const int nVal = sv + extra;

                // W_v = S_v - N_v = -extra
                W[v] = -extra;

                // R_v(T) = sz[v] + S_v(T) + max(0, max_child(R_c(T+1)-N_c(T)))
                Rcur[v] = sz[v] + sv + maxGain[v];

                if (v > 1) {
                    int p = parent[v];

                    S[p] += nVal;

                    int gain = Rnext[v] - nVal;
                    if (gain > maxGain[p]) {
                        maxGain[p] = gain;
                    }
                }
            }

            swap(Rnext, Rcur);
        }

        // After processing threshold 1, Rnext[1] is the answer.
        printf("%d\n", Rnext[1]);
    }

    return 0;
}
