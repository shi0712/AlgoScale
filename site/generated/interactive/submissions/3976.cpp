#include <bits/stdc++.h>
using namespace std;

struct QueryRes {
    int ans;
    int id;
};

static int m;
static int queryCount = 0;

static QueryRes askQuery(int p, int e) {
    printf("? %d %d\n", p, e);
    fflush(stdout);
    int a;
    if (scanf("%d", &a) != 1) {
        exit(0);
    }
    ++queryCount;
    return {a, queryCount};
}

static int ceilLog2(int n) {
    if (n <= 1) return 0;
    int k = 0;
    int p = 1;
    while (p < n) {
        p <<= 1;
        ++k;
    }
    return k;
}

enum {
    CAT_NEW = 0,
    CAT_BRIDGE = 1,
    CAT_BIG = 2,
    CAT_SMALL = 3
};

enum {
    ACT_NONE = 0,
    ACT_D = 1,
    ACT_R = 2,
    ACT_B = 3,
    ACT_BS0 = 4,
    ACT_BS1 = 5,
    ACT_U = 6,
    ACT_DONE = 7
};

int main() {
    if (scanf("%d", &m) != 1) return 0;

    // state[j] is the query id whose deletion set consists of the first j reps.
    // state[0] = 0 means the initial set of all edges (empty deletion set).
    vector<int> state(1, 0);
    vector<int> repEdge;      // representative edge of each discovered cycle
    vector<int> repCnt;       // known number of edges in that cycle (capped after becoming big)
    vector<char> repBig;      // whether the cycle has >= 15 known edges

    vector<int> edgeGroup(m + 1, -2); // -2 unprocessed, -1 bridge, -3 big edge, >=0 group

    int bigState = 0;         // query id of a state with one rep from every big cycle
    int bigGroupCount = 0;
    int smallRepCount = 0;

    const int WINDOW = 32;
    deque<int> hist;
    int histCnt[4] = {0, 0, 0, 0};

    auto pushHist = [&](int c) {
        hist.push_back(c);
        histCnt[c]++;
        if ((int)hist.size() > WINDOW) {
            histCnt[hist.front()]--;
            hist.pop_front();
        }
    };

    auto createRep = [&](int e, int qid) {
        state.push_back(qid);
        int g = (int)repEdge.size();
        repEdge.push_back(e);
        repCnt.push_back(1);
        repBig.push_back(0);
        edgeGroup[e] = g;
        ++smallRepCount;
    };

    auto markBigIfNeeded = [&](int g) {
        if (!repBig[g] && repCnt[g] >= 15) {
            repBig[g] = 1;
            ++bigGroupCount;
            --smallRepCount;
            QueryRes q = askQuery(bigState, repEdge[g]);
            // q.ans should always be 1 here
            bigState = q.id;
        }
    };

    auto processMatch = [&](int e, int t) {
        if (t == 0) {
            edgeGroup[e] = -1;
            pushHist(CAT_BRIDGE);
            return;
        }
        int g = t - 1;
        if (repBig[g]) {
            edgeGroup[e] = -3;
            pushHist(CAT_BIG);
            return;
        }
        edgeGroup[e] = g;
        ++repCnt[g];
        pushHist(CAT_SMALL);
        if (repCnt[g] >= 15) {
            markBigIfNeeded(g);
        }
    };

    // Find minimal j in [lo, K] such that querying state[j] + e returns 0.
    // It is assumed that querying state[K] + e is known to return 0.
    auto findMin0 = [&](int e, int lo, int K) {
        int hi = K;
        while (lo < hi) {
            int mid = (lo + hi) >> 1;
            QueryRes q = askQuery(state[mid], e);
            if (q.ans == 0) hi = mid;
            else lo = mid + 1;
        }
        return lo;
    };

    // Threshold search over t in [0, K+1].
    // t = K+1 means a new group; its final query is state[K] + e returning 1.
    auto unifiedSearch = [&](int e, int K) {
        int lo = 0, hi = K + 1;
        int newQid = 0;
        while (lo < hi) {
            int mid = (lo + hi) >> 1;
            QueryRes q = askQuery(state[mid], e);
            if (q.ans == 0) {
                hi = mid;
            } else {
                if (mid == K) newQid = q.id;
                lo = mid + 1;
            }
        }
        return pair<int, int>{lo, newQid};
    };

    for (int e = 1; e <= m; ++e) {
        int K = (int)repEdge.size();

        if (K == 0) {
            QueryRes q = askQuery(0, e);
            if (q.ans == 1) {
                createRep(e, q.id);
                pushHist(CAT_NEW);
            } else {
                edgeGroup[e] = -1;
                pushHist(CAT_BRIDGE);
            }
            continue;
        }

        int L = ceilLog2(K + 1);
        int C = ceilLog2(K);
        int U = ceilLog2(K + 2);

        double w[4];
        for (int i = 0; i < 4; ++i) w[i] = histCnt[i] + 1.0;

        int initMask = (1 << CAT_NEW) | (1 << CAT_BRIDGE);
        if (smallRepCount > 0) initMask |= (1 << CAT_SMALL);
        if (bigGroupCount > 0) initMask |= (1 << CAT_BIG);

        const double INF = 1e100;
        double dp[16];
        int act[16];
        for (int i = 0; i < 16; ++i) {
            dp[i] = INF;
            act[i] = ACT_NONE;
        }

        auto maskWeight = [&](int mask) {
            double s = 0;
            for (int b = 0; b < 4; ++b)
                if (mask & (1 << b)) s += w[b];
            return s;
        };

        for (int pc = 1; pc <= 4; ++pc) {
            for (int mask = 1; mask < 16; ++mask) {
                if (__builtin_popcount((unsigned)mask) != pc) continue;

                if (pc == 1) {
                    int b = __builtin_ctz((unsigned)mask);
                    if (b == CAT_SMALL) {
                        dp[mask] = C;
                        act[mask] = ACT_BS1;
                    } else {
                        dp[mask] = 0.0;
                        act[mask] = ACT_DONE;
                    }
                    continue;
                }

                double total = maskWeight(mask);
                double best = INF;
                int bestAct = ACT_NONE;

                // Test D: state[K] + e -> 1 iff NEW.
                if ((mask & (1 << CAT_NEW)) && (mask & ~(1 << CAT_NEW))) {
                    int rest = mask & ~(1 << CAT_NEW);
                    double cost = 1.0 + (maskWeight(rest) / total) * dp[rest];
                    if (cost < best) {
                        best = cost;
                        bestAct = ACT_D;
                    }
                }

                // Test R: root (state[0]) + e -> 0 iff BRIDGE.
                if ((mask & (1 << CAT_BRIDGE)) && (mask & ~(1 << CAT_BRIDGE))) {
                    int rest = mask & ~(1 << CAT_BRIDGE);
                    double cost = 1.0 + (maskWeight(rest) / total) * dp[rest];
                    if (cost < best) {
                        best = cost;
                        bestAct = ACT_R;
                    }
                }

                // Test B: bigState + e -> 0 iff BRIDGE or BIG.
                if (bigGroupCount > 0) {
                    int a = mask & ((1 << CAT_BRIDGE) | (1 << CAT_BIG));
                    int b = mask & ((1 << CAT_NEW) | (1 << CAT_SMALL));
                    if (a && b) {
                        double cost = 1.0
                            + (maskWeight(a) / total) * dp[a]
                            + (maskWeight(b) / total) * dp[b];
                        if (cost < best) {
                            best = cost;
                            bestAct = ACT_B;
                        }
                    }
                }

                // Binary search over an existing cycle (N is already excluded).
                if (!(mask & (1 << CAT_NEW))) {
                    int costInt = (mask & (1 << CAT_BRIDGE)) ? L : C;
                    double cost = (double)costInt;
                    if (cost < best) {
                        best = cost;
                        bestAct = (mask & (1 << CAT_BRIDGE)) ? ACT_BS0 : ACT_BS1;
                    }
                }

                // Unified threshold search including a possible new group.
                if ((mask & (1 << CAT_NEW)) && (mask & ~(1 << CAT_NEW))) {
                    double cost = (double)U;
                    if (cost < best) {
                        best = cost;
                        bestAct = ACT_U;
                    }
                }

                dp[mask] = best;
                act[mask] = bestAct;
            }
        }

        int mask = initMask;
        while (true) {
            if (__builtin_popcount((unsigned)mask) == 1) {
                int b = __builtin_ctz((unsigned)mask);
                if (b == CAT_SMALL) {
                    int t = findMin0(e, 1, K);
                    processMatch(e, t);
                    break;
                } else if (b == CAT_BIG) {
                    edgeGroup[e] = -3;
                    pushHist(CAT_BIG);
                    break;
                } else if (b == CAT_BRIDGE) {
                    edgeGroup[e] = -1;
                    pushHist(CAT_BRIDGE);
                    break;
                } else {
                    // Should not happen: NEW is always consumed by its query.
                    break;
                }
            }

            int a = act[mask];
            if (a == ACT_D) {
                QueryRes q = askQuery(state[K], e);
                if (q.ans == 1) {
                    createRep(e, q.id);
                    pushHist(CAT_NEW);
                    break;
                } else {
                    mask &= ~(1 << CAT_NEW);
                }
            } else if (a == ACT_R) {
                QueryRes q = askQuery(0, e);
                if (q.ans == 0) {
                    edgeGroup[e] = -1;
                    pushHist(CAT_BRIDGE);
                    break;
                } else {
                    mask &= ~(1 << CAT_BRIDGE);
                }
            } else if (a == ACT_B) {
                QueryRes q = askQuery(bigState, e);
                if (q.ans == 0) {
                    mask &= ((1 << CAT_BRIDGE) | (1 << CAT_BIG));
                } else {
                    mask &= ((1 << CAT_NEW) | (1 << CAT_SMALL));
                }
            } else if (a == ACT_BS0) {
                int t = findMin0(e, 0, K);
                processMatch(e, t);
                break;
            } else if (a == ACT_BS1) {
                int t = findMin0(e, 1, K);
                processMatch(e, t);
                break;
            } else if (a == ACT_U) {
                auto [t, newQid] = unifiedSearch(e, K);
                if (t == K + 1) {
                    createRep(e, newQid);
                    pushHist(CAT_NEW);
                } else {
                    processMatch(e, t);
                }
                break;
            } else {
                // Fallback, should be unreachable.
                int t = findMin0(e, 0, K);
                processMatch(e, t);
                break;
            }
        }
    }

    printf("!");
    for (int e = 1; e <= m; ++e) {
        int g = edgeGroup[e];
        int out;
        if (g == -1) out = -1;
        else if (g == -3) out = 0;
        else {
            if (repBig[g] || repCnt[g] >= 15) out = 0;
            else if (repCnt[g] == 1) out = 1;
            else out = repCnt[g];
        }
        printf(" %d", out);
    }
    printf("\n");
    fflush(stdout);

    int ok;
    if (scanf("%d", &ok) != 1) {
        // exit either way
    }
    return 0;
}
