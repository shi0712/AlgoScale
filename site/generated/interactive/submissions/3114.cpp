#include <bits/stdc++.h>
using namespace std;

using ll = long long;

struct Fraction {
    __int128 n, d;

    static __int128 gcd128(__int128 a, __int128 b) {
        if (a < 0) a = -a;
        if (b < 0) b = -b;
        while (b != 0) {
            __int128 t = a % b;
            a = b;
            b = t;
        }
        return a;
    }

    Fraction(__int128 n = 0, __int128 d = 1) {
        if (d < 0) {
            n = -n;
            d = -d;
        }
        if (n == 0) {
            this->n = 0;
            this->d = 1;
        } else {
            __int128 g = gcd128(n, d);
            this->n = n / g;
            this->d = d / g;
        }
    }
};

Fraction operator+(const Fraction& a, const Fraction& b) {
    return Fraction(a.n * b.d + b.n * a.d, a.d * b.d);
}
Fraction operator-(const Fraction& a, const Fraction& b) {
    return Fraction(a.n * b.d - b.n * a.d, a.d * b.d);
}
Fraction operator*(const Fraction& a, const Fraction& b) {
    return Fraction(a.n * b.n, a.d * b.d);
}
Fraction operator/(const Fraction& a, const Fraction& b) {
    return Fraction(a.n * b.d, a.d * b.n);
}

struct Pattern {
    int k = 0;
    int m = 0;
    vector<array<int, 3>> triples;
};

int n;
vector<ll> value;
vector<int> known;
set<array<int, 3>> used;

ll ask(int a, int b, int c) {
    array<int, 3> q = {a, b, c};
    sort(q.begin(), q.end());
    used.insert(q);
    cout << "? " << q[0] + 1 << ' ' << q[1] + 1 << ' ' << q[2] + 1 << endl;
    ll r;
    if (!(cin >> r) || r == -1) exit(0);
    return r;
}

vector<array<int, 3>> allTriples(int total) {
    vector<array<int, 3>> res;
    for (int i = 0; i < total; ++i)
        for (int j = i + 1; j < total; ++j)
            for (int k = j + 1; k < total; ++k)
                res.push_back({i, j, k});
    return res;
}

int rankMasks(const vector<int>& masks, const vector<int>& ids, int k) {
    long double a[12][5];
    int q = (int)ids.size();
    for (int i = 0; i < q; ++i)
        for (int j = 0; j < k; ++j)
            a[i][j] = (masks[ids[i]] >> j) & 1;

    int row = 0;
    for (int col = 0; col < k; ++col) {
        int pivot = row;
        for (int i = row + 1; i < q; ++i)
            if (fabsl(a[i][col]) > fabsl(a[pivot][col])) pivot = i;
        if (pivot >= q || fabsl(a[pivot][col]) < 1e-12L) continue;
        for (int j = 0; j < k; ++j) swap(a[row][j], a[pivot][j]);
        for (int i = row + 1; i < q; ++i) {
            if (fabsl(a[i][col]) < 1e-12L) continue;
            long double f = a[i][col] / a[row][col];
            for (int j = col; j < k; ++j) a[i][j] -= f * a[row][j];
        }
        ++row;
    }
    return row;
}

