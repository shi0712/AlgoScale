#include <bits/stdc++.h>
using namespace std;

struct Item {
    int val;
    int l;
    int t;
};

struct ItemCmp {
    bool operator()(const Item& a, const Item& b) const {
        if (a.val != b.val) return a.val > b.val; // smaller lower bound first
        if (a.l != b.l) return a.l < b.l;         // prefer larger length
        return a.t > b.t;                         // then earlier time
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<vector<int>> G(n + 1, vector<int>(n + 1));
    int totalValues = n * n;
    vector<int> posR(totalValues + 1), posC(totalValues + 1);

    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= n; ++j) {
            cin >> G[i][j];
            int v = G[i][j];
            if (1 <= v && v <= totalValues) {
                posR[v] = i;
                posC[v] = j;
            }
        }
    }

    const int INF = 1e9;
    const int M = 2 * n - 1;

    auto rowLo = [n](int tm) {
        return max(2, tm + 1 - n);
    };
    auto rowHi = [n](int tm) {
        return min(n, tm);
    };

    // Maximum value in the first row prefix.
    vector<int> rowPref(n + 1, 0);
    for (int c = 1; c <= n; ++c) {
        rowPref[c] = max(rowPref[c - 1], G[1][c]);
    }

    // diagMax[t] = maximum grid value among cells that can be the head at time t.
    vector<int> diagMax(M + 1, 0);
    for (int tm = 2; tm <= M; ++tm) {
        int lo = rowLo(tm), hi = rowHi(tm);
        int mx = 0;
        for (int r = lo; r <= hi; ++r) {
            int c = tm + 1 - r;
            mx = max(mx, G[r][c]);
        }
        diagMax[tm] = mx;
    }

    // Range maximum of diagMax.
    vector<vector<int>> diagRangeMax(M + 2, vector<int>(M + 2, 0));
    for (int L = 2; L <= M; ++L) {
        int mx = 0;
        for (int R = L; R <= M; ++R) {
            mx = max(mx, diagMax[R]);
            diagRangeMax[L][R] = mx;
        }
    }

    // prefMin[t] = minimum possible maximum on a path prefix from time 2 to time t.
    vector<int> prefMin(M + 1, INF);
    {
        vector<int> prevDist(n + 1, INF), curDist(n + 1, INF);
        int prevLo = 2, prevHi = 2;
        prevDist[2] = G[2][1];
        prefMin[2] = G[2][1];

        for (int tm = 3; tm <= M; ++tm) {
            int lo = rowLo(tm), hi = rowHi(tm);
            int best = INF;

            for (int r = lo; r <= hi; ++r) {
                int c = tm + 1 - r;
                int bestPred = INF;

                if (r - 1 >= prevLo && r - 1 <= prevHi) {
                    bestPred = min(bestPred, prevDist[r - 1]);
                }
                if (r >= prevLo && r <= prevHi) {
                    bestPred = min(bestPred, prevDist[r]);
                }

                if (bestPred < INF) {
                    curDist[r] = max(G[r][c], bestPred);
                    best = min(best, curDist[r]);
                } else {
                    curDist[r] = INF;
                }
            }

            swap(prevDist, curDist);
            prevLo = lo;
            prevHi = hi;
            prefMin[tm] = best;
        }
    }

    // windowMin[len][t] = minimum possible maximum over a segment of len head
    // positions ending at time t, with free valid starting cell on diagonal t-len+1.
    vector<vector<int>> windowMin(n + 1, vector<int>(M + 1, INF));
    {
        vector<int> prevDist(n + 1, INF), curDist(n + 1, INF);

        for (int s = 2; s <= M; ++s) {
            int prevLo = rowLo(s), prevHi = rowHi(s);
            int startBest = INF;

            for (int r = prevLo; r <= prevHi; ++r) {
                int c = s + 1 - r;
                prevDist[r] = G[r][c];
                startBest = min(startBest, prevDist[r]);
            }
            windowMin[1][s] = startBest;

            for (int len = 2; len <= n && s + len - 1 <= M; ++len) {
                int tm = s + len - 1;
                int lo = rowLo(tm), hi = rowHi(tm);
                int best = INF;

                for (int r = lo; r <= hi; ++r) {
                    int c = tm + 1 - r;
                    int bestPred = INF;

                    if (r - 1 >= prevLo && r - 1 <= prevHi) {
                        bestPred = min(bestPred, prevDist[r - 1]);
                    }
                    if (r >= prevLo && r <= prevHi) {
                        bestPred = min(bestPred, prevDist[r]);
                    }

                    if (bestPred < INF) {
                        curDist[r] = max(G[r][c], bestPred);
                        best = min(best, curDist[r]);
                    } else {
                        curDist[r] = INF;
                    }
                }

                swap(prevDist, curDist);
                prevLo = lo;
                prevHi = hi;
                windowMin[len][tm] = best;
            }
        }
    }

    auto getLowerBound = [&](int l, int T) -> int {
        if (T <= l) {
            return max(prefMin[T], rowPref[l - T + 1]);
        } else {
            return windowMin[l][T];
        }
    };

    auto getStaticUpperBound = [&](int l, int T) -> int {
        if (T <= l) {
            return max(rowPref[l - T + 1], diagRangeMax[2][T]);
        } else {
            int s = T - l + 1;
            return diagRangeMax[s][T];
        }
    };

    // Segment trees (one per length l) storing values of known head positions.
    int baseSize = 1;
    while (baseSize < M) baseSize <<= 1;
    int segBlock = 2 * baseSize;
    vector<int> seg((n + 1) * segBlock, 0);

    auto segUpdate = [&](int l, int tm, int value) {
        int off = l * segBlock;
        int idx = baseSize + tm - 1;
        if (seg[off + idx] >= value) return;
        seg[off + idx] = value;
        idx >>= 1;
        while (idx >= 1) {
            seg[off + idx] = max(seg[off + (idx << 1)],
                                 seg[off + (idx << 1) + 1]);
            idx >>= 1;
        }
    };

    auto segQuery = [&](int l, int L, int R) -> int {
        if (L > R) return 0;
        int off = l * segBlock;
        int a = baseSize + L - 1;
        int b = baseSize + R - 1;
        int res = 0;

        while (a <= b) {
            if (a & 1) res = max(res, seg[off + a++]);
            if (!(b & 1)) res = max(res, seg[off + b--]);
            a >>= 1;
            b >>= 1;
        }
        return res;
    };

    // Upper bounds for individual head positions obtained from previous answers.
    const int UB_INF = totalValues + 1;
    const int stride = M + 2;
    vector<int> covUpper((n + 1) * stride, UB_INF);

    priority_queue<int> best;

    auto addValue = [&](int v) {
        if ((int)best.size() < m) {
            best.push(v);
        } else if (v < best.top()) {
            best.pop();
            best.push(v);
        }
    };

    auto resolveKnown = [&](int l, int T, int v) {
        addValue(v);

        int L, R;
        if (T <= l) {
            L = 2;
            R = T;
        } else {
            L = T - l + 1;
            R = T;
        }

        int base = l * stride;
        for (int tm = L; tm <= R; ++tm) {
            if (v < covUpper[base + tm]) {
                covUpper[base + tm] = v;
            }
        }

        if (1 <= v && v <= totalValues && posR[v] >= 2) {
            int tau = posR[v] + posC[v] - 1;
            segUpdate(l, tau, v);
        }
    };

    // Deterministic entries.

    // T = 1.
    for (int l = 1; l <= n; ++l) {
        addValue(rowPref[l]);
    }

    // T = 2.
    int fixedSecondValue = G[2][1];
    for (int l = 1; l <= n; ++l) {
        addValue(max(fixedSecondValue, rowPref[l - 1]));
    }

    // Length 1 at the final time.
    addValue(G[n][n]);

    priority_queue<Item, vector<Item>, ItemCmp> pq;

    for (int l = 1; l <= n; ++l) {
        for (int T = 1; T <= M; ++T) {
            if (T == 1 || T == 2) continue;
            if (l == 1 && T == M) continue;

            int lb = getLowerBound(l, T);
            pq.push({lb, l, T});
        }
    }

    while (!pq.empty()) {
        Item curItem = pq.top();
        pq.pop();

        int l = curItem.l;
        int T = curItem.t;

        int L, R;
        if (T <= l) {
            L = 2;
            R = T;
        } else {
            L = T - l + 1;
            R = T;
        }

        int knownWaypointMax = segQuery(l, L, R);
        int lower = max(getLowerBound(l, T), knownWaypointMax);

        // Lazy update occurs only when necessary.
        if (lower > curItem.val) {
            pq.push({lower, l, T});
            continue;
        }

        if ((int)best.size() >= m && lower >= best.top()) {
            break;
        }

        int upper = getStaticUpperBound(l, T);
        bool inferred = false;
        int inferredValue = 0;

        if (lower == upper) {
            inferred = true;
            inferredValue = lower;
        } else {
            int base = l * stride;
            bool covered = true;
            int pathUpper = 0;

            for (int tm = L; tm <= R; ++tm) {
                int u = covUpper[base + tm];
                if (u == UB_INF) {
                    covered = false;
                    break;
                }
                pathUpper = max(pathUpper, u);
            }

            if (covered) {
                int fullUpper = pathUpper;
                if (T <= l) {
                    fullUpper = max(fullUpper, rowPref[l - T + 1]);
                }
                upper = min(upper, fullUpper);

                if (lower == upper) {
                    inferred = true;
                    inferredValue = lower;
                }
            }
        }

        if (inferred) {
            resolveKnown(l, T, inferredValue);
            continue;
        }

        cout << "? " << l << ' ' << T << '\n' << flush;

        int answer;
        if (!(cin >> answer)) return 0;
        if (answer == -1) return 0;

        resolveKnown(l, T, answer);
    }

    vector<int> result;
    result.reserve(m);
    while (!best.empty()) {
        result.push_back(best.top());
        best.pop();
    }
    sort(result.begin(), result.end());

    cout << '!';
    for (int v : result) {
        cout << ' ' << v;
    }
    cout << '\n' << flush;

    return 0;
}
