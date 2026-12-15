#include <bits/stdc++.h>
using namespace std;

struct Residual {
    int proxy;
    int s0;                 // value at proxy in candidate 0
    vector<pair<int,int>> cand0; // (leaf, value)
    vector<pair<int,int>> cand1;
};

static int N;
static vector<int> leafVal;
static vector<Residual> residuals;

static void sendLine(const string &s) {
    cout << s << '\n' << flush;
}

static long long askQuery(const vector<int> &verts) {
    // verts is the multiset list of vertices, size k in [1,N]
    string out;
    out.reserve(16 + verts.size() * 5);
    out += "? 1 ";
    out += to_string(verts.size());
    for (int v : verts) {
        out += ' ';
        out += to_string(v);
    }
    sendLine(out);
    long long res;
    if (!(cin >> res)) {
        // Judge closed stream
        exit(0);
    }
    return res;
}

static void doFlip(int u) {
    sendLine(string("? 2 ") + to_string(u));
}

// Decode a chunk with given leaves and weights, given S = sum w_i * x_i
// (for actual current values x_i of these leaves).
static void decodeChunk(const vector<int> &leaves, const vector<int> &weights, long long S, long long base) {
    int r = (int)leaves.size();
    if (r == 0) return;

    // Enumerate all sign assignments.
    vector<pair<int,int>> cands[3]; // store up to 3 just in case
    int cnt = 0;
    vector<int> signs(r);
    int total = 1 << r;
    for (int mask = 0; mask < total; ++mask) {
        long long sum = 0;
        vector<pair<int,int>> assign;
        assign.reserve(r);
        for (int i = 0; i < r; ++i) {
            int s = (mask & (1 << i)) ? 1 : -1;
            sum += (long long)weights[i] * s;
            assign.push_back({leaves[i], s});
        }
        if (sum == S) {
            if (cnt < 3) cands[cnt] = assign;
            ++cnt;
        }
    }

    if (cnt == 1) {
        for (auto &p : cands[0]) leafVal[p.first] = p.second;
    } else if (cnt == 2) {
        Residual res;
        res.cand0 = cands[0];
        res.cand1 = cands[1];
        res.proxy = -1;
        res.s0 = 0;
        for (int i = 0; i < r; ++i) {
            if (cands[0][i].second != cands[1][i].second) {
                res.proxy = cands[0][i].first;
                res.s0 = cands[0][i].second;
                break;
            }
        }
        // proxy must exist since assignments differ
        residuals.push_back(std::move(res));
    } else {
        // Should not happen with our weight constructions, but be safe:
        // query each leaf individually.
        for (int i = 0; i < r; ++i) {
            int u = leaves[i];
            long long got = askQuery(vector<int>{u});
            leafVal[u] = (int)(got - base);
        }
    }
}

