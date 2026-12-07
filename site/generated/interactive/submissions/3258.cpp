#include <bits/stdc++.h>
using namespace std;

int n, m;
vector<int> primes, rankPrime, piCount;
vector<int> spfRank, Lval, expCost, secondRank;
vector<int> cntRank, sumExp, Mrank, Emax;
vector<long long> prefCnt, prefWeighted, prefExp, suff;
vector<vector<int>> valsByRank;

int readResponse() {
    int v;
    if (!(cin >> v)) exit(0);
    if (v == -1) exit(0);
    return v;
}

vector<pair<int,int>> buildDP(int cap) {
    cap = min(cap, m);
    vector<int> off(m + 1, 0);
    int total = 0;
    for (int e = 1; e <= m; ++e) {
        off[e] = total;
        total += min(cap, e);
    }
    vector<int> band(total, 0);

    for (int r = 1; r <= m; ++r) {
        const auto &v = valsByRank[r];
        int sz = (int)v.size();
        vector<long long> suf(sz + 1, 0);
        for (int i = sz - 1; i >= 0; --i) suf[i] = suf[i + 1] + v[i];
        int idx = 0;
        int last = min(m, r + cap - 1);
        for (int e = r; e <= last; ++e) {
            while (idx < sz && v[idx] <= e) ++idx;
            long long excess = suf[idx] - 1LL * (sz - idx) * e;
            int h = (int)(1LL * e * sz + excess);
            band[off[e] + (e - r)] = h;
        }
    }

    const long long INF = (1LL << 60);
    vector<long long> dp(m + 1, INF);
    vector<int> parent(m + 1, -1);
    dp[0] = 0;

    for (int e = 1; e <= m; ++e) {
        long long acc = 0;
        long long best = INF;
        int bestL = -1;
        int low = max(1, e - cap + 1);
        for (int l = e; l >= low; --l) {
            acc += band[off[e] + (e - l)];
            long long groupCount = prefCnt[e] - prefCnt[l - 1];
            long long posExp =
                prefWeighted[e] - prefWeighted[l - 1]
                - 1LL * (l - 1) * groupCount
                + prefExp[e] - prefExp[l - 1];
            long long cand = dp[l - 1] + acc + posExp + suff[l - 1];
            if (cand < best) {
                best = cand;
                bestL = l;
            }
        }
        dp[e] = best;
        parent[e] = bestL - 1;
    }

    vector<pair<int,int>> groups;
    for (int e = m; e > 0; ) {
        int l = parent[e] + 1;
        groups.push_back({l, e});
        e = l - 1;
    }
    reverse(groups.begin(), groups.end());
    return groups;
}

struct Candidate {
    vector<pair<int,int>> groups;
    vector<char> individual;
    long long sum = 0;
    int mx = 0;
};

