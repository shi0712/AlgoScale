#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static const int64 LIM = 1'000'000'000LL;
static const int64 INF64 = 4'000'000'000'000'000'000LL;

class SegTree {
public:
    int n = 0;
    vector<int64> mn, lazy;

    SegTree() = default;

    explicit SegTree(const vector<int64>& a) {
        init(a);
    }

    void init(const vector<int64>& a) {
        n = (int)a.size();
        if (n == 0) return;
        mn.assign(4 * n, 0);
        lazy.assign(4 * n, 0);
        build(1, 0, n, a);
    }

    void rangeAdd(int l, int r, int64 v) {
        if (n == 0 || l >= r) return;
        rangeAdd(1, 0, n, l, r, v);
    }

    void pointSet(int p, int64 v) {
        if (n == 0) return;
        pointSet(1, 0, n, p, v);
    }

    int64 getMin() const {
        if (n == 0) return INF64;
        return mn[1];
    }

private:
    void build(int node, int l, int r, const vector<int64>& a) {
        if (r - l == 1) {
            mn[node] = a[l];
            return;
        }
        int m = (l + r) >> 1;
        build(node << 1, l, m, a);
        build(node << 1 | 1, m, r, a);
        mn[node] = min(mn[node << 1], mn[node << 1 | 1]);
    }

    void apply(int node, int64 v) {
        mn[node] += v;
        lazy[node] += v;
    }

    void push(int node) {
        if (lazy[node] != 0) {
            apply(node << 1, lazy[node]);
            apply(node << 1 | 1, lazy[node]);
            lazy[node] = 0;
        }
    }

    void rangeAdd(int node, int l, int r, int ql, int qr, int64 v) {
        if (qr <= l || r <= ql) return;
        if (ql <= l && r <= qr) {
            apply(node, v);
            return;
        }
        push(node);
        int m = (l + r) >> 1;
        rangeAdd(node << 1, l, m, ql, qr, v);
        rangeAdd(node << 1 | 1, m, r, ql, qr, v);
        mn[node] = min(mn[node << 1], mn[node << 1 | 1]);
    }

