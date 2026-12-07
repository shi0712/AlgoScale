#include <bits/stdc++.h>
using namespace std;

struct Test {
    int q;
    int s;
    int r;
};

struct FillerDP {
    int maxq;
    vector<int> pos, val;
    vector<vector<vector<unsigned char>>> hist;
    vector<Test> tests;

    explicit FillerDP(int mq = 0) : maxq(mq) {}

    static int mod(int x, int m) {
        x %= m;
        if (x < 0) x += m;
        return x;
    }

    void refreshTests() {
        tests.clear();
        int lim = min(maxq, (int)pos.size() + 1);
        for (int q = 2; q <= lim; ++q) {
            const auto &tab = hist[q].back();
            vector<char> seen(q, 0);
            for (int s = 0; s < q; ++s) {
                if (!tab[(q - 1) * q + s]) continue;
                int r = mod(-s, q);
                if (seen[r]) continue;
                seen[r] = 1;
                tests.push_back({q, s, r});
            }
        }
    }

    void addInternal(int v) {
        int t = (int)pos.size();
        for (int q = 2; q <= maxq; ++q) {
            auto &h = hist[q];
            vector<unsigned char> cur = h.back();
            int vm = mod(v, q);
            int lim = min(q - 1, t);
            for (int c = lim; c >= 1; --c) {
                int base = (c - 1) * q;
                int out = c * q;
                for (int r = 0; r < q; ++r) {
                    if (h.back()[base + mod(r - vm, q)]) cur[out + r] = 1;
                }
            }
            h.push_back(std::move(cur));
        }
    }

    void rebuild(const vector<int> &p, const vector<int> &v) {
        pos = p;
        val = v;
        hist.clear();
        hist.resize(maxq + 1);
        for (int q = 2; q <= maxq; ++q) {
            vector<unsigned char> tab(q * q, 0);
            tab[0] = 1;
            hist[q].push_back(std::move(tab));
        }
        for (int i = 0; i < (int)pos.size(); ++i) addInternal(val[i]);
        refreshTests();
    }

    void add(int p, int v) {
        pos.push_back(p);
        val.push_back(v);
        addInternal(v);
        refreshTests();
    }

    vector<int> subset(int q, int s) const {
        vector<int> res;
        if (q < 2 || q > maxq) return res;
        int t = (int)pos.size();
        if (q - 1 > t) return res;
        int c = q - 1;
        int r = mod(s, q);
        for (int i = t; i >= 1 && c > 0; --i) {
            const auto &prev = hist[q][i - 1];
            if (prev[c * q + r]) continue;
            res.push_back(pos[i - 1]);
            --c;
            r = mod(r - val[i - 1], q);
        }
        if (c != 0) res.clear();
        return res;
    }
};

int n;
vector<int> ans;
vector<char> assignedPos, usedVal;
vector<int> knownPos, knownVal;
FillerDP dp;
int refPos = -1;
int pairCount = 0;

int ask(int k, const vector<int> &indices) {
    cout << "? " << k;
    for (int x : indices) cout << ' ' << x;
    cout << '\n' << flush;
    int response;
    if (!(cin >> response)) std::exit(0);
    if (response == -1) std::exit(0);
    return response;
}

void addKnown(int pos, int value, bool updateDP) {
    assignedPos[pos] = 1;
    ans[pos] = value;
    usedVal[value] = 1;
    knownPos.push_back(pos);
    knownVal.push_back(value);
    if (updateDP) dp.add(pos, value);
}

void flipKnown() {
    for (int i = 0; i < (int)knownPos.size(); ++i) {
        knownVal[i] = n + 1 - knownVal[i];
        ans[knownPos[i]] = knownVal[i];
    }
    fill(usedVal.begin(), usedVal.end(), 0);
    for (int v : knownVal) usedVal[v] = 1;
    dp.rebuild(knownPos, knownVal);
}

void addPair(int a, int b, int low) {
    int high = n + 1 - low;
    if (knownPos.empty()) {
        if (a == 1) {
            addKnown(1, low, false);
            addKnown(b, high, false);
            refPos = 1;
        } else if (b == 1) {
            addKnown(1, low, false);
            addKnown(a, high, false);
            refPos = 1;
        } else {
            addKnown(a, low, false);
            addKnown(b, high, false);
            refPos = a;
        }
    } else {
        int x = a, y = b;
        int response = ask(2, {refPos, x});
        bool sameParity = (response == 1);
        bool lowSame = ((low ^ ans[refPos]) & 1) == 0;
        int xv = (sameParity == lowSame) ? low : high;
        addKnown(x, xv, false);
        addKnown(y, n + 1 - xv, false);
        if (x == 1 || y == 1) {
            if (ans[1] != low) flipKnown();
        }
    }
    ++pairCount;
}

void peelOne() {
    vector<int> unknown;
    for (int i = 1; i <= n; ++i) {
        if (!assignedPos[i]) unknown.push_back(i);
    }

    vector<int> order;
    if (!assignedPos[1]) order.push_back(1);
    for (int x : unknown) {
        if (x != 1) order.push_back(x);
    }

    vector<int> found;
    int need = 2;
    for (int idx = 0; idx < (int)order.size() && need > 0; ++idx) {
        if ((int)order.size() - idx == need) {
            for (int j = idx; j < (int)order.size(); ++j) found.push_back(order[j]);
            need = 0;
            break;
        }
        int target = order[idx];
        vector<int> query;
        query.reserve(n);
        for (int i = 1; i <= n; ++i) {
            if (!assignedPos[i] && i != target) query.push_back(i);
        }
        int response = ask(n - 2 * pairCount - 1, query);
        if (response) {
            found.push_back(target);
            --need;
        }
    }

    addPair(found[0], found[1], pairCount + 1);
}