Pattern findPattern(int k, int m, int minQ, int maxQ) {
    int total = k + m;
    vector<array<int, 3>> triples = allTriples(total);
    int T = (int)triples.size();

    vector<int> perm(total);
    iota(perm.begin(), perm.end(), 0);
    vector<vector<int>> rows;
    do {
        vector<int> rankPos(total);
        for (int i = 0; i < total; ++i) rankPos[perm[i]] = i;
        vector<int> cur(T);
        for (int t = 0; t < T; ++t) {
            int a = triples[t][0], b = triples[t][1], c = triples[t][2];
            int mn = a, mx = a;
            if (rankPos[b] < rankPos[mn]) mn = b;
            if (rankPos[c] < rankPos[mn]) mn = c;
            if (rankPos[b] > rankPos[mx]) mx = b;
            if (rankPos[c] > rankPos[mx]) mx = c;
            int mask = 0;
            if (mn < k) mask |= 1 << mn;
            if (mx < k) mask |= 1 << mx;
            cur[t] = mask;
        }
        rows.push_back(cur);
    } while (next_permutation(perm.begin(), perm.end()));

    for (int q = minQ; q <= maxQ; ++q) {
        if (q > T) break;

        vector<int> chosen;
        bool greedyOk = true;
        for (int step = 0; step < q; ++step) {
            int best = -1;
            int bestMin = -1;
            int bestSum = -1;
            for (int t = 0; t < T; ++t) {
                if (find(chosen.begin(), chosen.end(), t) != chosen.end()) continue;
                vector<int> ids = chosen;
                ids.push_back(t);
                int mnRank = k;
                int sumRank = 0;
                for (const auto& r : rows) {
                    int rr = rankMasks(r, ids, k);
                    mnRank = min(mnRank, rr);
                    sumRank += rr;
                }
                if (mnRank > bestMin || (mnRank == bestMin && sumRank > bestSum)) {
                    bestMin = mnRank;
                    bestSum = sumRank;
                    best = t;
                }
            }
            if (best == -1) {
                greedyOk = false;
                break;
            }
            chosen.push_back(best);
        }
        if (greedyOk) {
            bool ok = true;
            for (const auto& r : rows) {
                if (rankMasks(r, chosen, k) < k) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                Pattern p;
                p.k = k;
                p.m = m;
                for (int id : chosen) p.triples.push_back(triples[id]);
                return p;
            }
        }

        vector<int> comb(q);
        iota(comb.begin(), comb.end(), 0);
        while (true) {
            bool ok = true;
            for (const auto& r : rows) {
                if (rankMasks(r, comb, k) < k) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                Pattern p;
                p.k = k;
                p.m = m;
                for (int id : comb) p.triples.push_back(triples[id]);
                return p;
            }
            int i = q - 1;
            while (i >= 0 && comb[i] == T - q + i) --i;
            if (i < 0) break;
            ++comb[i];
            for (int j = i + 1; j < q; ++j) comb[j] = comb[j - 1] + 1;
        }
    }
    return Pattern();
}

bool solveLinear(vector<vector<Fraction>> a, int k, vector<ll>& out) {
    int q = (int)a.size();
    int row = 0;
    for (int col = 0; col < k; ++col) {
        int pivot = -1;
        for (int i = row; i < q; ++i) {
            if (a[i][col].n != 0) {
                pivot = i;
                break;
            }
        }
        if (pivot == -1) continue;
        swap(a[row], a[pivot]);
        for (int i = row + 1; i < q; ++i) {
            if (a[i][col].n == 0) continue;
            Fraction f = a[i][col] / a[row][col];
            for (int j = col; j <= k; ++j)
                a[i][j] = a[i][j] - f * a[row][j];
        }
        ++row;
    }
    if (row < k) return false;

    vector<Fraction> x(k);
    for (int i = k - 1; i >= 0; --i) {
        Fraction s = a[i][k];
        for (int j = i + 1; j < k; ++j)
            s = s - a[i][j] * x[j];
        x[i] = s / a[i][i];
    }

    out.assign(k, 0);
    for (int i = 0; i < k; ++i) {
        if (x[i].d != 1) return false;
        if (x[i].n < 0 || x[i].n > 1000000000) return false;
        out[i] = (ll)x[i].n;
    }
    return true;
}

ll candidateValue(int pos, const vector<int>& local, const vector<ll>& cand) {
    for (int i = 0; i < (int)local.size(); ++i)
        if (local[i] == pos) return cand[i];
    return value[pos];
}

ll candidateQuery(int a, int b, int c, const vector<int>& local, const vector<ll>& cand) {
    ll x = candidateValue(a, local, cand);
    ll y = candidateValue(b, local, cand);
    ll z = candidateValue(c, local, cand);
    return min({x, y, z}) + max({x, y, z});
}

