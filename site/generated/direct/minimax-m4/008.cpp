#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

class FastScanner {
    static constexpr int BUFFER_SIZE = 1 << 16;
    char buffer[BUFFER_SIZE];
    int pos = 0, len = 0;

    char getChar() {
        if (pos == len) {
            len = (int)fread(buffer, 1, BUFFER_SIZE, stdin);
            pos = 0;
            if (len == 0) return 0;
        }
        return buffer[pos++];
    }

public:
    bool readInt(int &x) {
        char c;
        do {
            c = getChar();
            if (c == 0) return false;
        } while (c < '0' || c > '9');

        x = 0;
        do {
            x = x * 10 + (c - '0');
            c = getChar();
        } while (c >= '0' && c <= '9');

        return true;
    }
};

/*
   A small hierarchical bitset. It supports setting/clearing bits and
   finding the largest set bit in O(number of levels).
*/
class HierarchicalBitset {
    vector<vector<unsigned long long>> level;

    static int highestBit(unsigned long long x) {
        return 63 - __builtin_clzll(x);
    }

    int highestSetBitInLevel(int l) const {
        const auto &v = level[l];
        for (int i = (int)v.size() - 1; i >= 0; --i) {
            if (v[i] != 0) {
                return (i << 6) + highestBit(v[i]);
            }
        }
        return -1;
    }

public:
    void init(int n) {
        level.clear();
        int length = n;
        while (true) {
            int words = (length + 63) / 64;
            level.emplace_back(words, 0ULL);
            if (words == 1) break;
            length = words;
        }
    }

    void set(int x) {
        int index = x;
        for (int l = 0; l < (int)level.size(); ++l) {
            int word = index >> 6;
            unsigned long long mask = 1ULL << (index & 63);
            unsigned long long &w = level[l][word];

            if (w & mask) return;
            w |= mask;
            index = word;
        }
    }

    void clear(int x) {
        int index = x;
        for (int l = 0; l < (int)level.size(); ++l) {
            int word = index >> 6;
            unsigned long long mask = 1ULL << (index & 63);
            unsigned long long &w = level[l][word];

            if (!(w & mask)) return;
            w &= ~mask;
            if (w != 0) return;
            index = word;
        }
    }

    int maximum() const {
        int l = (int)level.size() - 1;
        int index = highestSetBitInLevel(l);
        if (index < 0) return -1;

        for (--l; l >= 0; --l) {
            index = (index << 6) + highestBit(level[l][index]);
        }
        return index;
    }
};

class Solver {
    static constexpr int STRIDE = 17;
    static constexpr int64 INF = (1LL << 60);

    struct Node {
        int state;
        int next;
    };

    int H, P, Q;

    vector<int> original;
    vector<int> current;
    vector<int> root;
    vector<int> activeNode;
    vector<int> bucketHead;
    vector<int> touched;

    vector<int> reduced;
    vector<unsigned char> qChoice;
    vector<unsigned char> qLow;
    vector<unsigned char> qHigh;

    vector<Node> nodes;
    HierarchicalBitset bits;

    vector<int> halfGainCount;
    int currentPTie = 1;

    int keyFor(int x) const {
        int y = root[x];
        int db = reduced[x] - reduced[y];
        int dq = (int)qChoice[x] - (int)qChoice[y];

        if (db < 0) return -1;
        if (dq < 0) dq = 0;
        if (dq > 16) dq = 16;

        if (db == 0 && dq == 0) return -1;

        int code;
        if (currentPTie > 0) {
            code = dq + 1;
        } else {
            code = 17 - dq;
        }
        return db * STRIDE + code;
    }

    void addState(int x) {
        int key = keyFor(x);
        if (key <= 0) return;

        int id = (int)nodes.size();
        nodes.push_back({x, bucketHead[key]});

        if (bucketHead[key] == -1) {
            bits.set(key);
            touched.push_back(key);
        }
        bucketHead[key] = id;
        activeNode[x] = id;
    }

