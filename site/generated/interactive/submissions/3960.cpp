#include <bits/stdc++.h>
using namespace std;

int n;
long long usedK = 0;
int qcount = 0;
vector<int> anc[2];
vector<int> unknown_list;

// read n and perform a machine query on labels v (size >=2, distinct)
int ask(const vector<int>& v) {
    // print ? k labels
    cout << '?' << ' ' << v.size();
    for (int x : v) cout << ' ' << x;
    cout << '\n' << flush;
    usedK += (long long)v.size();
    qcount++;
    int ans;
    if (!(cin >> ans)) exit(0);
    return ans;
}

// fast identity path answer helper not needed; interactive ask used

// estimate optimal worst-case remaining queries from anchors a,b (a>=b) and R unknowns
long long v_est(int a, int b, int R) {
    if (a < b) swap(a, b);
    if (R <= 0) return 0;
    // We only need best value and qstar; scan q = 0..R
    long long best = (long long)4e18;
    for (int q = 0; q <= R; ++q) {
        int total = a + b + q;
        int bal = (total + 1) / 2; // ceil(total/2)
        int M = max(a, bal);
        int cap = max(M, 2);
        int rem = R - q;
        long long batches = (rem == 0) ? 0 : ((long long)rem + cap - 1) / cap;
        long long val = (long long)q + batches;
        if (val < best) best = val;
    }
    return best;
}

int bestQSparse(int a, int b, int R) {
    if (a < b) swap(a, b);
    long long best = (long long)4e18;
    int bestq = 0;
    for (int q = 0; q <= R; ++q) {
        int total = a + b + q;
        int bal = (total + 1) / 2;
        int M = max(a, bal);
        int cap = max(M, 2);
        int rem = R - q;
        long long batches = (rem == 0) ? 0 : ((long long)rem + cap - 1) / cap;
        long long val = (long long)q + batches;
        if (val < best) {
            best = val;
            bestq = q;
        }
    }
    return bestq;
}

// DP for worst-case query count and total length of sparse recursion
struct DPKey {
    int L, c;
    bool operator==(DPKey const& o) const { return L == o.L && c == o.c; }
};
struct DPKeyHash {
    size_t operator()(DPKey const& k) const {
        return (uint64_t)k.L * 1000003ULL + k.c;
    }
};
unordered_map<DPKey, long long, DPKeyHash> memoLen;
unordered_map<DPKey, long long, DPKeyHash> memoQ;

long long sparseWorstLen(int L, int c) {
    if (c <= 0 || L <= 2) return 0;
    DPKey key{L, c};
    auto it = memoLen.find(key);
    if (it != memoLen.end()) return it->second;
    int L1 = (L + 1) / 2;
    int L2 = L - L1 + 1; // labels overlap at mid, gaps partition
    long long best = -1;
    int lo = max(0, c - (L2 - 1));
    int hi = min(c, L1 - 1);
    for (int cL = lo; cL <= hi; ++cL) {
        int cR = c - cL;
        long long len = L1 + sparseWorstLen(L1, cL) + sparseWorstLen(L2, cR);
        if (len > best) best = len;
    }
    if (best < 0) best = 0;
    memoLen[key] = best;
    return best;
}

long long sparseWorstQ(int L, int c) {
    if (c <= 0 || L <= 2) return 0;
    DPKey key{L, c};
    auto it = memoQ.find(key);
    if (it != memoQ.end()) return it->second;
    int L1 = (L + 1) / 2;
    int L2 = L - L1 + 1;
    long long best = -1;
    int lo = max(0, c - (L2 - 1));
    int hi = min(c, L1 - 1);
    for (int cL = lo; cL <= hi; ++cL) {
        int cR = c - cL;
        long long q = 1 + sparseWorstQ(L1, cL) + sparseWorstQ(L2, cR);
        if (q > best) best = q;
    }
    if (best < 0) best = 0;
    memoQ[key] = best;
    return best;
}

vector<char> markGap;