vector<vector<ll>> solveCandidates(
    const vector<int>& local,
    const vector<int>& nodes,
    const vector<array<int, 3>>& queries,
    const vector<ll>& responses
) {
    int k = (int)local.size();
    int total = (int)nodes.size();
    vector<vector<ll>> result;

    vector<int> perm(total);
    iota(perm.begin(), perm.end(), 0);
    do {
        vector<int> rankPos(total);
        for (int i = 0; i < total; ++i) rankPos[perm[i]] = i;

        vector<vector<Fraction>> mat(queries.size(), vector<Fraction>(k + 1));
        for (int qi = 0; qi < (int)queries.size(); ++qi) {
            int a = queries[qi][0], b = queries[qi][1], c = queries[qi][2];
            int mn = a, mx = a;
            if (rankPos[b] < rankPos[mn]) mn = b;
            if (rankPos[c] < rankPos[mn]) mn = c;
            if (rankPos[b] > rankPos[mx]) mx = b;
            if (rankPos[c] > rankPos[mx]) mx = c;
            ll rhs = responses[qi];
            if (mn >= k) rhs -= value[nodes[mn]];
            else mat[qi][mn] = mat[qi][mn] + Fraction(1);
            if (mx >= k) rhs -= value[nodes[mx]];
            else mat[qi][mx] = mat[qi][mx] + Fraction(1);
            mat[qi][k] = Fraction(rhs);
        }

        vector<ll> cand;
        if (!solveLinear(mat, k, cand)) continue;

        vector<ll> vals(total);
        for (int i = 0; i < total; ++i) {
            if (i < k) vals[i] = cand[i];
            else vals[i] = value[nodes[i]];
        }
        bool ok = true;
        for (int i = 0; i + 1 < total; ++i) {
            if (vals[perm[i]] > vals[perm[i + 1]]) {
                ok = false;
                break;
            }
        }
        if (!ok) continue;

        for (int qi = 0; qi < (int)queries.size(); ++qi) {
            int a = nodes[queries[qi][0]];
            int b = nodes[queries[qi][1]];
            int c = nodes[queries[qi][2]];
            if (candidateQuery(a, b, c, local, cand) != responses[qi]) {
                ok = false;
                break;
            }
        }
        if (ok) result.push_back(cand);
    } while (next_permutation(perm.begin(), perm.end()));

    sort(result.begin(), result.end());
    result.erase(unique(result.begin(), result.end()), result.end());
    return result;
}

array<int, 3> chooseSplit(
    const vector<vector<ll>>& cands,
    const vector<int>& local
) {
    unordered_map<int, int> where;
    for (int i = 0; i < (int)local.size(); ++i) where[local[i]] = i;

    array<int, 3> best = {-1, -1, -1};
    int bestDistinct = 1;

    auto consider = [&](int a, int b, int c) {
        array<int, 3> q = {a, b, c};
        sort(q.begin(), q.end());
        if (used.count(q)) return;
        vector<ll> outs;
        outs.reserve(cands.size());
        for (const auto& cand : cands) {
            ll x = (where.count(q[0]) ? cand[where[q[0]]] : value[q[0]]);
            ll y = (where.count(q[1]) ? cand[where[q[1]]] : value[q[1]]);
            ll z = (where.count(q[2]) ? cand[where[q[2]]] : value[q[2]]);
            outs.push_back(min({x, y, z}) + max({x, y, z}));
        }
        sort(outs.begin(), outs.end());
        int distinct = 1;
        for (int i = 1; i < (int)outs.size(); ++i)
            if (outs[i] != outs[i - 1]) ++distinct;
        if (distinct > bestDistinct) {
            bestDistinct = distinct;
            best = q;
        }
    };

    for (int i = 0; i < (int)local.size(); ++i)
        for (int j = i + 1; j < (int)local.size(); ++j)
            for (int k = j + 1; k < (int)local.size(); ++k)
                consider(local[i], local[j], local[k]);

    vector<int> kset;
    int lim = min((int)known.size(), 25);
    for (int i = 0; i < lim; ++i) kset.push_back(known[i]);

    for (int i = 0; i < (int)local.size(); ++i)
        for (int j = i + 1; j < (int)local.size(); ++j)
            for (int x : kset) consider(local[i], local[j], x);

    for (int i = 0; i < (int)local.size(); ++i)
        for (int j = 0; j < (int)kset.size(); ++j)
            for (int k = j + 1; k < (int)kset.size(); ++k)
                consider(local[i], kset[j], kset[k]);

    if (best[0] != -1) return best;

    for (int i = 0; i < (int)local.size(); ++i)
        for (int j = i + 1; j < (int)local.size(); ++j)
            for (int x : known) consider(local[i], local[j], x);

    for (int i = 0; i < (int)local.size(); ++i)
        for (int j = 0; j < (int)known.size(); ++j)
            for (int k = j + 1; k < (int)known.size(); ++k)
                consider(local[i], known[j], known[k]);

    return best;
}

void setKnown(int pos, ll v) {
    value[pos] = v;
    known.push_back(pos);
}