    void cleanup() {
        for (int key : touched) {
            bucketHead[key] = -1;
            bits.clear(key);
        }
        touched.clear();
        nodes.clear();
    }

    /*
       qTie = +1: on equal reduced costs choose fewer halvings
       qTie = -1: on equal reduced costs choose more halvings

       pTie = +1: on equal p-marginal costs prefer larger q reduction
       pTie = -1: on equal p-marginal costs prefer smaller q reduction
    */
    int64 run(int k, int qTie, int pTie) {
        copy(original.begin(), original.end(), current.begin());
        fill(activeNode.begin(), activeNode.end(), -1);
        nodes.clear();
        touched.clear();
        currentPTie = pTie;

        reduced[0] = 0;
        qChoice[0] = 0;

        for (int x = 1; x <= H; ++x) {
            int y = x >> 1;
            int viaHalf = k + reduced[y];

            if (x < viaHalf) {
                reduced[x] = x;
                qChoice[x] = 0;
            } else if (x > viaHalf) {
                reduced[x] = viaHalf;
                qChoice[x] = (unsigned char)(1 + qChoice[y]);
            } else {
                reduced[x] = x;
                qChoice[x] = (unsigned char)(
                    qTie > 0 ? 0 : 1 + qChoice[y]
                );
            }
        }

        int64 qTotal = 0;
        for (int x = 0; x <= H; ++x) {
            qTotal += 1LL * original[x] * qChoice[x];
            if (original[x] > 0) addState(x);
        }

        int remainingP = P;

        while (remainingP > 0) {
            int key = bits.maximum();
            if (key < 0) break;

            int id = bucketHead[key];

            while (id != -1) {
                int state = nodes[id].state;
                if (activeNode[state] == id) break;
                id = nodes[id].next;
            }

            bucketHead[key] = id;
            if (id == -1) {
                bits.clear(key);
                continue;
            }

            int x = nodes[id].state;
            int y = root[x];
            int take = min(current[x], remainingP);

            /*
               Usually all mountains in one state can be moved together.
               The check keeps the procedure correct even if a newly
               exposed state happens to have a larger key.
            */
            int yKey = keyFor(y);
            if (yKey > key) take = 1;

            current[x] -= take;
            remainingP -= take;
            qTotal -= 1LL * take *
                      ((int)qChoice[x] - (int)qChoice[y]);

            if (current[x] == 0) {
                activeNode[x] = -1;
                bucketHead[key] = nodes[id].next;
                if (bucketHead[key] == -1) bits.clear(key);
            }

            if (y != x) {
                int old = current[y];
                current[y] += take;
                if (old == 0) addState(y);
            }
        }

        cleanup();
        return qTotal;
    }

    /*
       For the current final state frequencies, use the exact penalty k.
       qLow/qHigh describe the interval of optimal numbers of halvings.
    */
    int64 evaluateAt(int k) {
        qLow[0] = qHigh[0] = 0;

        for (int x = 1; x <= H; ++x) {
            int y = x >> 1;
            int viaHalf = k + reduced[y];

            if (x < viaHalf) {
                qLow[x] = qHigh[x] = 0;
            } else if (x > viaHalf) {
                qLow[x] = (unsigned char)(1 + qLow[y]);
                qHigh[x] = (unsigned char)(1 + qHigh[y]);
            } else {
                qLow[x] = 0;
                qHigh[x] = (unsigned char)(1 + qHigh[y]);
            }
        }

        int64 lowTotal = 0, highTotal = 0;
        for (int x = 0; x <= H; ++x) {
            if (current[x] == 0) continue;
            lowTotal += 1LL * current[x] * qLow[x];
            highTotal += 1LL * current[x] * qHigh[x];
        }

        if (Q < lowTotal || Q > highTotal) return INF;

        int64 extra = Q - lowTotal;
        int64 answer = 0;

        for (int x = 0; x <= H; ++x) {
            int count = current[x];
            if (count == 0) continue;

            int lo = qLow[x];
            int hi = qHigh[x];

            int64 capacity = 1LL * count * (hi - lo);
            int64 add = min(extra, capacity);
            extra -= add;

            int full = (int)(add / count);
            int rest = (int)(add % count);

            int q1 = lo + full;
            int q2 = q1 + (rest > 0 ? 1 : 0);

            answer += 1LL * (count - rest) * (x >> q1);
            if (rest > 0) {
                answer += 1LL * rest * (x >> q2);
            }
        }

        return answer;
    }

