#include <bits/stdc++.h>
using namespace std;

int n;
vector<int> exactAt;
vector<int> resVal;
vector<int> parityVal;
int currentMod = 1;
int exactCount = 0;
mt19937 rng((uint32_t)chrono::steady_clock::now().time_since_epoch().count());

int ask(const vector<int>& positions) {
    cout << '?' << ' ' << positions.size();
    for (int p : positions) cout << ' ' << (p + 1);
    cout << '\n' << flush;

    int ans;
    if (!(cin >> ans)) exit(0);
    if (ans == -1) exit(0);
    return ans;
}

int crtCombine(int a, int P, int b, int q) {
    int g = std::gcd(P, q);
    int mult = q / g;
    for (int t = 0; t < mult; ++t) {
        int x = a + P * t;
        if (x % q == b % q) {
            long long L = 1LL * P / g * q;
            return int(x % L);
        }
    }
    return a;
}

vector<int> chooseFillers(const vector<int>& poolPos,
                          const vector<int>& poolRes,
                          int q, int target) {
    int M = (int)poolPos.size();
    int need = q - 1;
    if (M < need || need <= 0) return {};

    target %= q;
    if (target < 0) target += q;

    int baseSum = 0;
    for (int i = 0; i < need; ++i) baseSum = (baseSum + poolRes[i]) % q;

    vector<int> result;
    result.reserve(need);

    int delta = (target - baseSum) % q;
    if (delta < 0) delta += q;

    if (delta == 0) {
        for (int i = 0; i < need; ++i) result.push_back(poolPos[i]);
        return result;
    }

    // One replacement.
    vector<int> outsideFirst(q, -1);
    for (int i = need; i < M; ++i) {
        int r = poolRes[i] % q;
        if (outsideFirst[r] == -1) outsideFirst[r] = i;
    }

    for (int i = 0; i < need; ++i) {
        int rRemove = poolRes[i] % q;
        int rAdd = (rRemove + delta) % q;
        int j = outsideFirst[rAdd];
        if (j != -1) {
            for (int k = 0; k < need; ++k) {
                if (k != i) result.push_back(poolPos[k]);
            }
            result.push_back(poolPos[j]);
            return result;
        }
    }

    // Two replacements.
    vector<vector<int>> inByRes(q), outByRes(q);
    for (int i = 0; i < need; ++i) inByRes[poolRes[i] % q].push_back(i);
    for (int i = need; i < M; ++i) outByRes[poolRes[i] % q].push_back(i);

    vector<pair<int,int>> remPair(q, {-1, -1});
    for (int r1 = 0; r1 < q; ++r1) {
        if (inByRes[r1].empty()) continue;
        for (int r2 = r1; r2 < q; ++r2) {
            if (inByRes[r2].empty()) continue;
            if (r1 == r2 && inByRes[r1].size() < 2) continue;
            int s = (r1 + r2) % q;
            if (remPair[s].first == -1) remPair[s] = {r1, r2};
        }
    }

    vector<pair<int,int>> outPair(q, {-1, -1});
    for (int r1 = 0; r1 < q; ++r1) {
        if (outByRes[r1].empty()) continue;
        for (int r2 = r1; r2 < q; ++r2) {
            if (outByRes[r2].empty()) continue;
            if (r1 == r2 && outByRes[r1].size() < 2) continue;
            int s = (r1 + r2) % q;
            if (outPair[s].first == -1) outPair[s] = {r1, r2};
        }
    }

    for (int remSum = 0; remSum < q; ++remSum) {
        if (remPair[remSum].first == -1) continue;
        int outSum = (remSum + delta) % q;
        if (outPair[outSum].first == -1) continue;

        int r1 = remPair[remSum].first;
        int r2 = remPair[remSum].second;
        int skip1, skip2;
        if (r1 == r2) {
            skip1 = inByRes[r1][0];
            skip2 = inByRes[r1][1];
        } else {
            skip1 = inByRes[r1][0];
            skip2 = inByRes[r2][0];
        }

        result.clear();
        for (int i = 0; i < need; ++i) {
            if (i != skip1 && i != skip2) result.push_back(poolPos[i]);
        }

        int a = outPair[outSum].first;
        int b = outPair[outSum].second;
        if (a == b) {
            result.push_back(poolPos[outByRes[a][0]]);
            result.push_back(poolPos[outByRes[a][1]]);
        } else {
            result.push_back(poolPos[outByRes[a][0]]);
            result.push_back(poolPos[outByRes[b][0]]);
        }
        return result;
    }

    // General DP fallback.
    const int C = need + 1;
    size_t totalSize = (size_t)(M + 1) * C * q;
    vector<uint8_t> dp(totalSize, 0);

    auto idx = [C, q](int i, int c, int s) -> size_t {
        return ((size_t)i * C + c) * q + s;
    };

    dp[idx(0, 0, 0)] = 1;
    for (int i = 1; i <= M; ++i) {
        int r = poolRes[i - 1] % q;
        for (int c = 0; c <= need; ++c) {
            for (int s = 0; s < q; ++s) {
                bool ok = dp[idx(i - 1, c, s)];
                if (!ok && c > 0) {
                    int prevS = (s - r) % q;
                    if (prevS < 0) prevS += q;
                    ok = dp[idx(i - 1, c - 1, prevS)];
                }
                if (ok) dp[idx(i, c, s)] = 1;
            }
        }
    }

    if (!dp[idx(M, need, target)]) return {};

    result.clear();
    int i = M, c = need, s = target;
    while (c > 0) {
        if (i > 0 && dp[idx(i - 1, c, s)]) {
            --i;
        } else {
            int r = poolRes[i - 1] % q;
            result.push_back(poolPos[i - 1]);
            s = (s - r) % q;
            if (s < 0) s += q;
            --c;
            --i;
        }
    }
    return result;
}