// locate marked gaps among gaps of labels [l, r], chosen type is transitions if locateTrans else defects
void locateSparse(int l, int r, int count, bool locateTrans) {
    if (count <= 0) return;
    int L = r - l + 1;
    if (L <= 1) return;
    if (L == 2) {
        // only gap is l+1
        markGap[l + 1] = 1;
        return;
    }
    int L1 = (L + 1) / 2;
    int L2 = L - L1 + 1;
    int mid = l + L1 - 1; // left labels [l, mid] length L1; right labels [mid, r] length L2
    vector<int> path(L1);
    for (int i = 0; i < L1; ++i) path[i] = l + i;
    int ans = ask(path);
    int cL = locateTrans ? ans : (L1 - 1 - ans);
    int cR = count - cL;
    if (cL > 0) locateSparse(l, mid, cL, locateTrans);
    if (cR > 0) locateSparse(mid, r, cR, locateTrans);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    if (!(cin >> n)) return 0;
    if (n == 2) {
        // query both to be safe / fast: answer x0^x1
        vector<int> path = {0, 1};
        int a = ask(path);
        // x0=0 -> x1=a
        int totalB = a;
        cout << '!' << ' ' << (n - totalB) << '\n' << flush;
        return 0;
    }

    // First query: the whole path in label order.
    // For tiny n the direct anchor strategy is already optimal in worst case,
    // so avoid paying the extra full-length query there.
    bool useP1 = (n >= 12);
    int t = -1;
    if (useP1) {
        vector<int> path(n);
        iota(path.begin(), path.end(), 0);
        t = ask(path);
    }

    if (useP1) {
        if (t == 0) {
            cout << '!' << ' ' << n << '\n' << flush;
            return 0;
        }
        if (t == n - 1) {
            // perfectly alternating 0,1,0,1,...
            int A = (n + 1) / 2;
            cout << '!' << ' ' << A << '\n' << flush;
            return 0;
        }
        if (t == 1) {
            // one boundary: use special injective path of length n-1
            int N = n - 1;
            int m = N / 2;
            vector<int> Q;
            Q.reserve(N);
            for (int i = 0; i <= m; ++i) {
                Q.push_back(i);
                int h = m + 1 + i;
                if (h <= N - 1) Q.push_back(h);
            }
            int z = ask(Q);
            int b;
            if (z & 1) b = (z + 1) / 2;
            else b = N - z / 2;
            // number of A = b
            cout << '!' << ' ' << b << '\n' << flush;
            return 0;
        }
        int s = (n - 1) - t;
        int r = min(t, s);
        bool doneSparse = false;
        if (r >= 1 && r <= 60) {
            long long wLen = sparseWorstLen(n, r);
            long long wQ = sparseWorstQ(n, r);
            long long anchorQ = v_est(1, 0, n - 1);
            // Few transitions with long monochromatic runs are handled very
            // fast by the anchor strategy; only use sparse search for them when
            // it is dramatically better in worst case.  Near-alternating
            // strings (few defects) make the anchor strategy hit its worst case,
            // so sparse search is preferred there.
            long long thresholdQ;
            if (t < s) thresholdQ = (anchorQ * 2 + 8) / 9; // ~2/9 rounded up
            else thresholdQ = anchorQ;
            if (usedK + wLen <= 100000LL && wQ < thresholdQ) {
                bool locateTrans = (t <= s);
                markGap.assign(n, 0);
                locateSparse(0, n - 1, r, locateTrans);
                int prev = 0;
                long long totalB = 0;
                for (int j = 1; j <= n - 1; ++j) {
                    if (locateTrans) {
                        if (markGap[j]) prev ^= 1;
                    } else {
                        if (!markGap[j]) prev ^= 1;
                    }
                    totalB += prev;
                }
                cout << '!' << ' ' << (n - totalB) << '\n' << flush;
                return 0;
            }
        }
    }

    // Anchor algorithm
    anc[0].push_back(0); // mushroom 0 is species A (bit 0)
    unknown_list.reserve(n - 1);
    for (int i = 1; i < n; ++i) unknown_list.push_back(i);
    long long totalB = 0;

    while (!unknown_list.empty()) {
        int R = (int)unknown_list.size();
        int a = (int)anc[0].size();
        int b = (int)anc[1].size();
        int s = (a >= b) ? 0 : 1;
        int M = (a >= b) ? a : b;
        int cap = max(M, 2);
        int take;
        if (R <= cap) {
            take = R;
        } else {
            int qstar = bestQSparse(a, b, R);
            if (qstar == 0) take = cap;
            else take = 1;
        }
        // perform query
        if (take == 1) {
            int u = unknown_list.back();
            unknown_list.pop_back();
            // path [u, anchor_species_s]
            vector<int> path = {u, anc[s][0]};
            int ans = ask(path);
            int xu = s ^ ans;
            totalB += xu;
            anc[xu].push_back(u);
        } else if (take == 2) {
            int u = unknown_list.back(); unknown_list.pop_back();
            int v = unknown_list.back(); unknown_list.pop_back();
            // path [u, anchor_s, v]
            vector<int> path = {u, anc[s][0], v};
            int ans = ask(path);
            // ans = (x_u xor s) + (x_v xor s)
            if (s == 0) totalB += ans;
            else totalB += 2 - ans;
            if (ans == 0) {
                anc[s].push_back(u);
                anc[s].push_back(v);
            } else if (ans == 2) {
                anc[1 - s].push_back(u);
                anc[1 - s].push_back(v);
            }
        } else {
            // take >= 3, need take anchors of species s
            vector<int> us(take);
            for (int i = 0; i < take; ++i) {
                us[i] = unknown_list.back();
                unknown_list.pop_back();
            }
            vector<int> path;
            path.reserve(2 * take);
            // [u1, a1, u2, a2, ..., u_take, a_take]
            for (int i = 0; i < take; ++i) {
                path.push_back(us[i]);
                path.push_back(anc[s][i]);
            }
            int ans = ask(path);
            int p = ans & 1;
            int sumz = (ans + p) / 2;
            if (s == 0) totalB += sumz;
            else totalB += take - sumz;
            if (sumz == 0) {
                for (int u : us) anc[s].push_back(u);
            } else if (sumz == take) {
                for (int u : us) anc[1 - s].push_back(u);
            }
        }
    }
    cout << '!' << ' ' << (n - totalB) << '\n' << flush;
    return 0;
}