void recoverSingle(int x) {
    vector<int> ord = known;
    sort(ord.begin(), ord.end(), [&](int a, int b) {
        return value[a] < value[b];
    });
    int a = ord[0], b = ord[1], c = ord[2];
    ll q1 = ask(a, b, x);
    ll base = value[a] + value[b];
    ll ans;
    if (q1 < base) ans = q1 - value[b];
    else if (q1 > base) ans = q1 - value[a];
    else {
        ll q2 = ask(b, c, x);
        ans = q2 - value[c];
    }
    setKnown(x, ans);
}

void recoverBatch(const vector<int>& local, const Pattern& pattern) {
    vector<int> nodes = local;
    if (pattern.m == 1) nodes.push_back(known[0]);

    vector<array<int, 3>> queries = pattern.triples;
    vector<ll> responses;
    for (const auto& q : queries)
        responses.push_back(ask(nodes[q[0]], nodes[q[1]], nodes[q[2]]));

    vector<vector<ll>> cands = solveCandidates(local, nodes, queries, responses);

    if (cands.empty()) {
        vector<array<int, 3>> extra = allTriples((int)nodes.size());
        for (const auto& q : extra) {
            array<int, 3> real = {nodes[q[0]], nodes[q[1]], nodes[q[2]]};
            sort(real.begin(), real.end());
            if (used.count(real)) continue;
            queries.push_back(q);
            responses.push_back(ask(nodes[q[0]], nodes[q[1]], nodes[q[2]]));
        }
        cands = solveCandidates(local, nodes, queries, responses);
    }

    while (cands.size() > 1) {
        array<int, 3> q = chooseSplit(cands, local);
        if (q[0] == -1) break;
        ll r = ask(q[0], q[1], q[2]);
        vector<vector<ll>> next;
        for (const auto& cand : cands)
            if (candidateQuery(q[0], q[1], q[2], local, cand) == r)
                next.push_back(cand);
        cands.swap(next);
        if (cands.empty()) break;
    }

    if (cands.empty()) {
        for (int pos : local) recoverSingle(pos);
        return;
    }

    for (int i = 0; i < (int)local.size(); ++i)
        setKnown(local[i], cands[0][i]);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    value.assign(n, -1);

    Pattern boot = findPattern(5, 0, 5, 10);
    if (boot.triples.empty()) {
        boot.k = 5;
        boot.m = 0;
        boot.triples = allTriples(5);
    }

    vector<int> first = {0, 1, 2, 3, 4};
    recoverBatch(first, boot);

    if (n > 5) {
        vector<Pattern> options;
        options.push_back(boot);

        if (boot.triples.size() > 5) {
            Pattern p = findPattern(5, 1, 5, 5);
            if (!p.triples.empty()) options.push_back(p);
        }

        Pattern p4 = findPattern(4, 1, 4, 4);
        if (!p4.triples.empty()) options.push_back(p4);
        else {
            Pattern q4 = findPattern(4, 0, 4, 5);
            if (!q4.triples.empty()) options.push_back(q4);
        }

        Pattern p3 = findPattern(3, 1, 3, 3);
        if (!p3.triples.empty()) options.push_back(p3);
        else {
            Pattern q3 = findPattern(3, 0, 3, 4);
            if (!q3.triples.empty()) options.push_back(q3);
        }

        Pattern single;
        single.k = 1;
        single.m = 0;
        options.push_back(single);

        int rem = n - 5;
        const int INF = 1e9;
        vector<int> dp(rem + 1, INF), choice(rem + 1, -1);
        dp[0] = 0;
        for (int x = 1; x <= rem; ++x) {
            for (int i = 0; i < (int)options.size(); ++i) {
                int k = options[i].k;
                int cost = options[i].triples.empty() ? 2 : (int)options[i].triples.size();
                if (x >= k && dp[x - k] + cost < dp[x]) {
                    dp[x] = dp[x - k] + cost;
                    choice[x] = i;
                }
            }
        }

        vector<int> plan;
        for (int x = rem; x > 0;) {
            int i = choice[x];
            plan.push_back(i);
            x -= options[i].k;
        }
        reverse(plan.begin(), plan.end());

        int ptr = 5;
        for (int id : plan) {
            const Pattern& p = options[id];
            if (p.triples.empty()) {
                recoverSingle(ptr++);
            } else {
                vector<int> local;
                for (int i = 0; i < p.k; ++i) local.push_back(ptr++);
                recoverBatch(local, p);
            }
        }
    }

    cout << '!';
    for (int i = 0; i < n; ++i) cout << ' ' << value[i];
    cout << endl;
    return 0;
}