void assignPair(int j, int p1, int p2) {
    if (j == 1) {
        exactAt[p1] = 1;
        exactAt[p2] = n;
        parityVal[p1] = 1;
        parityVal[p2] = 0;
        return;
    }

    int wantParity = j & 1;
    if (parityVal[p1] == wantParity) {
        exactAt[p1] = j;
        exactAt[p2] = n + 1 - j;
    } else {
        exactAt[p2] = j;
        exactAt[p1] = n + 1 - j;
    }
}

void findPair(int j) {
    vector<char> isAnchor(n, false);
    for (int i = 0; i < n; ++i) {
        if (exactAt[i] != -1) isAnchor[i] = true;
    }

    vector<int> candidates;
    if (j == 1) {
        for (int i = 0; i < n; ++i) {
            if (!isAnchor[i]) candidates.push_back(i);
        }
    } else {
        int P = currentMod;
        int a = j % P;
        int b = (n + 1 - j) % P;
        for (int i = 0; i < n; ++i) {
            if (isAnchor[i]) continue;
            if (resVal[i] == a || resVal[i] == b) candidates.push_back(i);
        }
    }

    shuffle(candidates.begin(), candidates.end(), rng);

    vector<int> found;
    int missing = 2;

    for (int idx = 0; idx < (int)candidates.size(); ++idx) {
        int remaining = (int)candidates.size() - idx;
        if (remaining == missing) {
            for (int k = idx; k < (int)candidates.size(); ++k) {
                found.push_back(candidates[k]);
            }
            missing = 0;
            break;
        }

        int target = candidates[idx];
        vector<int> subset;
        subset.reserve(n - 1);
        for (int p = 0; p < n; ++p) {
            if (!isAnchor[p] && p != target) subset.push_back(p);
        }

        int ans = ask(subset);
        if (ans == 1) {
            found.push_back(target);
            --missing;
            if (missing == 0) break;
        }
    }

    assignPair(j, found[0], found[1]);
    exactCount += 2;
}

bool coverageOK(int q) {
    vector<int> poolPos, poolRes;
    for (int i = 0; i < n; ++i) {
        if (exactAt[i] != -1) {
            poolPos.push_back(i);
            poolRes.push_back(exactAt[i] % q);
        }
    }

    if ((int)poolPos.size() < q - 1) return false;

    vector<char> achievable(q, false);
    for (int r = 0; r < q; ++r) {
        int fillerTarget = (q - r) % q;
        vector<int> fillers = chooseFillers(poolPos, poolRes, q, fillerTarget);
        achievable[r] = !fillers.empty();
    }

    int g = std::gcd(currentMod, q);
    for (int c = 0; c < g; ++c) {
        int missing = 0;
        for (int r = c; r < q; r += g) {
            if (!achievable[r]) ++missing;
        }
        if (missing > 1) return false;
    }
    return true;
}

