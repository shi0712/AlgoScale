#include <bits/stdc++.h>
using namespace std;

static int n;
static int P; // largest power of two <= n

static int ask(const vector<int>& pos) { // 0-based positions
    cout << '?';
    cout << ' ' << pos.size();
    for (int x : pos) cout << ' ' << (x + 1);
    cout << '\n';
    cout.flush();
    int ans;
    if (!(cin >> ans)) exit(0);
    if (ans == -1) exit(0);
    return ans;
}

static void finish(const vector<int>& p) {
    cout << '!';
    for (int i = 0; i < n; ++i) cout << ' ' << p[i];
    cout << '\n';
    cout.flush();
    exit(0);
}

// ---------- exhaustive solver for n <= 8 ----------
static void solveSmall() {
    vector<array<unsigned char, 8>> cand;
    array<unsigned char, 8> p{};
    for (int i = 0; i < n; ++i) p[i] = (unsigned char)(i + 1);
    do {
        if ((int)p[0] <= n / 2) cand.push_back(p);
    } while (next_permutation(p.begin(), p.begin() + n));

    mt19937 rng(712367821u + n);

    while (cand.size() > 1) {
        vector<int> bestPos;
        int bestMax = (int)cand.size() + 1;

        auto evaluate = [&](const vector<int>& pos, int &cnt1) {
            int k = (int)pos.size();
            cnt1 = 0;
            for (auto &q : cand) {
                int s = 0;
                for (int idx : pos) s += q[idx];
                if (s % k == 0) cnt1++;
            }
        };

        // random probes
        for (int it = 0; it < 300; ++it) {
            int k;
            int mode = rng() % 4;
            if (mode == 0) k = 2;
            else if (mode == 1) k = min(n, 3);
            else if (mode == 2) k = min(n, 4);
            else k = 2 + (int)(rng() % max(1, n - 1));
            if (k < 2) k = 2;
            if (k > n) k = n;
            vector<int> arr(n);
            iota(arr.begin(), arr.end(), 0);
            for (int i = 0; i < k; ++i) {
                int j = i + (int)(rng() % (n - i));
                swap(arr[i], arr[j]);
            }
            vector<int> pos(arr.begin(), arr.begin() + k);
            sort(pos.begin(), pos.end());
            int cnt1;
            evaluate(pos, cnt1);
            int mx = max(cnt1, (int)cand.size() - cnt1);
            if (mx < bestMax) {
                bestMax = mx;
                bestPos = pos;
                if (mx * 2 <= (int)cand.size()) break;
            }
        }

        if (bestMax >= (int)cand.size()) {
            // exhaustive over all subsets size >= 2
            int totalMasks = 1 << n;
            for (int mask = 0; mask < totalMasks; ++mask) {
                int k = __builtin_popcount((unsigned)mask);
                if (k < 2) continue;
                vector<int> pos;
                for (int i = 0; i < n; ++i) if (mask >> i & 1) pos.push_back(i);
                int cnt1;
                evaluate(pos, cnt1);
                int mx = max(cnt1, (int)cand.size() - cnt1);
                if (mx < bestMax) {
                    bestMax = mx;
                    bestPos = pos;
                    if (mx == 0) break;
                }
            }
        }

        int ans = ask(bestPos);
        vector<array<unsigned char, 8>> nc;
        nc.reserve(cand.size());
        int k = (int)bestPos.size();
        for (auto &q : cand) {
            int s = 0;
            for (int idx : bestPos) s += q[idx];
            int r = (s % k == 0) ? 1 : 0;
            if (r == ans) nc.push_back(q);
        }
        cand.swap(nc);
    }

    vector<int> res(n);
    for (int i = 0; i < n; ++i) res[i] = cand[0][i];
    finish(res);
}