    /*
       Fallback: explicitly collect all marginal gains of halving.
    */
    int64 explicitHalfCost() {
        halfGainCount.assign(H + 1, 0);

        int64 sum = 0;
        for (int x = 0; x <= H; ++x) {
            if (current[x] == 0) continue;
            sum += 1LL * current[x] * x;

            int value = x;
            while (value > 0) {
                int gain = value - (value >> 1);
                halfGainCount[gain] += current[x];
                value >>= 1;
            }
        }

        int64 reduction = 0;
        int remaining = Q;
        for (int gain = H; gain >= 1 && remaining > 0; --gain) {
            int take = min(remaining, halfGainCount[gain]);
            reduction += 1LL * take * gain;
            remaining -= take;
        }

        return sum - reduction;
    }

public:
    Solver(vector<int> frequencies, int maxHeight, int pBudget, int qBudget)
        : H(maxHeight), P(pBudget), Q(qBudget) {
        original = std::move(frequencies);
        current.resize(H + 1);
        root.resize(H + 1);
        activeNode.resize(H + 1);
        reduced.resize(H + 1);
        qChoice.resize(H + 1);
        qLow.resize(H + 1);
        qHigh.resize(H + 1);

        int r = 0;
        for (int x = 0; x <= H; ++x) {
            while (1LL * (r + 1) * (r + 1) <= x) ++r;
            root[x] = r;
        }

        int bucketCount = (H + 2) * STRIDE;
        bucketHead.assign(bucketCount, -1);
        bits.init(bucketCount);

        nodes.reserve((size_t)H + (size_t)P + 5);
        touched.reserve((size_t)H + (size_t)P + 5);
    }

    int64 solve() {
        /*
           qplus(k) is the number of halvings in an optimal solution for
           penalty k + epsilon. It is nonincreasing in k.
        */
        int low = 0, high = H;
        while (low < high) {
            int mid = (low + high) / 2;
            int64 q = run(mid, +1, +1);
            if (q <= Q) {
                high = mid;
            } else {
                low = mid + 1;
            }
        }

        int k = low;
        int64 answer = INF;

        /*
           At the breakpoint, try the four possible tie directions.
        */
        for (int qTie : {+1, -1}) {
            for (int pTie : {+1, -1}) {
                run(k, qTie, pTie);
                answer = min(answer, evaluateAt(k));
            }
        }

        if (answer == INF) {
            run(k, +1, +1);
            answer = explicitHalfCost();

            run(k, -1, -1);
            answer = min(answer, explicitHalfCost());
        }

        return answer;
    }
};

int main() {
    FastScanner scanner;

    int n, P, Q;
    if (!scanner.readInt(n)) return 0;
    scanner.readInt(P);
    scanner.readInt(Q);

    const int MAX_HEIGHT = 2000000;
    vector<int> frequencies(MAX_HEIGHT + 1, 0);

    int maxHeight = 0;
    for (int i = 0; i < n; ++i) {
        int h;
        scanner.readInt(h);
        ++frequencies[h];
        maxHeight = max(maxHeight, h);
    }

    frequencies.resize(maxHeight + 1);

    Solver solver(std::move(frequencies), maxHeight, P, Q);
    printf("%lld\n", solver.solve());
    return 0;
}