    void pointSet(int node, int l, int r, int p, int64 v) {
        if (r - l == 1) {
            mn[node] = v;
            lazy[node] = 0;
            return;
        }
        push(node);
        int m = (l + r) >> 1;
        if (p < m) pointSet(node << 1, l, m, p, v);
        else pointSet(node << 1 | 1, m, r, p, v);
        mn[node] = min(mn[node << 1], mn[node << 1 | 1]);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        int n;
        int64 W;
        cin >> n >> W;

        vector<int64> w(n), r(n);
        for (int i = 0; i < n; ++i) cin >> w[i];
        for (int i = 0; i < n; ++i) cin >> r[i];

        vector<int> ord; // fixed-weight items, sorted by (weight, index)
        vector<int> Bidx; // items with known weight and unknown value
        vector<int> valAll; // items with known value (A or C)
        int Ccount = 0;
        int minCIndex = -1;

        for (int i = 0; i < n; ++i) {
            if (w[i] > 0) {
                ord.push_back(i);
                if (r[i] == 0) Bidx.push_back(i);
            } else {
                ++Ccount;
                if (minCIndex == -1) minCIndex = i;
            }
            if (r[i] > 0) valAll.push_back(i);
        }

        sort(ord.begin(), ord.end(), [&](int a, int b) {
            if (w[a] != w[b]) return w[a] < w[b];
            return a < b;
        });

        int M = (int)ord.size();
        vector<int> rankOf(n, -1);
        vector<int64> prefWeight(M + 1, 0);
        for (int i = 0; i < M; ++i) {
            rankOf[ord[i]] = i;
            prefWeight[i + 1] = prefWeight[i] + w[ord[i]];
        }

        sort(valAll.begin(), valAll.end(), [&](int a, int b) {
            if (r[a] != r[b]) return r[a] > r[b];
            return a < b;
        });

        vector<int> valTop, valMid, valBot;
        for (int id : valAll) {
            if (r[id] == LIM) valTop.push_back(id);
            else if (r[id] > 1) valMid.push_back(id);
            else valBot.push_back(id);
        }

        // Bidx is already sorted by original index.
        // Earliest selected/unselected B by weight prefix.
        vector<int> prefMinB(M + 1, -1), sufMinB(M + 1, -1);

        auto updMin = [](int cur, int x) -> int {
            if (cur == -1) return x;
            return min(cur, x);
        };

        for (int i = 0; i < M; ++i) {
            prefMinB[i + 1] = prefMinB[i];
            int id = ord[i];
            if (w[id] > 0 && r[id] == 0) {
                prefMinB[i + 1] = updMin(prefMinB[i + 1], id);
            }
        }

        for (int i = M - 1; i >= 0; --i) {
            sufMinB[i] = sufMinB[i + 1];
            int id = ord[i];
            if (w[id] > 0 && r[id] == 0) {
                sufMinB[i] = updMin(sufMinB[i], id);
            }
        }

        auto earliestBobItem = [&](int k) -> int {
            int cand = -1;

            if (!valTop.empty()) cand = valTop[0];
            if (prefMinB[k] != -1) {
                cand = (cand == -1 ? prefMinB[k] : min(cand, prefMinB[k]));
            }
            if (cand != -1) return cand;

            if (!valMid.empty()) return valMid[0];

            if (!valBot.empty()) cand = valBot[0];
            if (sufMinB[k] != -1) {
                cand = (cand == -1 ? sufMinB[k] : min(cand, sufMinB[k]));
            }
            return cand;
        };

        auto capOfC = [&](int id, int64 m, int j) -> int64 {
            if (m == LIM) return 1;
            return (id < j ? m : m - 1);
        };

        // Predicate: Bob-prefix capacity condition + Alice boundary reachability.
        // It is monotone in k.
        auto predicate = [&](int k) -> bool {
            bool hasFixedU = (k < M);
            bool hasCU = (Ccount > 0);

            int64 m;
            int j = -1;
            if (hasFixedU) {
                m = w[ord[k]];
                j = ord[k];
            } else {
                m = LIM;
            }

            bool anyU = hasFixedU || hasCU;
            int64 L = anyU ? max<int64>(0, W - m + 1) : 0;

            int64 P = prefWeight[k];
            int64 cumFixed = 0;
            int64 capBefore = 0;
            int64 totalCap = 0;

            bool ok = true;
            int first = -1;
            int64 firstCap = 0;

            auto recordFirst = [&](int id) {
                if (first == -1) first = id;
            };

            auto deadline = [&](int id) {
                int64 req = W - w[id] + 1;
                if (req > 0) {
                    if (cumFixed + capBefore < req) ok = false;
                }
            };

            auto processAC = [&](int id) {
                recordFirst(id);
                if (w[id] > 0) {
                    // Type A
                    if (rankOf[id] < k) cumFixed += w[id];
                    else deadline(id);
                } else {
                    // Type C
                    int64 cap = capOfC(id, m, j);
                    if (first == id) firstCap = cap;
                    capBefore += cap;
                    totalCap += cap;
                }
            };

            // Top zone: fixed value 1e9 and selected B.
            {
                size_t p = 0, q = 0;
                while (true) {
                    while (q < Bidx.size() && rankOf[Bidx[q]] >= k) ++q;
                    bool hp = (p < valTop.size());
                    bool hq = (q < Bidx.size());
                    if (!hp && !hq) break;

                    if (hq && (!hp || Bidx[q] < valTop[p])) {
                        int id = Bidx[q++];
                        recordFirst(id);
                        cumFixed += w[id];
                    } else {
                        int id = valTop[p++];
                        processAC(id);
                    }
                }
            }

            // Middle zone.
            for (int id : valMid) {
                processAC(id);
            }

            // Bottom zone: fixed value 1 and unselected B.
            {
                size_t p = 0, q = 0;
                while (true) {
                    while (q < Bidx.size() && rankOf[Bidx[q]] < k) ++q;
                    bool hp = (p < valBot.size());
                    bool hq = (q < Bidx.size());
                    if (!hp && !hq) break;

                    if (hq && (!hp || Bidx[q] < valBot[p])) {
                        int id = Bidx[q++];
                        recordFirst(id);
                        deadline(id);
                    } else {
                        int id = valBot[p++];
                        processAC(id);
                    }
                }
            }

            if (!ok) return false;

            if (W == LIM && first != -1 && w[first] == 0 && firstCap < 1) {
                return false;
            }

            if (L > P + totalCap) return false;
            return true;
        };

        // Minimal k satisfying the monotone predicate.
        int lo = 0, hi = M;
        while (lo < hi) {
            int mid = (lo + hi) >> 1;
            if (predicate(mid)) hi = mid;
            else lo = mid + 1;
        }
        int kStart = lo;

        // Build static slots for tail-sum maintenance.
        // Slots contain all A and B items:
        // A items ordered by fixed value descending, with B slots inserted at value 1.
        vector<int> topAids;
        for (int id : valTop) {
            if (w[id] > 0) topAids.push_back(id);
        }

        vector<int> A_gt1, A_r1;
        for (int id : valTop) {
            if (w[id] > 0) A_gt1.push_back(id);
        }
        for (int id : valMid) {
            if (w[id] > 0) A_gt1.push_back(id);
        }
        for (int id : valBot) {
            if (w[id] > 0) A_r1.push_back(id);
        }

        vector<int> slots;
        slots.reserve(M);
        vector<int> slotPos(n, -1);

        for (int id : A_gt1) {
            slotPos[id] = (int)slots.size();
            slots.push_back(id);
        }

        // Merge A_r1 and Bidx by original index.
        {
            size_t p = 0, q = 0;
            while (p < A_r1.size() || q < Bidx.size()) {
                if (q >= Bidx.size() || (p < A_r1.size() && A_r1[p] < Bidx[q])) {
                    int id = A_r1[p++];
                    slotPos[id] = (int)slots.size();
                    slots.push_back(id);
                } else {
                    int id = Bidx[q++];
                    slotPos[id] = (int)slots.size();
                    slots.push_back(id);
                }
            }
        }

        vector<int64> initSlots(M);
        for (int i = 0; i < M; ++i) {
            int id = slots[i];
            initSlots[i] = w[id] - 1; // slack = w - 1 - tail
        }

        SegTree seg;
        if (M > 0) seg.init(initSlots);

        auto applySelection = [&](int id) {
            if (M == 0) return;
            if (r[id] > 0) {
                // Type A: selected item is after all earlier positions in Bob order.
                int p = slotPos[id];
                seg.rangeAdd(0, p, -w[id]);
                seg.pointSet(p, INF64);
            } else {
                // Type B: moves to value 1e9; affects only A items with value 1e9
                // whose index is smaller than this B's index.
                int cnt = (int)(lower_bound(topAids.begin(), topAids.end(), id) - topAids.begin());
                seg.rangeAdd(0, cnt, -w[id]);
                seg.pointSet(slotPos[id], INF64);
            }
        };

        auto specialFinalCheck = [&](int k, int64 P) -> bool {
            if (W != LIM) return true;

            // If a selected fixed item has weight 1e9, it consumes the whole capacity.
            // All unselected C items must come after it in weight-tie order.
            if (k > 0 && w[ord[k - 1]] == LIM) {
                if (minCIndex != -1 && minCIndex < ord[k - 1]) return false;
            }

            int e = earliestBobItem(k);
            if (e != -1 && w[e] == 0) {
                // The first Bob item is C and must be selected with positive weight.
                if (P + 1 > W) return false;
            }
            return true;
        };

        int finalK = -1;
        int64 curP = 0;

        for (int k = 0; k <= M; ++k) {
            if (k >= kStart) {
                if (curP > W) break;

                bool tailOK = (M == 0 ? true : seg.getMin() >= 0);
                if (tailOK && specialFinalCheck(k, curP)) {
                    finalK = k;
                    break;
                }
            }

            if (k == M) break;

            int id = ord[k];
            curP += w[id];
            applySelection(id);
        }

        if (finalK == -1) {
            cout << "No\n";
            continue;
        }

        // Construct C weights for finalK.
        bool hasFixedU = (finalK < M);
        bool hasCU = (Ccount > 0);

        int64 m;
        int j = -1;
        if (hasFixedU) {
            m = w[ord[finalK]];
            j = ord[finalK];
        } else {
            m = LIM;
        }

        bool anyU = hasFixedU || hasCU;
        int64 L = anyU ? max<int64>(0, W - m + 1) : 0;
        int64 P = prefWeight[finalK];

        int earliest = earliestBobItem(finalK);
        int forceId = -1;
        if (W == LIM && earliest != -1 && w[earliest] == 0) {
            forceId = earliest;
        }

        vector<int64> cWeight(n, 0);
        vector<int64> capArr(n, 0);
        vector<int> seenC;
        seenC.reserve(Ccount);

        size_t ptr = 0;
        int64 cumFixed = 0;
        int64 cumC = 0;
        int64 totalCap = 0;
        bool constructOK = true;

        auto takeCapacity = [&](int64 need) -> bool {
            while (need > 0) {
                while (ptr < seenC.size() &&
                       cWeight[seenC[ptr]] >= capArr[seenC[ptr]]) {
                    ++ptr;
                }
                if (ptr >= seenC.size()) return false;

                int id = seenC[ptr];
                int64 avail = capArr[id] - cWeight[id];
                int64 take = min(avail, need);
                cWeight[id] += take;
                cumC += take;
                need -= take;

                if (cWeight[id] >= capArr[id]) ++ptr;
            }
            return true;
        };

        auto recordAndProcessC = [&](int id) {
            int64 cap = capOfC(id, m, j);
            capArr[id] = cap;
            totalCap += cap;

            if (cap > 0) seenC.push_back(id);

            if (forceId == id) {
                if (cap < 1) {
                    constructOK = false;
                    return;
                }
                if (cWeight[id] == 0) {
                    cWeight[id] = 1;
                    cumC += 1;
                }
            }
        };

        auto processDeadlineCtor = [&](int id) {
            if (!constructOK) return;
            int64 req = W - w[id] + 1;
            if (req <= 0) return;

            int64 need = req - cumFixed;
            if (need > cumC) {
                if (!takeCapacity(need - cumC)) constructOK = false;
            }
        };

        // Scan Bob order and allocate C weights greedily.
        {
            auto processAC = [&](int id) {
                if (!constructOK) return;
                if (w[id] > 0) {
                    if (rankOf[id] < finalK) cumFixed += w[id];
                    else processDeadlineCtor(id);
                } else {
                    recordAndProcessC(id);
                }
            };

            // Top.
            {
                size_t p = 0, q = 0;
                while (true) {
                    while (q < Bidx.size() && rankOf[Bidx[q]] >= finalK) ++q;
                    bool hp = (p < valTop.size());
                    bool hq = (q < Bidx.size());
                    if (!hp && !hq) break;

                    if (hq && (!hp || Bidx[q] < valTop[p])) {
                        int id = Bidx[q++];
                        cumFixed += w[id];
                    } else {
                        int id = valTop[p++];
                        processAC(id);
                    }
                }
            }

            // Middle.
            for (int id : valMid) processAC(id);

            // Bottom.
            {
                size_t p = 0, q = 0;
                while (true) {
                    while (q < Bidx.size() && rankOf[Bidx[q]] < finalK) ++q;
                    bool hp = (p < valBot.size());
                    bool hq = (q < Bidx.size());
                    if (!hp && !hq) break;

                    if (hq && (!hp || Bidx[q] < valBot[p])) {
                        int id = Bidx[q++];
                        processDeadlineCtor(id);
                    } else {
                        int id = valBot[p++];
                        processAC(id);
                    }
                }
            }
        }

        if (constructOK) {
            int64 targetC = max<int64>({cumC, L - P, 0LL});
            if (targetC > W - P) constructOK = false;
            if (targetC > totalCap) constructOK = false;

            if (constructOK && targetC > cumC) {
                if (!takeCapacity(targetC - cumC)) constructOK = false;
            }
        }

        if (!constructOK) {
            cout << "No\n";
            continue;
        }

        vector<int64> outW(n), outR(n);

        for (int i = 0; i < n; ++i) {
            if (w[i] > 0) {
                outW[i] = w[i];
            } else {
                outW[i] = (cWeight[i] > 0 ? cWeight[i] : LIM);
            }

            if (r[i] > 0) {
                outR[i] = r[i];
            } else {
                outR[i] = (rankOf[i] < finalK ? LIM : 1LL);
            }
        }

        cout << "Yes\n";
        for (int i = 0; i < n; ++i) {
            if (i) cout << ' ';
            cout << outW[i];
        }
        cout << '\n';
        for (int i = 0; i < n; ++i) {
            if (i) cout << ' ';
            cout << outR[i];
        }
        cout << '\n';
    }

    return 0;
}