// ---------- one power-of-two level ----------
// Known residues mod t in r[].  Queries of size 2t recover residues mod 2t.
static void runLevel(int t, vector<int>& r) {
    int k = 2 * t;
    int targetRank = (t == 1 ? n - 1 : n - 2);

    int W = (n + 63) / 64;
    vector<array<unsigned long long, 13>> basis(n);
    vector<unsigned char> has(n, 0);
    vector<unsigned char> basisRhs(n, 0);
    for (int i = 0; i < n; ++i) basis[i].fill(0);

    int totalr = 0;
    for (int i = 0; i < n; ++i) totalr = (totalr + r[i]) % t;

    int rank = 0;
    mt19937_64 rng(0x9e3779b97f4a7c15ULL ^ (unsigned long long)(t * 1000003 + n));
    vector<int> arr(n);
    vector<int> chosen;
    chosen.reserve(max(k, n - k));
    vector<unsigned char> mark(n, 0);

    int m = min(k, n - k);
    bool useComp = (n - k < k);

    long long attempts = 0;
    const long long ATT_LIMIT = 8000000LL;

    while (rank < targetRank) {
        ++attempts;
        if (attempts > ATT_LIMIT) {
            // Should never happen for valid n; bail out as fallback.
            break;
        }

        iota(arr.begin(), arr.end(), 0);
        int sum = 0;
        for (int i = 0; i < m; ++i) {
            int j = i + (int)(rng() % (unsigned)(n - i));
            swap(arr[i], arr[j]);
            sum += r[arr[i]];
        }

        if (useComp) {
            if ((totalr - (sum % t) + t) % t != 0) continue;
        } else {
            if (sum % t != 0) continue;
        }

        // Build indicator vector
        array<unsigned long long, 13> v{};
        for (int w = 0; w < 13; ++w) v[w] = 0;

        if (!useComp) {
            chosen.resize(k);
            for (int i = 0; i < k; ++i) {
                int idx = arr[i];
                chosen[i] = idx;
                v[idx >> 6] ^= 1ULL << (idx & 63);
            }
        } else {
            for (int i = 0; i < m; ++i) mark[arr[i]] = 1;
            chosen.clear();
            for (int i = 0; i < n; ++i) {
                if (!mark[i]) {
                    chosen.push_back(i);
                    v[i >> 6] ^= 1ULL << (i & 63);
                } else {
                    mark[i] = 0;
                }
            }
            // if marked wasn't reset? handled above; ensure all zero:
            // (all marked indices were visited)
        }

        // Reduce and test independence.
        unsigned char elimRhs = 0;
        int pivot = -1;
        bool independent = false;
        for (int b = 0; b < n; ++b) {
            if ((v[b >> 6] >> (b & 63)) & 1ULL) {
                if (has[b]) {
                    for (int w = 0; w < W; ++w) v[w] ^= basis[b][w];
                    elimRhs ^= basisRhs[b];
                } else {
                    pivot = b;
                    independent = true;
                    break;
                }
            }
        }
        if (!independent) continue;

        // Send the query and obtain RHS.
        int ans = ask(chosen);
        int Qpar = (sum / t) & 1;
        unsigned char origRhs = (unsigned char)(Qpar ^ (1 - ans));
        // Note: for complement case, sum is sum over chosen T, not S.
        // We need sum over S = total_sum_r - sum_T (as integer, not mod).
        if (useComp) {
            // sum over S may be large but fits int
            int sumAll = 0;
            for (int i = 0; i < n; ++i) sumAll += r[i];
            int sumS = sumAll - sum; // sum_T = sum (sampled)
            Qpar = (sumS / t) & 1;
            origRhs = (unsigned char)(Qpar ^ (1 - ans));
        }

        has[pivot] = 1;
        basis[pivot] = v;
        basisRhs[pivot] = (unsigned char)(origRhs ^ elimRhs);
        ++rank;
    }

    // Solve for c
    vector<int> c(n, 0);
    for (int b = n - 1; b >= 0; --b) {
        if (!has[b]) { c[b] = 0; continue; }
        int val = basisRhs[b];
        // basis[b] has bits > b; c currently known for > b
        for (int j = b + 1; j < n; ++j) {
            if (c[j] && ((basis[b][j >> 6] >> (j & 63)) & 1ULL)) val ^= 1;
        }
        c[b] = val;
    }

    int mod = 2 * t;
    for (int i = 0; i < n; ++i) {
        r[i] = (r[i] + t * c[i]) % mod;
    }
}