vector<int> remainingValues() {
    vector<int> res;
    for (int v = 1; v <= n; ++v) {
        if (!usedVal[v]) res.push_back(v);
    }
    return res;
}

bool separable(const vector<int> &values) {
    if (values.size() <= 1) return true;
    vector<vector<unsigned char>> signature(values.size());
    for (const Test &t : dp.tests) {
        for (int i = 0; i < (int)values.size(); ++i) {
            signature[i].push_back(values[i] % t.q == t.r);
        }
    }
    map<vector<unsigned char>, int> seen;
    for (const auto &s : signature) {
        if (++seen[s] > 1) return false;
    }
    return true;
}

Test chooseTest(const vector<int> &candidates) {
    int m = (int)candidates.size();
    int limit = min(dp.maxq, (int)dp.pos.size() + 1);
    vector<vector<int>> cnt(limit + 1);
    for (int q = 2; q <= limit; ++q) cnt[q].assign(q, 0);
    for (int v : candidates) {
        for (int q = 2; q <= limit; ++q) ++cnt[q][v % q];
    }

    Test best{-1, 0, 0};
    long double bestScore = -1;
    for (const Test &t : dp.tests) {
        int c = cnt[t.q][t.r];
        if (c == 0 || c == m) continue;
        long double p = (long double)c / m;
        long double score = -p * log2l(p) - (1 - p) * log2l(1 - p);
        if (score > bestScore) {
            bestScore = score;
            best = t;
        }
    }
    if (best.q == -1 && !dp.tests.empty()) best = dp.tests[0];
    return best;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    ans.assign(n + 1, 0);
    assignedPos.assign(n + 1, 0);
    usedVal.assign(n + 1, 0);
    dp = FillerDP(min(n, 64));

    if (n == 2) {
        cout << "! 1 2\n" << flush;
        return 0;
    }

    while (true) {
        dp.rebuild(knownPos, knownVal);
        vector<int> rem = remainingValues();
        if (rem.size() <= 1 || separable(rem)) break;
        if ((int)knownPos.size() >= n - 2) break;
        peelOne();
    }

    dp.rebuild(knownPos, knownVal);

    if (!assignedPos[1]) {
        vector<int> candidates = remainingValues();
        while (candidates.size() > 1) {
            Test t = chooseTest(candidates);
            vector<int> fillers = dp.subset(t.q, t.s);
            fillers.push_back(1);
            int response = ask(t.q, fillers);
            vector<int> next;
            for (int v : candidates) {
                bool divisible = (v + t.s) % t.q == 0;
                if (divisible == (response == 1)) next.push_back(v);
            }
            candidates.swap(next);
        }
        int referenceValue = candidates[0];
        int actualValue = referenceValue;
        if (referenceValue > n / 2) {
            flipKnown();
            actualValue = n + 1 - referenceValue;
        }
        addKnown(1, actualValue, true);
    }

    vector<vector<int>> candidates(n + 1);
    vector<int> rem = remainingValues();
    for (int i = 1; i <= n; ++i) {
        if (!assignedPos[i]) candidates[i] = rem;
    }

    auto assignPosition = [&](int pos, int value) {
        assignedPos[pos] = 1;
        ans[pos] = value;
        usedVal[value] = 1;
        knownPos.push_back(pos);
        knownVal.push_back(value);
        dp.add(pos, value);
        candidates[pos].clear();
        for (int i = 1; i <= n; ++i) {
            if (assignedPos[i]) continue;
            auto &c = candidates[i];
            c.erase(remove(c.begin(), c.end(), value), c.end());
        }
    };

    while (true) {
        bool progress = true;
        while (progress) {
            progress = false;

            for (int i = 1; i <= n; ++i) {
                if (!assignedPos[i] && candidates[i].size() == 1) {
                    int value = candidates[i][0];
                    assignPosition(i, value);
                    progress = true;
                }
            }

            vector<int> count(n + 1, 0);
            for (int i = 1; i <= n; ++i) {
                if (assignedPos[i]) continue;
                for (int v : candidates[i]) ++count[v];
            }
            for (int v = 1; v <= n; ++v) {
                if (usedVal[v] || count[v] != 1) continue;
                int position = -1;
                for (int i = 1; i <= n; ++i) {
                    if (assignedPos[i]) continue;
                    if (find(candidates[i].begin(), candidates[i].end(), v) != candidates[i].end()) {
                        position = i;
                        break;
                    }
                }
                if (position != -1) {
                    assignPosition(position, v);
                    progress = true;
                    break;
                }
            }
        }

        int position = -1;
        for (int i = 1; i <= n; ++i) {
            if (assignedPos[i]) continue;
            if (position == -1 || candidates[i].size() < candidates[position].size()) position = i;
        }
        if (position == -1) break;

        Test t = chooseTest(candidates[position]);
        vector<int> fillers = dp.subset(t.q, t.s);
        fillers.push_back(position);
        int response = ask(t.q, fillers);

        vector<int> next;
        for (int v : candidates[position]) {
            bool divisible = (v + t.s) % t.q == 0;
            if (divisible == (response == 1)) next.push_back(v);
        }
        candidates[position].swap(next);
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) cout << ' ' << ans[i];
    cout << '\n' << flush;
    return 0;
}
