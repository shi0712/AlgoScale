#include <bits/stdc++.h>
#include <unistd.h>
using namespace std;

struct FastInput {
    static const int SZ = 1 << 16;
    char buf[SZ];
    int idx = 0, sz = 0;
    inline char getChar() {
        if (idx >= sz) {
            ssize_t r = read(0, buf, SZ);
            if (r <= 0) return 0;
            sz = (int)r; idx = 0;
        }
        return buf[idx++];
    }
    long long nextLong() {
        char c = getChar();
        while (c && c <= ' ') c = getChar();
        bool neg = false;
        if (c == '-') { neg = true; c = getChar(); }
        long long x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return neg ? -x : x;
    }
};

static inline void appendInt(string &s, long long x) {
    if (x == 0) { s.push_back('0'); return; }
    if (x < 0) { s.push_back('-'); x = -x; }
    char tmp[24]; int n = 0;
    while (x > 0) { tmp[n++] = char('0' + x % 10); x /= 10; }
    while (n) s.push_back(tmp[--n]);
}

struct Comp {
    int L, R;
    long long w;
    long long uLeft; // upper bound on original gap between L-1 and L (valid if hasU)
    bool hasU;
};

int main() {
    FastInput in;
    int n = (int)in.nextLong();
    if (n <= 0) return 0;

    const int BATCH = 256;
    auto writeAll = [](const string &s) {
        size_t off = 0;
        while (off < s.size()) {
            ssize_t r = write(1, s.data() + off, s.size() - off);
            if (r <= 0) break;
            off += (size_t)r;
        }
    };
    auto queryBatch = [&](const vector<pair<int,int>> &qs, vector<long long> &ans) {
        ans.resize(qs.size());
        size_t i = 0;
        while (i < qs.size()) {
            size_t j = min(qs.size(), i + (size_t)BATCH);
            string out;
            out.reserve((j - i) * 16);
            for (size_t t = i; t < j; ++t) {
                out += "? ";
                appendInt(out, qs[t].first + 1);
                out.push_back(' ');
                appendInt(out, qs[t].second + 1);
                out.push_back('\n');
            }
            writeAll(out);
            for (size_t t = i; t < j; ++t) ans[t] = in.nextLong();
            i = j;
        }
    };

    // Query all singletons in batches.
    vector<long long> sing(n);
    {
        vector<pair<int,int>> qs;
        qs.reserve(n);
        for (int i = 0; i < n; ++i) qs.push_back({i, i});
        queryBatch(qs, sing);
    }

    // Build maximal contiguous positive blocks.
    vector<int> pos;
    pos.reserve(n);
    for (int i = 0; i < n; ++i) if (sing[i] > 0) pos.push_back(i);

    vector<long long> b(n, 0);
    if (pos.empty()) {
        string out = "!";
        for (int i = 0; i < n; ++i) { out.push_back(' '); out.push_back('0'); }
        out.push_back('\n');
        writeAll(out);
        return 0;
    }
    for (int p : pos) b[p] = sing[p];

    struct Block { int L, R; long long w; };
    vector<Block> blocks;
    for (int i = 0; i < (int)pos.size(); ) {
        int j = i;
        long long w = 0;
        while (j + 1 < (int)pos.size() && pos[j + 1] == pos[j] + 1) {
            w += sing[pos[j]]; // will add last after loop
            ++j;
        }
        w += sing[pos[j]];
        blocks.push_back({pos[i], pos[j], w});
        i = j + 1;
    }
    int k = (int)blocks.size();

    if (k == 1) {
        // All positive positions are in one contiguous positive run; nonpositive positions set to 0.
        string out = "!";
        for (int i = 0; i < n; ++i) { out.push_back(' '); appendInt(out, b[i]); }
        out.push_back('\n');
        writeAll(out);
        return 0;
    }

    const long long UNSET = LLONG_MIN;
    vector<long long> cache((size_t)k * k, UNSET);
    auto cidx = [k](int l, int r) -> size_t { return (size_t)l * k + r; };

    vector<long long> gapVal(k - 1, 0);
    int adaptiveCount = 0;
    int CAP = 6000;
    bool batchMode = false;

    // Correct prefetch using pair block indices.
    auto prefetchAllImpl = [&]() {
        vector<pair<int,int>> qpos; // original positions
        vector<pair<int,int>> idxPairs;
        qpos.reserve(BATCH * 2);
        idxPairs.reserve(BATCH * 2);
        vector<long long> ans;
        auto flush = [&]() {
            if (qpos.empty()) return;
            queryBatch(qpos, ans);
            for (size_t z = 0; z < qpos.size(); ++z)
                cache[cidx(idxPairs[z].first, idxPairs[z].second)] = ans[z];
            qpos.clear(); idxPairs.clear();
        };
        for (int l = 0; l < k; ++l) {
            for (int r = l + 1; r < k; ++r) {
                if (cache[cidx(l, r)] == UNSET) {
                    qpos.push_back({blocks[l].L, blocks[r].R});
                    idxPairs.push_back({l, r});
                    if ((int)qpos.size() >= BATCH) flush();
                }
            }
        }
        flush();
    };

    auto getF = [&](int l, int r) -> long long {
        if (l == r) return blocks[l].w;
        size_t id = cidx(l, r);
        if (cache[id] != UNSET) return cache[id];
        if (!batchMode) {
            vector<pair<int,int>> qs = {{blocks[l].L, blocks[r].R}};
            vector<long long> ans;
            queryBatch(qs, ans);
            cache[id] = ans[0];
            ++adaptiveCount;
            if (adaptiveCount >= CAP) {
                batchMode = true;
                prefetchAllImpl();
            }
            return cache[id];
        } else {
            // Should have been prefetched.
            return cache[id];
        }
    };

    // Assign canonical gaps between a list of adjacent supercomponents when merging with total T.
    auto assignMerge = [&](const vector<Comp> &comps, long long T) {
        int m = (int)comps.size();
        if (m <= 1) return;
        vector<long long> prefW(m + 1, 0);
        for (int i = 0; i < m; ++i) prefW[i + 1] = prefW[i] + comps[i].w;
        const long long INF = (long long)4e18;
        vector<long long> dist(m, INF);
        dist[0] = 0;
        for (int j = 1; j < m; ++j) {
            long long best = INF;
            long long mx = 0;
            // Scan i from j-1 downto 0 while maintaining max weight on [i..j].
            for (int i = j - 1; i >= 0; --i) {
                mx = max(mx, comps[i].w);
                if (i == j - 1) mx = max(mx, comps[j].w);
                long long bound = (i == 0 && j == m - 1) ? T : mx;
                long long C = bound - (prefW[j + 1] - prefW[i]);
                long long cand = dist[i] + C;
                if (cand < best) best = cand;
            }
            dist[j] = best;
        }
        for (int t = 0; t + 1 < m; ++t) {
            long long S = dist[t + 1] - dist[t];
            int gi = comps[t].R; // original gap between block R and R+1
            gapVal[gi] = S;
        }
    };

    vector<Comp> st;
    st.reserve(k);

    for (int bi = 0; bi < k; ++bi) {
        st.push_back({bi, bi, blocks[bi].w, 0, false});
        while (true) {
            bool changed = false;
            // Verify boundary between last two components if not yet done.
            if (st.size() >= 2 && !st.back().hasU) {
                int sz = (int)st.size();
                long long A = st[sz - 2].w;
                long long B = st[sz - 1].w;
                int l = st[sz - 2].L;
                int r = st[sz - 1].R;
                long long T = getF(l, r);
                if (T > max(A, B)) {
                    vector<Comp> comps = {st[sz - 2], st[sz - 1]};
                    assignMerge(comps, T);
                    Comp nc;
                    nc.L = comps[0].L;
                    nc.R = comps[1].R;
                    nc.w = T;
                    nc.uLeft = comps[0].uLeft;
                    nc.hasU = comps[0].hasU;
                    st.pop_back(); st.pop_back();
                    st.push_back(nc);
                    changed = true;
                    continue;
                } else {
                    st.back().uLeft = T - A - B;
                    st.back().hasU = true;
                }
            }
            int m = (int)st.size();
            if (m < 2) break;

            // suffix arrays over current stack
            vector<long long> sufW(m), sufU(m), sufMax(m);
            sufW[m - 1] = st[m - 1].w;
            sufU[m - 1] = 0;
            sufMax[m - 1] = st[m - 1].w;
            for (int i = m - 2; i >= 0; --i) {
                sufW[i] = sufW[i + 1] + st[i].w;
                sufU[i] = sufU[i + 1] + st[i + 1].uLeft;
                sufMax[i] = max(sufMax[i + 1], st[i].w);
            }

            int active_i = -1;
            long long active_T = 0;
            int R = m - 2; // start index ranges 0..m-2
            while (R >= 0) {
                long long M = sufMax[R];
                int L = R;
                while (L - 1 >= 0 && sufMax[L - 1] == M) --L;
                bool hasPot = false;
                for (int i = L; i <= R; ++i) {
                    if (sufW[i] + sufU[i] > M) { hasPot = true; break; }
                }
                if (hasPot) {
                    long long T = getF(st[L].L, st[m - 1].R);
                    if (T > M) {
                        // Largest start i in [L,R] with F(i,end) > M.
                        int lo = L, hi = R, bestI = L;
                        long long bestT = T;
                        while (lo <= hi) {
                            int mid = (lo + hi) >> 1;
                            long long Tm = getF(st[mid].L, st[m - 1].R);
                            if (Tm > M) {
                                bestI = mid;
                                bestT = Tm;
                                lo = mid + 1;
                            } else {
                                hi = mid - 1;
                            }
                        }
                        active_i = bestI;
                        active_T = bestT;
                        break;
                    } else {
                        if (L == R && R == m - 2) {
                            st[m - 1].uLeft = T - st[m - 2].w - st[m - 1].w;
                            st[m - 1].hasU = true;
                        }
                    }
                }
                R = L - 1;
            }
            if (active_i != -1) {
                vector<Comp> comps(st.begin() + active_i, st.end());
                assignMerge(comps, active_T);
                Comp nc;
                nc.L = comps.front().L;
                nc.R = comps.back().R;
                nc.w = active_T;
                nc.uLeft = comps.front().uLeft;
                nc.hasU = comps.front().hasU;
                st.resize(active_i);
                st.push_back(nc);
                changed = true;
                continue;
            }
            if (!changed) break;
        }
    }

    // Final solve remaining gaps among final stack components.
    {
        int m = (int)st.size();
        if (m > 1) {
            vector<long long> prefW(m + 1, 0);
            for (int i = 0; i < m; ++i) prefW[i + 1] = prefW[i] + st[i].w;
            const long long INF = (long long)4e18;
            vector<long long> dist(m, INF);
            dist[0] = 0;
            for (int j = 1; j < m; ++j) {
                long long best = INF;
                long long mx = st[j].w;
                for (int i = j - 1; i >= 0; --i) {
                    mx = max(mx, st[i].w);
                    long long C = mx - (prefW[j + 1] - prefW[i]);
                    long long cand = dist[i] + C;
                    if (cand < best) best = cand;
                }
                dist[j] = best;
            }
            for (int t = 0; t + 1 < m; ++t) {
                long long S = dist[t + 1] - dist[t];
                int gi = st[t].R;
                gapVal[gi] = S;
            }
        }
    }

    // Put gap totals into original positions.
    for (int gi = 0; gi < k - 1; ++gi) {
        int Lrun = blocks[gi].R + 1;
        int Rrun = blocks[gi + 1].L - 1;
        if (Lrun <= Rrun) {
            long long S = gapVal[gi];
            if (S > 0) S = 0; // safety, should be <= 0
            b[Lrun] = S;
            for (int p = Lrun + 1; p <= Rrun; ++p) b[p] = 0;
        }
    }

    string out;
    out.reserve((size_t)n * 14 + 4);
    out += "!";
    for (int i = 0; i < n; ++i) {
        out.push_back(' ');
        appendInt(out, b[i]);
    }
    out.push_back('\n');
    writeAll(out);
    return 0;
}