static vector<pair<int,int>> affineCandidates(int Q, const vector<int>& r) {
    // target histogram of values 1..n mod Q
    vector<int> target(Q, 0);
    for (int v = 1; v <= n; ++v) target[v % Q]++;

    vector<int> hist(Q, 0);
    for (int i = 0; i < n; ++i) hist[r[i]]++;

    vector<pair<int,int>> cand;
    int mask = Q - 1; // Q is a power of two
    vector<int> cnt(Q);
    for (int a = 1; a < Q; a += 2) {
        for (int b = 0; b < Q; ++b) {
            fill(cnt.begin(), cnt.end(), 0);
            for (int x = 0; x < Q; ++x) {
                if (hist[x]) cnt[(a * x + b) & mask] = hist[x];
            }
            if (cnt == target) cand.push_back({a, b});
        }
    }
    return cand;
}

// ---------- power of two n >= 16 ----------
static void solvePower2() {
    int Q = n / 2;
    vector<int> r(n, 0);
    for (int t = 1; t < Q; t *= 2) runLevel(t, r);

    // Group positions by equal r value; should be Q pairs.
    vector<vector<int>> groups(Q);
    for (int i = 0; i < n; ++i) groups[r[i]].push_back(i);

    // all affine candidates
    vector<pair<int,int>> cand;
    for (int a = 1; a < Q; a += 2)
        for (int b = 0; b < Q; ++b)
            cand.push_back({a, b});

    auto lowOf = [&](int a, int b, int grp) -> int {
        int res = (a * grp + b) & (Q - 1);
        return res == 0 ? Q : res;
    };
    auto isComplementPair = [&](pair<int,int> c1, pair<int,int> c2) -> bool {
        // Compare resulting permutations: need equivalent check via all groups
        // complement condition on values.
        for (int g = 0; g < Q; ++g) {
            int l1 = lowOf(c1.first, c1.second, g);
            int l2 = lowOf(c2.first, c2.second, g);
            if (l2 != n + 1 - (l1 + Q)) return false;
        }
        return true;
    };

    mt19937 rng(98172361u + n);
    while (true) {
        if (cand.size() == 2 && isComplementPair(cand[0], cand[1])) break;
        if (cand.size() == 1) break;

        vector<int> bestPairs;
        int bestMax = (int)cand.size() + 1;
        int C = (int)cand.size();

        // Try several random whole-pair queries.
        int tries = 60;
        for (int it = 0; it < tries; ++it) {
            int jmode = it % 5;
            int j;
            if (jmode == 0) j = 3;
            else if (jmode == 1) j = 5;
            else if (jmode == 2) j = 7;
            else if (jmode == 3) j = 4;
            else j = 6;
            if (j > Q) j = Q;
            if (j < 1) j = 1;
            int kq = 2 * j;
            if (kq > n) continue;

            // sample j groups
            vector<int> arr(Q);
            iota(arr.begin(), arr.end(), 0);
            for (int i = 0; i < j; ++i) {
                int t2 = i + (int)(rng() % (Q - i));
                swap(arr[i], arr[t2]);
            }
            vector<int> gs(arr.begin(), arr.begin() + j);
            sort(gs.begin(), gs.end());

            int cnt1 = 0;
            for (auto &pr : cand) {
                int a = pr.first, b = pr.second;
                int sum = 0;
                for (int g : gs) {
                    int low = lowOf(a, b, g);
                    sum += 2 * low + Q;
                }
                if (sum % kq == 0) cnt1++;
            }
            int mx = max(cnt1, C - cnt1);
            if (mx < bestMax) {
                bestMax = mx;
                bestPairs = gs;
            }
        }

        if (bestMax >= C) {
            // exhaustive/random search with more sizes
            for (int j = 1; j <= Q && bestMax >= C; ++j) {
                if (j > 12 && j < Q) continue;
                int kq = 2 * j;
                for (int it = 0; it < 200; ++it) {
                    vector<int> arr(Q);
                    iota(arr.begin(), arr.end(), 0);
                    for (int i = 0; i < j; ++i) {
                        int t2 = i + (int)(rng() % (Q - i));
                        swap(arr[i], arr[t2]);
                    }
                    vector<int> gs(arr.begin(), arr.begin() + j);
                    sort(gs.begin(), gs.end());
                    int cnt1 = 0;
                    for (auto &pr : cand) {
                        int a = pr.first, b = pr.second;
                        int sum = 0;
                        for (int g : gs) sum += 2 * lowOf(a, b, g) + Q;
                        if (sum % kq == 0) cnt1++;
                    }
                    int mx = max(cnt1, C - cnt1);
                    if (mx < bestMax) {
                        bestMax = mx;
                        bestPairs = gs;
                        if (mx * 2 <= C) break;
                    }
                }
            }
        }

        if (bestMax >= C) {
            // As a last resort, break; but this should not happen.
            break;
        }

        // Build actual query positions: both positions of each chosen group.
        vector<int> pos;
        pos.reserve(2 * bestPairs.size());
        for (int g : bestPairs) {
            pos.push_back(groups[g][0]);
            pos.push_back(groups[g][1]);
        }
        int ans = ask(pos);
        int kq = (int)pos.size();
        vector<pair<int,int>> nc;
        nc.reserve(cand.size());
        for (auto &pr : cand) {
            int a = pr.first, b = pr.second;
            int sum = 0;
            for (int g : bestPairs) sum += 2 * lowOf(a, b, g) + Q;
            int pred = (sum % kq == 0) ? 1 : 0;
            if (pred == ans) nc.push_back(pr);
        }
        cand.swap(nc);
    }

    // Choose first affine candidate as orientation A.
    int a = cand[0].first, b = cand[0].second;

    // For each group, low value under candidate A.
    vector<int> lowVal(Q);
    for (int g = 0; g < Q; ++g) lowVal[g] = lowOf(a, b, g);

    // pair sums mod 3
    vector<int> pairSumMod3(Q);
    for (int g = 0; g < Q; ++g) pairSumMod3[g] = (2 * lowVal[g] + Q) % 3;

    vector<int> result(n, 0);
    vector<unsigned char> resolved(Q, 0);

    // Resolve each group with one query using another group as fixed-sum helper.
    for (int p = 0; p < Q; ++p) {
        int low = lowVal[p];
        int high = low + Q;
        // Find helper group q != p such that target T=-pairSum(q) mod3
        // equals low mod3 or high mod3.
        int q = -1;
        int targetMode = 0; // 0: match low, 1: match high
        for (int candq = 0; candq < Q; ++candq) {
            if (candq == p) continue;
            int T = (3 - pairSumMod3[candq]) % 3;
            if (T == low % 3) { q = candq; targetMode = 0; break; }
            if (T == high % 3) { q = candq; targetMode = 1; break; }
        }
        // Should always find one.
        if (q == -1) {
            // fallback: pick any other group; may not resolve, but try
            q = (p + 1) % Q;
            targetMode = 0;
        }
        int posi = groups[p][0];
        vector<int> query = { posi, groups[q][0], groups[q][1] };
        int ans = ask(query);
        bool posiIsLow;
        if (targetMode == 0) posiIsLow = (ans == 1);
        else posiIsLow = (ans == 0);
        if (posiIsLow) {
            result[posi] = low;
            result[groups[p][1]] = high;
        } else {
            result[posi] = high;
            result[groups[p][1]] = low;
        }
        resolved[p] = 1;
    }

    // Orient canonically
    bool canon = result[0] <= n / 2;
    if (!canon) for (int i = 0; i < n; ++i) result[i] = n + 1 - result[i];
    finish(result);
}

