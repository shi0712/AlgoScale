#include <bits/stdc++.h>
using namespace std;

using ull = unsigned long long;

struct PairInfo {
    int rep, comp, mx;
};

struct Node {
    int key, extra, worst, par, k;
    ull tie;
};

struct NodeCmp {
    bool operator()(const Node& a, const Node& b) const {
        if (a.key != b.key) return a.key > b.key;
        if (a.extra != b.extra) return a.extra > b.extra;
        if (a.worst != b.worst) return a.worst > b.worst;
        return a.tie > b.tie;
    }
};

static ull splitmix64(ull x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static int extraCost(int k) {
    if (k <= 1) return 0;
    return 32 - __builtin_clz((unsigned)(k - 1));
}

int main() {
    int N;
    if (scanf("%d", &N) != 1) return 0;

    int qmax = 1;
    while ((1ULL << (qmax - 1)) < (unsigned)N) ++qmax;

    long long bestScore2 = LLONG_MAX;
    int bestWorst = INT_MAX;
    int bestQ = -1;
    vector<PairInfo> bestPairs;
    vector<pair<int, int>> bestSelected;

    for (int q = 1; q <= qmax; ++q) {
        int full = (1 << q) - 1;
        vector<PairInfo> pairs;
        for (int v = 0; v <= full; ++v) {
            int c = full ^ v;
            if (v < c) {
                int w = __builtin_popcount((unsigned)v);
                pairs.push_back({v, c, max(w, q - w)});
            }
        }

        priority_queue<Node, vector<Node>, NodeCmp> pq;
        for (int p = 0; p < (int)pairs.size(); ++p) {
            int m = pairs[p].mx;
            ull tie = splitmix64(((ull)q << 32) ^ ((ull)(p + 1) * 1000003ULL));
            pq.push({m, 0, m, p, 1, tie});
        }

        vector<pair<int, int>> selected;
        selected.reserve(N);
        int sumExtra = 0;
        int sumWorst = 0;

        for (int it = 0; it < N; ++it) {
            Node cur = pq.top();
            pq.pop();

            selected.push_back({cur.par, cur.k});
            sumExtra += cur.extra;
            sumWorst += cur.worst;

            int nk = cur.k + 1;
            int ex = extraCost(nk);
            int m = pairs[cur.par].mx;
            ull tie = splitmix64(((ull)q << 32) ^
                                 ((ull)(cur.par + 1) * 1000003ULL) ^
                                 ((ull)nk * 0x9e3779b9ULL));
            pq.push({m + 3 * ex, ex, m + ex, cur.par, nk, tie});
        }

        long long score2 = 2LL * q + 1LL * N * q + 2LL * sumExtra;
        int worst = q + sumWorst;

        if (score2 < bestScore2 ||
            (score2 == bestScore2 && worst < bestWorst)) {
            bestScore2 = score2;
            bestWorst = worst;
            bestQ = q;
            bestPairs = pairs;
            bestSelected = move(selected);
        }
    }

    mt19937_64 rng((ull)chrono::steady_clock::now().time_since_epoch().count());
    shuffle(bestSelected.begin(), bestSelected.end(), rng);

    int q = bestQ;
    int full = (1 << q) - 1;
    vector<int> code(N);

    for (int i = 0; i < N; ++i) {
        const auto& p = bestPairs[bestSelected[i].first];
        code[i] = (rng() & 1ULL) ? p.comp : p.rep;
    }

    vector<string> base(q, string(N, '0'));
    for (int j = 0; j < q; ++j) {
        for (int i = 0; i < N; ++i) {
            if ((code[i] >> j) & 1) base[j][i] = '1';
        }
    }

    int states = 2 * N;
    int words = (states + 63) / 64;

    vector<array<vector<ull>, 2>> bitMask(q);
    for (int j = 0; j < q; ++j) {
        bitMask[j][0].assign(words, 0);
        bitMask[j][1].assign(words, 0);
    }

    for (int id = 0; id < states; ++id) {
        int sw = id >> 1;
        int col = id & 1;
        int v = col ? (full ^ code[sw]) : code[sw];
        for (int j = 0; j < q; ++j) {
            int b = (v >> j) & 1;
            bitMask[j][b][id >> 6] |= 1ULL << (id & 63);
        }
    }

    vector<ull> active(words, ~0ULL);
    if (states & 63) active.back() = (1ULL << (states & 63)) - 1;

    vector<char> correct(N, 0);
    vector<int> pos(N, -1);
    vector<int> resolvedList;
    resolvedList.reserve(N);

    vector<char> valid(q, 0);
    vector<int> nxt(q, -1);

    auto ask = [&](const string& s) -> int {
        printf("? %s\n", s.c_str());
        fflush(stdout);
        int r;
        if (scanf("%d", &r) != 1) exit(0);
        return r;
    };

    auto askFixed = [&](int j) -> int {
        string s = base[j];
        for (int sw : resolvedList) s[sw] = char('0' + correct[sw]);
        return ask(s);
    };

    auto applyMask = [&](vector<ull>& a, const vector<ull>& b) {
        for (int w = 0; w < words; ++w) a[w] &= b[w];
    };

    auto countBits = [&](const vector<ull>& a) -> int {
        int c = 0;
        for (ull x : a) c += __builtin_popcountll(x);
        return c;
    };

    for (int door = 0; door < N; ++door) {
        vector<ull> cand = active;

        for (int j = 0; j < q; ++j) {
            if (valid[j]) {
                int b = (nxt[j] == door) ? 1 : 0;
                applyMask(cand, bitMask[j][b]);
            }
        }

        int cc = countBits(cand);

        while (cc > 1) {
            int bestJ = -1;
            int bestOnes = INT_MAX;
            int bestSplit = -1;

            for (int j = 0; j < q; ++j) {
                if (valid[j]) continue;

                int ones = 0;
                for (int w = 0; w < words; ++w) {
                    ones += __builtin_popcountll(cand[w] & bitMask[j][1][w]);
                }
                int zeros = cc - ones;
                if (ones == 0 || zeros == 0) continue;

                int split = min(ones, zeros);
                if (bestJ == -1 || split > bestSplit ||
                    (split == bestSplit && ones < bestOnes)) {
                    bestJ = j;
                    bestOnes = ones;
                    bestSplit = split;
                }
            }

            if (bestJ != -1) {
                int r = askFixed(bestJ);
                valid[bestJ] = 1;
                nxt[bestJ] = r;

                int b = (r == door) ? 1 : 0;
                applyMask(cand, bitMask[bestJ][b]);
                cc = b ? bestOnes : (cc - bestOnes);
            } else {
                vector<int> ids;
                for (int w = 0; w < words; ++w) {
                    ull x = cand[w];
                    while (x) {
                        int b = __builtin_ctzll(x);
                        ids.push_back(w * 64 + b);
                        x &= x - 1;
                    }
                }

                int half = (int)ids.size() / 2;
                string s(N, '0');
                for (int sw : resolvedList) s[sw] = char('0' + correct[sw]);

                for (int i = 0; i < (int)ids.size(); ++i) {
                    int st = ids[i];
                    int sw = st >> 1;
                    int col = st & 1;
                    int x = (i < half) ? (1 - col) : col;
                    s[sw] = char('0' + x);
                }

                int r = ask(s);
                bool takeSelected = (r == door);

                vector<ull> nextCand(words, 0);
                int nextCount = 0;

                for (int i = 0; i < (int)ids.size(); ++i) {
                    if ((i < half) == takeSelected) {
                        int id = ids[i];
                        nextCand[id >> 6] |= 1ULL << (id & 63);
                        ++nextCount;
                    }
                }

                cand.swap(nextCand);
                cc = nextCount;
            }
        }

        int chosen = -1;
        for (int w = 0; w < words; ++w) {
            if (cand[w]) {
                chosen = w * 64 + __builtin_ctzll(cand[w]);
                break;
            }
        }

        int sw = chosen >> 1;
        int col = chosen & 1;
        correct[sw] = (char)col;
        pos[sw] = door;
        resolvedList.push_back(sw);

        int firstState = 2 * sw;
        int w = firstState >> 6;
        int off = firstState & 63;
        active[w] &= ~(3ULL << off);

        for (int j = 0; j < q; ++j) {
            if (valid[j] && nxt[j] == door) valid[j] = 0;
        }
    }

    string answer(N, '0');
    for (int i = 0; i < N; ++i) answer[i] = char('0' + correct[i]);

    printf("! %s", answer.c_str());
    for (int i = 0; i < N; ++i) printf(" %d", pos[i]);
    printf("\n");
    fflush(stdout);

    return 0;
}