void determineModulus(int q) {
    int oldP = currentMod;
    int g = std::gcd(oldP, q);

    vector<int> cnt(q, 0);
    for (int v = 1; v <= n; ++v) ++cnt[v % q];

    vector<int> poolPos, poolRes;
    for (int i = 0; i < n; ++i) {
        if (exactAt[i] != -1) {
            int r = exactAt[i] % q;
            --cnt[r];
            poolPos.push_back(i);
            poolRes.push_back(r);
        }
    }

    for (int i = 0; i < n; ++i) {
        if (exactAt[i] != -1) continue;

        int required = resVal[i] % g;
        vector<int> cand;
        for (int r = 0; r < q; ++r) {
            if (r % g == required && cnt[r] > 0) cand.push_back(r);
        }

        if (cand.empty()) exit(0);

        shuffle(cand.begin(), cand.end(), rng);
        stable_sort(cand.begin(), cand.end(),
                    [&](int a, int b) { return cnt[a] > cnt[b]; });

        int chosen = -1;

        while (cand.size() > 1) {
            bool askedSomething = false;

            for (int pos = 0; pos < (int)cand.size(); ++pos) {
                int r = cand[pos];
                int fillerTarget = (q - r) % q;
                vector<int> fillers = chooseFillers(poolPos, poolRes, q, fillerTarget);
                if (fillers.empty()) continue;

                fillers.push_back(i);
                int ans = ask(fillers);
                askedSomething = true;

                if (ans == 1) {
                    chosen = r;
                } else {
                    cand.erase(cand.begin() + pos);
                }
                break;
            }

            if (chosen != -1) break;

            if (!askedSomething) {
                if (cand.size() == 1) break;
                exit(0);
            }
        }

        if (chosen == -1) {
            if (cand.empty()) exit(0);
            chosen = cand[0];
        }

        --cnt[chosen];
        poolPos.push_back(i);
        poolRes.push_back(chosen);

        resVal[i] = crtCombine(resVal[i], oldP, chosen, q);
    }

    currentMod = oldP / g * q;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    if (!cin) return 0;

    if (n == 2) {
        cout << "! 1 2\n" << flush;
        return 0;
    }

    exactAt.assign(n, -1);
    resVal.assign(n, 0);
    parityVal.assign(n, -1);

    // Locate positions of {1, n}.
    findPair(1);

    // Determine the parity partition relative to assigned value 1.
    int posOne = -1;
    for (int i = 0; i < n; ++i) {
        if (exactAt[i] == 1) posOne = i;
    }

    vector<int> remainingParity;
    for (int i = 0; i < n; ++i) {
        if (exactAt[i] == -1) remainingParity.push_back(i);
    }

    int oddCount = 1; // assigned value 1 is odd
    for (int idx = 0; idx + 1 < (int)remainingParity.size(); ++idx) {
        int p = remainingParity[idx];
        int ans = ask({posOne, p});
        if (ans == 1) {
            parityVal[p] = 1;
            ++oddCount;
        } else {
            parityVal[p] = 0;
        }
    }

    if (!remainingParity.empty()) {
        int last = remainingParity.back();
        parityVal[last] = (oddCount < n / 2) ? 1 : 0;
    }

    parityVal[posOne] = 1;
    for (int i = 0; i < n; ++i) {
        if (exactAt[i] == n) parityVal[i] = 0;
    }

    for (int i = 0; i < n; ++i) {
        resVal[i] = parityVal[i];
    }
    currentMod = 2;

    // Locate positions of {2, n-1}.
    if (exactCount < n) findPair(2);

    const vector<int> modulusPlan = {3, 4, 5, 8, 16, 32, 64};

    for (int q : modulusPlan) {
        if (currentMod >= n || exactCount == n) break;

        while (exactCount < n && !coverageOK(q)) {
            int nextJ = exactCount / 2 + 1;
            findPair(nextJ);
        }

        if (exactCount == n) break;
        determineModulus(q);
    }

    vector<int> answer(n);
    for (int i = 0; i < n; ++i) {
        if (exactAt[i] != -1) {
            answer[i] = exactAt[i];
        } else {
            int v = resVal[i];
            if (v == 0) v = currentMod;
            answer[i] = v;
        }
    }

    if (answer[0] > n / 2) {
        for (int i = 0; i < n; ++i) {
            answer[i] = n + 1 - answer[i];
        }
    }

    cout << '!';
    for (int i = 0; i < n; ++i) cout << ' ' << answer[i];
    cout << '\n' << flush;

    return 0;
}