// ---------- general non-power-of-two, n >= 10 (and n != P+2 handled separately) ----------
static void solveGeneral(int Q) {
    vector<int> r(n, 0);
    for (int t = 1; t < Q; t *= 2) runLevel(t, r);

    auto cands = affineCandidates(Q, r);
    // Should be exactly 2 (actual and complement).
    int a = cands[0].first, b = cands[0].second;

    vector<int> resLabel(n);
    for (int i = 0; i < n; ++i) resLabel[i] = (a * r[i] + b) & (Q - 1);

    // target counts of values 1..n mod Q
    vector<int> cntTarget(Q, 0);
    for (int v = 1; v <= n; ++v) cntTarget[v % Q]++;

    int d = n - Q; // number of double residues: r = 1..d
    // singleton positions: residue label with count 1 (values > d except 0? and 0)
    vector<int> knownPos;
    vector<int> knownVal;
    vector<vector<int>> pairPos(d + 1); // residues 1..d

    for (int i = 0; i < n; ++i) {
        int rl = resLabel[i];
        if (rl >= 1 && rl <= d) {
            pairPos[rl].push_back(i);
        } else {
            // single occurrence
            int val = (rl == 0 ? Q : rl);
            knownPos.push_back(i);
            knownVal.push_back(val);
        }
    }

    // Helper: classes of known values mod 3
    // We'll use simple scan/search on known arrays.
    vector<int> result(n, -1);

    auto addKnown = [&](int pos, int val) {
        knownPos.push_back(pos);
        knownVal.push_back(val);
    };

    // If only two known values, bootstrap to get all three residue classes.
    {
        bool haveClass[3] = {false, false, false};
        for (int v : knownVal) haveClass[v % 3] = true;
        int numClasses = haveClass[0] + haveClass[1] + haveClass[2];
        vector<unsigned char> pairDone(d + 1, 0);

        if (numClasses < 3) {
            // Find singleton helper pair
            int h1 = knownPos[0], h2 = knownPos[1];
            int H = (knownVal[0] + knownVal[1]) % 3;
            int T = (3 - H) % 3;
            // find missing class
            int missing = -1;
            for (int c = 0; c < 3; ++c) if (!haveClass[c]) missing = c;
            // find pair r whose candidate residue set is {T, missing}
            int chosenR = -1;
            for (int rr = 1; rr <= d; ++rr) {
                int r1 = rr % 3;
                int r2 = (rr + Q) % 3;
                if ((r1 == T && r2 == missing) || (r2 == T && r1 == missing)) {
                    chosenR = rr;
                    break;
                }
            }
            if (chosenR == -1) chosenR = 1; // shouldn't happen
            int posi = pairPos[chosenR][0];
            int ans = ask({posi, h1, h2});
            int low = chosenR, high = chosenR + Q;
            int lowRes = low % 3, highRes = high % 3;
            bool posiIsValueResT;
            // answer 1 iff value mod3 == T
            int assigned = -1;
            if (lowRes == T) {
                assigned = (ans == 1 ? low : high);
            } else if (highRes == T) {
                assigned = (ans == 1 ? high : low);
            } else {
                assigned = (ans == 1 ? low : high);
            }
            int other = (assigned == low ? high : low);
            result[posi] = assigned;
            result[pairPos[chosenR][1]] = other;
            addKnown(posi, assigned);
            addKnown(pairPos[chosenR][1], other);
            pairDone[chosenR] = 1;
        }

        // Helper to find two known positions with sum of values mod3 == S
        auto findHelpers = [&](int S, int &h1, int &h2) -> bool {
            // build first occurrence per class
            int firstPos[3] = {-1, -1, -1};
            int firstVal[3] = {0, 0, 0};
            for (size_t i = 0; i < knownPos.size(); ++i) {
                int c = knownVal[i] % 3;
                if (firstPos[c] == -1) { firstPos[c] = knownPos[i]; firstVal[c] = knownVal[i]; }
            }
            for (int c1 = 0; c1 < 3; ++c1) {
                for (int c2 = c1; c2 < 3; ++c2) {
                    if ((c1 + c2) % 3 != S) continue;
                    if (c1 != c2) {
                        if (firstPos[c1] != -1 && firstPos[c2] != -1) {
                            h1 = firstPos[c1]; h2 = firstPos[c2]; return true;
                        }
                    } else {
                        // need two distinct positions of same class
                        int p1 = -1, p2 = -1;
                        for (size_t i = 0; i < knownPos.size(); ++i) {
                            if (knownVal[i] % 3 == c1) {
                                if (p1 == -1) p1 = knownPos[i];
                                else { p2 = knownPos[i]; break; }
                            }
                        }
                        if (p1 != -1 && p2 != -1) { h1 = p1; h2 = p2; return true; }
                    }
                }
            }
            return false;
        };

        // Resolve remaining pairs
        for (int rr = 1; rr <= d; ++rr) {
            if (pairDone[rr]) continue;
            int low = rr, high = rr + Q;
            // We will test value residue T = low % 3
            int T = low % 3;
            int S = (3 - T) % 3;
            int h1 = -1, h2 = -1;
            bool ok = findHelpers(S, h1, h2);
            if (!ok) {
                // try other candidate
                T = high % 3;
                S = (3 - T) % 3;
                ok = findHelpers(S, h1, h2);
            }
            // find target position not equal h1/h2 (unresolved pair positions not known, so fine)
            int posi = pairPos[rr][0];
            int ans = ask({posi, h1, h2});
            int assigned;
            if (low % 3 == T) assigned = (ans == 1 ? low : high);
            else assigned = (ans == 1 ? high : low);
            int other = (assigned == low ? high : low);
            result[posi] = assigned;
            result[pairPos[rr][1]] = other;
            addKnown(posi, assigned);
            addKnown(pairPos[rr][1], other);
        }
    }

    // Fill singleton positions from known (they were in result unset)
    for (int i = 0; i < n; ++i) {
        if (result[i] == -1) {
            int rl = resLabel[i];
            int val = (rl == 0 ? Q : rl);
            result[i] = val;
        }
    }

    bool canon = result[0] <= n / 2;
    if (!canon) for (int i = 0; i < n; ++i) result[i] = n + 1 - result[i];
    finish(result);
}