Candidate evaluateSchedule(const vector<pair<int,int>>& groups, bool optimizeSum) {
    int k = (int)groups.size();
    vector<char> individual(k, 0);
    vector<int> endFor(m + 1, 0), gidFor(m + 1, 0);

    for (int j = 0; j < k; ++j) {
        auto [l, r] = groups[j];
        for (int x = l; x <= r; ++x) {
            endFor[x] = r;
            gidFor[x] = j;
        }
    }

    if (optimizeSum) {
        vector<int> anomalyCount(k, 0);
        for (int x = 2; x <= n; ++x) {
            int r = spfRank[x];
            if (secondRank[x] <= endFor[r]) {
                ++anomalyCount[gidFor[r]];
            }
        }
        for (int j = 0; j < k; ++j) {
            auto [l, r] = groups[j];
            int g = r - l + 1;
            long long countA = prefCnt[r] - prefCnt[l - 1];
            long long countB = suff[r];
            long long countANo = countA - anomalyCount[j];
            long long diff = 1LL * (g - 1) * countB - countANo;
            if (diff < 0) individual[j] = 1;
        }
    }

    for (int j = 0; j < k; ++j) {
        auto [l, r] = groups[j];
        if (l == r) individual[j] = 1;
    }

    vector<int> posFor(m + 1, 0), prefDet(m + 1, 0);
    vector<long long> prefNeg(k + 1, 0);
    for (int j = 0; j < k; ++j) {
        auto [l, r] = groups[j];
        int negCost = individual[j] ? (r - l + 1) : 1;
        prefNeg[j + 1] = prefNeg[j] + negCost;
    }
    for (int j = 0; j < k; ++j) {
        auto [l, r] = groups[j];
        for (int x = l; x <= r; ++x) {
            posFor[x] = x - l + 1;
            prefDet[x] = (int)prefNeg[j];
        }
    }

    Candidate res;
    res.groups = groups;
    res.individual = individual;

    int cost1 = m + (int)prefNeg[k];
    res.sum = cost1;
    res.mx = cost1;

    for (int x = 2; x <= n; ++x) {
        int r = spfRank[x];
        int j = gidFor[r];
        int det = prefDet[r];
        if (individual[j]) {
            det += posFor[r];
        } else {
            det += posFor[r];
            if (secondRank[x] > endFor[r]) ++det;
        }
        int cost = max(endFor[r], Lval[x]) + det + expCost[x];
        res.sum += cost;
        res.mx = max(res.mx, cost);
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    if (n == 1) {
        cout << "C 1\n" << flush;
        return 0;
    }

    vector<int> spf(n + 1, 0);
    for (int i = 2; i <= n; ++i) {
        if (spf[i] == 0) {
            spf[i] = i;
            primes.push_back(i);
        }
        for (int p : primes) {
            if (p > spf[i] || 1LL * i * p > n) break;
            spf[i * p] = p;
        }
    }

    m = (int)primes.size();
    rankPrime.assign(n + 1, 0);
    for (int i = 1; i <= m; ++i) rankPrime[primes[i - 1]] = i;

    piCount.assign(n + 1, 0);
    for (int v = 1; v <= n; ++v) {
        piCount[v] = piCount[v - 1] + (rankPrime[v] > 0);
    }

    vector<vector<int>> exponentQueryCost(m + 1);
    for (int i = 1; i <= m; ++i) {
        int p = primes[i - 1];
        int E = 0;
        long long pw = 1;
        while (pw * p <= n) {
            pw *= p;
            ++E;
        }
        exponentQueryCost[i].assign(E + 1, 0);
        for (int e = 1; e <= E; ++e) {
            int lo = 1, hi = E, queries = 0;
            while (lo < hi) {
                int mid = (lo + hi + 1) / 2;
                ++queries;
                if (mid <= e) lo = mid;
                else hi = mid - 1;
            }
            exponentQueryCost[i][e] = queries;
        }
    }

    spfRank.assign(n + 1, 0);
    Lval.assign(n + 1, 0);
    expCost.assign(n + 1, 0);
    secondRank.assign(n + 1, m + 1);
    cntRank.assign(m + 1, 0);
    sumExp.assign(m + 1, 0);
    Mrank.assign(m + 1, 0);
    Emax.assign(m + 1, 0);
    valsByRank.resize(m + 1);

    for (int x = 2; x <= n; ++x) {
        int y = x;
        int first = 0, second = m + 1, maxRank = 0, ec = 0;
        while (y > 1) {
            int p = spf[y];
            int e = 0;
            while (y % p == 0) {
                y /= p;
                ++e;
            }
            int r = rankPrime[p];
            if (first == 0) first = r;
            else if (second == m + 1) second = r;
            maxRank = max(maxRank, r);
            ec += exponentQueryCost[r][e];
        }
        spfRank[x] = first;
        secondRank[x] = second;
        Lval[x] = max(maxRank, piCount[n / x]);
        expCost[x] = ec;

        ++cntRank[first];
        sumExp[first] += ec;
        Mrank[first] = max(Mrank[first], Lval[x] + ec);
        Emax[first] = max(Emax[first], ec);
        valsByRank[first].push_back(Lval[x]);
    }

    for (int r = 1; r <= m; ++r) {
        sort(valsByRank[r].begin(), valsByRank[r].end());
    }

    prefCnt.assign(m + 1, 0);
    prefWeighted.assign(m + 1, 0);
    prefExp.assign(m + 1, 0);
    for (int r = 1; r <= m; ++r) {
        prefCnt[r] = prefCnt[r - 1] + cntRank[r];
        prefWeighted[r] = prefWeighted[r - 1] + 1LL * cntRank[r] * (r + 1);
        prefExp[r] = prefExp[r - 1] + sumExp[r];
    }

    suff.assign(m + 2, 0);
    long long running = 1;
    for (int e = m; e >= 1; --e) {
        suff[e] = running;
        running += cntRank[e];
    }

    auto feasible = [&](int C, int cap, vector<pair<int,int>>* out) -> bool {
        int l = 1, groupIndex = 1;
        while (l <= m) {
            int limit = min(m, l + cap - 1);
            long long threshold = 1LL * l + C - groupIndex - 1;
            int rmax = limit;
            for (int r = l; r <= limit; ++r) {
                if (1LL * r + Mrank[r] > threshold) {
                    rmax = r - 1;
                    break;
                }
            }
            if (rmax < l) return false;

            long long bound = 1LL * C - groupIndex + l - 1;
            int maxRE = INT_MIN;
            int chosen = -1;
            for (int e = l; e <= rmax; ++e) {
                maxRE = max(maxRE, e + Emax[e]);
                if (1LL * e + maxRE <= bound) chosen = e;
                else break;
            }
            if (chosen < l) return false;
            if (out) out->push_back({l, chosen});
            l = chosen + 1;
            ++groupIndex;
        }
        return groupIndex - 1 <= C - m;
    };

    vector<int> caps = {1, 2, 4, 8, 16, 32, 48, 64, 96, 128, 192, 256, 384, 512};
    vector<int> usable;
    for (int c : caps) if (c <= m) usable.push_back(c);
    if (m <= 512) usable.push_back(m);
    sort(usable.begin(), usable.end());
    usable.erase(unique(usable.begin(), usable.end()), usable.end());

    vector<vector<pair<int,int>>> baseSchedules;
    for (int cap : usable) {
        int lo = m + 1, hi = 2 * m + 100;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (feasible(mid, cap, nullptr)) hi = mid;
            else lo = mid + 1;
        }
        vector<pair<int,int>> gs;
        if (!feasible(lo, cap, &gs)) {
            gs.clear();
            for (int r = 1; r <= m; ++r) gs.push_back({r, r});
        }
        baseSchedules.push_back(gs);
        baseSchedules.push_back(buildDP(cap));
    }

    vector<Candidate> candidates;
    for (const auto &gs : baseSchedules) {
        candidates.push_back(evaluateSchedule(gs, false));
        candidates.push_back(evaluateSchedule(gs, true));
    }

    int minMx = INT_MAX;
    for (const auto &c : candidates) minMx = min(minMx, c.mx);

    int window = min(24, max(2, m / 200));
    int bestIdx = -1;
    for (int i = 0; i < (int)candidates.size(); ++i) {
        const auto &c = candidates[i];
        if (c.mx > minMx + window) continue;
        if (bestIdx == -1) {
            bestIdx = i;
        } else {
            const auto &b = candidates[bestIdx];
            if (c.sum < b.sum || (c.sum == b.sum && c.mx < b.mx)) bestIdx = i;
        }
    }
    if (bestIdx == -1) {
        for (int i = 0; i < (int)candidates.size(); ++i) {
            if (candidates[i].mx == minMx) {
                bestIdx = i;
                break;
            }
        }
    }

    const auto &chosenGroups = candidates[bestIdx].groups;
    const auto &chosenIndividual = candidates[bestIdx].individual;

    vector<char> alive(n + 1, 1);
    int aliveCount = n;
    vector<unsigned char> knownDiv(n + 1, 0);

    auto countMultiples = [&](int a) -> int {
        int c = 0;
        for (int j = a; j <= n; j += a) if (alive[j]) ++c;
        return c;
    };
    auto eraseMultiples = [&](int a) -> void {
        int c = 0;
        for (int j = a; j <= n; j += a) {
            if (alive[j]) {
                alive[j] = 0;
                ++c;
            }
        }
        aliveCount -= c;
    };

    int spfFound = -1;

    for (int gi = 0; gi < (int)chosenGroups.size(); ++gi) {
        auto [l, r] = chosenGroups[gi];
        bool anomaly = false;

        for (int idx = l - 1; idx < r; ++idx) {
            int p = primes[idx];
            int baseline = countMultiples(p);
            cout << "B " << p << '\n' << flush;
            int resp = readResponse();
            if (resp - baseline == 1) {
                knownDiv[p] = 2;
                anomaly = true;
            } else {
                knownDiv[p] = 0;
            }
            eraseMultiples(p);
        }

        if (chosenIndividual[gi]) {
            for (int idx = l - 1; idx < r; ++idx) {
                int p = primes[idx];
                int div;
                if (knownDiv[p] == 2) {
                    div = 1;
                } else {
                    cout << "A " << p << '\n' << flush;
                    int resp = readResponse();
                    div = (resp == 1);
                    knownDiv[p] = div ? 2 : 1;
                }
                if (div) {
                    spfFound = p;
                    break;
                }
            }
            if (spfFound != -1) {
                for (int idx = l - 1; idx < r; ++idx) {
                    int p = primes[idx];
                    if (rankPrime[p] > rankPrime[spfFound] && knownDiv[p] == 0) {
                        knownDiv[p] = 1;
                    }
                }
                break;
            }
        } else {
            bool positive = anomaly;
            if (!positive) {
                cout << "A 1\n" << flush;
                int resp = readResponse();
                if (resp - aliveCount == 0) {
                    for (int idx = l - 1; idx < r; ++idx) {
                        knownDiv[primes[idx]] = 1;
                    }
                    continue;
                }
                positive = true;
            }

            for (int idx = l - 1; idx < r; ++idx) {
                int p = primes[idx];
                int div;
                if (knownDiv[p] == 2) {
                    div = 1;
                } else {
                    cout << "A " << p << '\n' << flush;
                    int resp = readResponse();
                    div = (resp == 1);
                    knownDiv[p] = div ? 2 : 1;
                }
                if (div) {
                    spfFound = p;
                    break;
                }
            }

            for (int idx = l - 1; idx < r; ++idx) {
                int p = primes[idx];
                if (rankPrime[p] > rankPrime[spfFound] && knownDiv[p] == 0) {
                    knownDiv[p] = 1;
                }
            }
            break;
        }
    }

    if (spfFound == -1) {
        cout << "C 1\n" << flush;
        return 0;
    }

    long long A = 1;
    int startRank = rankPrime[spfFound];

    for (int r = startRank; r <= m; ++r) {
        int q = primes[r - 1];
        if (A * q > n) {
            cout << "C " << A << '\n' << flush;
            return 0;
        }

        int div;
        if (knownDiv[q] == 0) {
            int baseline = countMultiples(q);
            cout << "B " << q << '\n' << flush;
            int resp = readResponse();
            div = (resp - baseline == 1);
            knownDiv[q] = div ? 2 : 1;
            eraseMultiples(q);
        } else {
            div = (knownDiv[q] == 2);
        }

        if (div) {
            int E = 0;
            long long pw = 1;
            while (pw * q <= n) {
                pw *= q;
                ++E;
            }

            int lo = 1, hi = E;
            while (lo < hi) {
                int mid = (lo + hi + 1) / 2;
                long long power = 1;
                for (int i = 0; i < mid; ++i) power *= q;
                cout << "A " << power << '\n' << flush;
                int resp = readResponse();
                if (resp == 1) lo = mid;
                else hi = mid - 1;
            }

            long long mult = 1;
            for (int i = 0; i < lo; ++i) mult *= q;
            A *= mult;
        }
    }

    cout << "C " << A << '\n' << flush;
    return 0;
}