static int floorLog2(int x) {
    int k = 0;
    while ((1 << (k + 1)) <= x) ++k;
    return k;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;
    for (int i = 0; i < N - 1; ++i) {
        int a, b;
        cin >> a >> b;
    }

    mt19937 rng((uint32_t)chrono::steady_clock::now().time_since_epoch().count() ^ (uint32_t)(uintptr_t)&rng);

    leafVal.assign(N + 1, 0);

    // All leaves are 2..N
    vector<int> remaining;
    for (int v = 2; v <= N; ++v) remaining.push_back(v);

    int curBase = 0; // f(u) = curBase + x_u for every leaf u in the current state
    int finalX1 = 0;
    bool rootIsOne = false;
    int B = 0;
    bool bIsZero = false;
    vector<int> ambLeaves;
    bool haveSpecial = false;

    // -------- First combined query: node 1 once + first leaf chunk if possible --------
    if (N == 2) {
        // Just query f(1)
        long long R = askQuery(vector<int>{1});
        if (R % 2 != 0) {
            rootIsOne = true;
            B = (R > 0 ? 1 : -1);
            curBase = B;
            finalX1 = B;
        } else {
            B = (int)R; // -2,0,2
            if (B == 0) {
                bIsZero = true;
                curBase = 0;
            } else {
                // B = +-2: flip node 1; leaf values remain, f'(u)=x_u
                doFlip(1);
                finalX1 = -B / 2;
                curBase = 0;
            }
        }
    } else {
        int Wmax = (N % 2 == 1) ? (N - 1) : (N - 2); // even, >=2 for N>=3
        int k0e = floorLog2(Wmax + 1);
        int Pe = (1 << k0e) - 1;
        int we = Wmax - Pe; // >=1
        int m = (int)remaining.size();
        vector<int> firstLeaves;
        vector<int> firstWeights;
        if (m >= k0e + 1) {
            firstLeaves.assign(remaining.begin(), remaining.begin() + (k0e + 1));
            firstWeights.reserve(k0e + 1);
            for (int j = 0; j < k0e; ++j) firstWeights.push_back(1 << j);
            firstWeights.push_back(we);
            shuffle(firstWeights.begin(), firstWeights.end(), rng);
        } else {
            // unique even-sum superincreasing weights of total 2^r <= Wmax
            int r = m;
            firstLeaves.assign(remaining.begin(), remaining.end());
            if (r == 1) {
                firstWeights.push_back(2);
            } else {
                for (int j = 0; j < r - 1; ++j) firstWeights.push_back(1 << j);
                firstWeights.push_back((1 << (r - 1)) + 1);
            }
        }
        int W = 0;
        for (int w : firstWeights) W += w;

        vector<int> verts;
        verts.reserve(1 + W);
        verts.push_back(1);
        for (size_t i = 0; i < firstLeaves.size(); ++i) {
            for (int t = 0; t < firstWeights[i]; ++t) verts.push_back(firstLeaves[i]);
        }
        long long R = askQuery(verts);
        int kTotal = 1 + W;

        if (R % 2 != 0) {
            // root = 1
            rootIsOne = true;
            B = (R > 0 ? 1 : -1);
            curBase = B;
            finalX1 = B;
            long long S = R - (long long)kTotal * B;
            decodeChunk(firstLeaves, firstWeights, S, curBase);
            // remove firstLeaves from remaining
            remaining.erase(remaining.begin(), remaining.begin() + firstLeaves.size());
        } else {
            // root is a leaf
            if (llabs(R) <= W) B = 0;
            else if (R > 0) B = 2;
            else B = -2;

            if (B == 0) {
                bIsZero = true;
                curBase = 0;
                long long S = R; // kTotal*B = 0
                decodeChunk(firstLeaves, firstWeights, S, curBase);
                remaining.erase(remaining.begin(), remaining.begin() + firstLeaves.size());
            } else {
                // B = +-2
                // Try to reuse the first chunk's D information to save one query.
                long long SD = R - (long long)kTotal * B;
                int s = B / 2; // +1 or -1
                vector<pair<int,int>> assign;
                // decode D candidates
                int r0 = (int)firstLeaves.size();
                int foundCnt = 0;
                vector<pair<int,int>> cand0;
                for (int mask = 0; mask < (1 << r0); ++mask) {
                    long long sum = 0;
                    vector<pair<int,int>> cur;
                    cur.reserve(r0);
                    for (int i = 0; i < r0; ++i) {
                        int val = (mask & (1 << i)) ? 1 : -1;
                        sum += (long long)firstWeights[i] * val;
                        cur.push_back({firstLeaves[i], val});
                    }
                    if (sum == SD) {
                        ++foundCnt;
                        if (foundCnt == 1) cand0 = cur;
                    }
                }
                bool useOpt = false;
                int acnt = 0;
                if (foundCnt == 1) {
                    for (auto &pr : cand0) if (pr.second != s) ++acnt;
                    // basic special query must fit in the coefficient budget
                    if ((long long)acnt * (acnt + 1) / 2 <= N) useOpt = true;
                }
                doFlip(1);
                finalX1 = -B / 2;
                curBase = 0;
                if (useOpt) {
                    // known values for D=+s leaves; ambiguous D=-s leaves collected
                    for (auto &pr : cand0) {
                        if (pr.second == s) {
                            leafVal[pr.first] = s;
                        } else {
                            ambLeaves.push_back(pr.first);
                        }
                    }
                    haveSpecial = true;
                    remaining.erase(remaining.begin(), remaining.begin() + firstLeaves.size());
                }
                // else fallback: leave remaining unchanged (all leaves)
            }
        }
    }

    // -------- General leaf recovery on remaining leaves with budget N --------
    int k0 = floorLog2(N + 1);
    int P = (1 << k0) - 1;
    int wExtra = N - P;

    while (!remaining.empty()) {
        int rem = (int)remaining.size();
        int r;
        vector<int> weights;
        if (wExtra > 0 && rem >= k0 + 1) {
            r = k0 + 1;
            weights.reserve(r);
            for (int j = 0; j < k0; ++j) weights.push_back(1 << j);
            weights.push_back(wExtra);
            shuffle(weights.begin(), weights.end(), rng);
        } else if (rem >= k0) {
            r = k0;
            weights.reserve(r);
            for (int j = 0; j < k0; ++j) weights.push_back(1 << j);
        } else {
            r = rem;
            weights.reserve(r);
            for (int j = 0; j < r; ++j) weights.push_back(1 << j);
        }

        vector<int> chunk(remaining.begin(), remaining.begin() + r);
        int sumW = 0;
        for (int w : weights) sumW += w;

        vector<int> verts;
        verts.reserve(sumW);
        for (int i = 0; i < r; ++i) {
            for (int t = 0; t < weights[i]; ++t) verts.push_back(chunk[i]);
        }
        long long resp = askQuery(verts);
        long long S = resp - (long long)sumW * curBase;
        decodeChunk(chunk, weights, S, curBase);

        remaining.erase(remaining.begin(), remaining.begin() + r);
    }

    // -------- Resolve residual ambiguities (and possible special first-chunk ambiguity) --------
    if (haveSpecial && !ambLeaves.empty()) {
        int a = (int)ambLeaves.size();
        int totalRes = (int)residuals.size();
        int cpack = 0;
        for (int c = min(totalRes, k0); c >= 0; --c) {
            long long RR = (1LL << c) - 1;
            long long Dsum = (RR + 1) * (long long)a * (a + 1) / 2;
            if (RR + Dsum <= N) { cpack = c; break; }
        }
        long long RR = (1LL << cpack) - 1;
        long long Dsum = (RR + 1) * (long long)a * (a + 1) / 2;

        vector<int> verts;
        long long sumW = 0;
        for (int i = 0; i < cpack; ++i) {
            int w = 1 << i;
            sumW += w;
            int p = residuals[i].proxy;
            for (int t = 0; t < w; ++t) verts.push_back(p);
        }
        for (int j = 1; j <= a; ++j) {
            long long d = (long long)j * (RR + 1);
            sumW += d;
            int u = ambLeaves[j - 1];
            for (long long t = 0; t < d; ++t) verts.push_back(u);
        }
        long long resp = askQuery(verts);
        long long S = resp - sumW * curBase;

        int foundState = -1, foundMask = -1;
        int sSpec = B / 2;
        for (int st = 0; st <= a && foundState == -1; ++st) {
            long long baseVal = -(long long)sSpec * Dsum;
            if (st > 0) baseVal += 2LL * sSpec * (long long)st * (RR + 1);
            for (int mask = 0; mask < (1 << cpack); ++mask) {
                long long val = baseVal;
                for (int i = 0; i < cpack; ++i) {
                    int bit = (mask >> i) & 1;
                    int sv = bit ? -residuals[i].s0 : residuals[i].s0;
                    val += (long long)(1 << i) * sv;
                }
                if (val == S) { foundState = st; foundMask = mask; break; }
            }
        }
        // apply special states
        for (int idx = 0; idx < a; ++idx) {
            int val = (foundState == idx + 1) ? sSpec : -sSpec;
            leafVal[ambLeaves[idx]] = val;
        }
        // apply packed residuals
        for (int i = 0; i < cpack; ++i) {
            int bit = (foundMask >> i) & 1;
            auto &assign = bit ? residuals[i].cand1 : residuals[i].cand0;
            for (auto &p : assign) leafVal[p.first] = p.second;
        }
        residuals.erase(residuals.begin(), residuals.begin() + cpack);
        ambLeaves.clear();
    }

    while (!residuals.empty()) {
        int b = min((int)residuals.size(), k0);
        vector<int> verts;
        int sumW = 0;
        for (int i = 0; i < b; ++i) {
            int w = 1 << i;
            sumW += w;
            int p = residuals[i].proxy;
            for (int t = 0; t < w; ++t) verts.push_back(p);
        }
        long long resp = askQuery(verts);
        long long S = resp - (long long)sumW * curBase;

        // enumerate bit patterns
        int found = -1;
        for (int mask = 0; mask < (1 << b); ++mask) {
            long long val = 0;
            for (int i = 0; i < b; ++i) {
                int bit = (mask >> i) & 1;
                int sv = bit ? -residuals[i].s0 : residuals[i].s0;
                val += (long long)(1 << i) * sv;
            }
            if (val == S) {
                found = mask;
                break;
            }
        }
        // apply
        for (int i = 0; i < b; ++i) {
            int bit = (found >> i) & 1;
            auto &assign = bit ? residuals[i].cand1 : residuals[i].cand0;
            for (auto &p : assign) leafVal[p.first] = p.second;
        }
        residuals.erase(residuals.begin(), residuals.begin() + b);
    }

    // -------- Finalize x1 for B=0 case --------
    if (bIsZero) {
        // root is a leaf; leaves are known, initial x1 = -x_root.
        // Without flip: final x1 = -x_root.
        // If all leaves have same sign s, x_root = s deterministically.
        int s = leafVal[2];
        bool allSame = true;
        for (int v = 2; v <= N; ++v) {
            if (leafVal[v] != s) { allSame = false; break; }
        }
        if (allSame) {
            finalX1 = -s;
        } else {
            // Flip node 1, then query f(1) = 2*x_root = 2*final_x1.
            doFlip(1);
            long long resp = askQuery(vector<int>{1});
            finalX1 = (int)(resp / 2);
        }
    }

    // -------- Output final values --------
    vector<int> ans(N + 1);
    ans[1] = finalX1;
    for (int v = 2; v <= N; ++v) ans[v] = leafVal[v];

    string out = "!";
    for (int v = 1; v <= N; ++v) {
        out += ' ';
        out += to_string(ans[v]);
    }
    sendLine(out);
    // Could exit gracefully; judge should close.
    return 0;
}