// ---------- n = P + 2, n >= 10 ----------
static void solvePPlus2() {
    int Q = P / 2; // modulus after levels
    vector<int> r(n, 0);
    for (int t = 1; t < Q; t *= 2) runLevel(t, r);

    auto cands = affineCandidates(Q, r);
    int a = cands[0].first, b = cands[0].second;

    vector<vector<int>> groups(Q);
    for (int i = 0; i < n; ++i) {
        int rl = (a * r[i] + b) & (Q - 1);
        groups[rl].push_back(i);
    }

    vector<int> result(n, -1);

    // Determine target values per residue class mod Q for values 1..n = 2Q+2
    auto valuesFor = [&](int rl) -> vector<int> {
        if (rl == 0) return { Q, 2 * Q };
        if (rl == 1) return { 1, Q + 1, 2 * Q + 1 };
        if (rl == 2) return { 2, Q + 2, 2 * Q + 2 };
        return { rl, Q + rl };
    };

    vector<int> pairSumMod3(Q, -1);
    vector<unsigned char> isDouble(Q, 0);
    vector<int> doubleList;
    for (int rl = 0; rl < Q; ++rl) {
        auto vals = valuesFor(rl);
        if (vals.size() == 2) {
            isDouble[rl] = 1;
            doubleList.push_back(rl);
            pairSumMod3[rl] = (vals[0] + vals[1]) % 3;
        }
    }

    // Resolve double groups using another double group's fixed sum.
    for (int rl : doubleList) {
        auto vals = valuesFor(rl);
        int p0 = groups[rl][0], p1 = groups[rl][1];
        int chosenTargetRes = -1;
        int qgrp = -1;
        for (int q : doubleList) {
            if (q == rl) continue;
            int T = (3 - pairSumMod3[q]) % 3;
            if (T == vals[0] % 3) { chosenTargetRes = T; qgrp = q; break; }
            if (T == vals[1] % 3) { chosenTargetRes = T; qgrp = q; break; }
        }
        if (qgrp == -1) {
            // fallback (should not happen for Q >= 4)
            qgrp = (rl == doubleList[0] ? doubleList[1] : doubleList[0]);
            chosenTargetRes = (3 - pairSumMod3[qgrp]) % 3;
        }
        int ans = ask({ p0, groups[qgrp][0], groups[qgrp][1] });
        int assigned = -1;
        if (vals[0] % 3 == chosenTargetRes) assigned = (ans == 1 ? vals[0] : vals[1]);
        else if (vals[1] % 3 == chosenTargetRes) assigned = (ans == 1 ? vals[1] : vals[0]);
        else assigned = (ans == 1 ? vals[0] : vals[1]);
        int other = (assigned == vals[0] ? vals[1] : vals[0]);
        result[p0] = assigned;
        result[p1] = other;
    }

    // Pool of known exact positions from resolved double groups
    vector<int> poolPos, poolVal;
    for (int rl : doubleList) {
        for (int pos : groups[rl]) {
            poolPos.push_back(pos);
            poolVal.push_back(result[pos]);
        }
    }

    auto findPoolHelpers = [&](int S, int &h1, int &h2) -> bool {
        // need sum mod3 == S among two distinct pool positions
        int W3 = poolPos.size();
        // first collect up to 2 per class
        vector<int> poss[3];
        for (int i = 0; i < W3; ++i) {
            int c = poolVal[i] % 3;
            if ((int)poss[c].size() < 2) poss[c].push_back(poolPos[i]);
        }
        for (int c1 = 0; c1 < 3; ++c1) {
            for (int c2 = c1; c2 < 3; ++c2) {
                if ((c1 + c2) % 3 != S) continue;
                if (c1 != c2) {
                    if (!poss[c1].empty() && !poss[c2].empty()) {
                        h1 = poss[c1][0]; h2 = poss[c2][0]; return true;
                    }
                } else {
                    if (poss[c1].size() >= 2) {
                        h1 = poss[c1][0]; h2 = poss[c1][1]; return true;
                    }
                }
            }
        }
        return false;
    };

    // Resolve triple groups (residue 1 and 2)
    for (int rl : {1, 2}) {
        auto vals = valuesFor(rl); // three distinct mod3 classes
        int pos[3] = { groups[rl][0], groups[rl][1], groups[rl][2] };
        vector<int> remaining = vals;
        // Determine value of pos[0]
        int v0 = -1;
        for (int idx = 0; idx < 3; ++idx) {
            if (idx == 2) { v0 = vals[idx]; break; }
            int T = vals[idx] % 3;
            int S = (3 - T) % 3;
            int h1, h2;
            if (!findPoolHelpers(S, h1, h2)) {
                // Should not happen.
                v0 = vals[idx];
                break;
            }
            int ans = ask({ pos[0], h1, h2 });
            if (ans == 1) { v0 = vals[idx]; break; }
        }
        remaining.clear();
        for (int x : vals) if (x != v0) remaining.push_back(x);
        result[pos[0]] = v0;
        // remaining two values for pos[1], pos[2]
        int v1 = remaining[0], v2 = remaining[1];
        // query pos[1] to test v1
        int T = v1 % 3;
        int S = (3 - T) % 3;
        int h1, h2;
        if (!findPoolHelpers(S, h1, h2)) {
            // fallback test v2
            T = v2 % 3;
            S = (3 - T) % 3;
            findPoolHelpers(S, h1, h2);
            int ans = ask({ pos[1], h1, h2 });
            if (ans == 1) { result[pos[1]] = v2; result[pos[2]] = v1; }
            else { result[pos[1]] = v1; result[pos[2]] = v2; }
        } else {
            int ans = ask({ pos[1], h1, h2 });
            if (ans == 1) { result[pos[1]] = v1; result[pos[2]] = v2; }
            else { result[pos[1]] = v2; result[pos[2]] = v1; }
        }
    }

    bool canon = result[0] <= n / 2;
    if (!canon) for (int i = 0; i < n; ++i) result[i] = n + 1 - result[i];
    finish(result);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    P = 1;
    while (P * 2 <= n) P *= 2;

    if (n <= 8) {
        solveSmall();
    } else if (P == n) {
        solvePower2();
    } else if (n == P + 2) {
        solvePPlus2();
    } else {
        // general case: Q = P
        solveGeneral(P);
    }
    return 0;
}
