#include <bits/stdc++.h>
using namespace std;

int n, k, C;
vector<unsigned char> bad;
long long resetCount = 0;

void doReset() {
    cout << "R\n" << flush;
    ++resetCount;
}

bool ask(int c) {
    cout << "? " << c << '\n' << flush;
    string s;
    if (!(cin >> s)) exit(0);
    if (s == "Y") return true;
    if (s == "N") return false;
    exit(0);
}

map<pair<int, int>, vector<vector<int>>> trailCache;

const vector<vector<int>>& getTrails(int r, int t) {
    pair<int, int> key(r, t);
    auto it = trailCache.find(key);
    if (it != trailCache.end()) return it->second;

    int V = r + t;
    int D = V;
    vector<vector<pair<int, int>>> adj(V + 1);
    int edgeCount = 0;

    auto addEdge = [&](int u, int v) {
        adj[u].push_back({v, edgeCount});
        adj[v].push_back({u, edgeCount});
        ++edgeCount;
    };

    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < t; ++j) {
            addEdge(i, r + j);
        }
    }

    vector<int> odd;
    for (int v = 0; v < V; ++v) {
        if (adj[v].size() & 1) odd.push_back(v);
    }

    bool hasDummy = !odd.empty();
    if (hasDummy) {
        for (int v : odd) addEdge(v, D);
    }

    vector<unsigned char> used(edgeCount, 0);
    vector<size_t> ptr(V + 1, 0);
    vector<int> st;
    vector<int> circuit;
    st.push_back(0);

    while (!st.empty()) {
        int v = st.back();
        if (ptr[v] < adj[v].size()) {
            auto [to, id] = adj[v][ptr[v]++];
            if (used[id]) continue;
            used[id] = 1;
            st.push_back(to);
        } else {
            circuit.push_back(v);
            st.pop_back();
        }
    }
    reverse(circuit.begin(), circuit.end());

    vector<vector<int>> result;
    if (!hasDummy) {
        result.push_back(circuit);
    } else {
        int pos = -1;
        for (int i = 0; i < (int)circuit.size(); ++i) {
            if (circuit[i] == D) {
                pos = i;
                break;
            }
        }

        vector<int> rotated;
        for (int i = pos; i + 1 < (int)circuit.size(); ++i) {
            rotated.push_back(circuit[i]);
        }
        for (int i = 0; i < pos; ++i) {
            rotated.push_back(circuit[i]);
        }
        rotated.push_back(circuit[pos]);

        vector<int> current;
        for (int v : rotated) {
            if (v == D) {
                if (current.size() >= 2) result.push_back(current);
                current.clear();
            } else {
                current.push_back(v);
            }
        }
    }

    trailCache.emplace(key, std::move(result));
    return trailCache.find(key)->second;
}

void testLists(const vector<int>& anchor, const vector<int>& current) {
    if (anchor.empty() || current.empty()) return;

    vector<int> cur;
    cur.reserve(current.size());
    for (int x : current) {
        if (!bad[x]) cur.push_back(x);
    }
    if (cur.empty()) return;

    doReset();
    for (int x : anchor) ask(x);
    for (int x : cur) {
        if (ask(x)) bad[x] = 1;
    }
}

void splitList(const vector<int>& v, int sz, vector<vector<int>>& full, vector<int>& rem) {
    size_t pos = 0;
    while (v.size() - pos >= (size_t)sz) {
        full.emplace_back(v.begin() + pos, v.begin() + pos + sz);
        pos += sz;
    }
    rem.assign(v.begin() + pos, v.end());
}

struct Choice {
    long long queries = LLONG_MAX;
    long long resets = LLONG_MAX;
    int x = 1;
    bool swapped = false;
};

vector<int> mergeVectors(const vector<int>& A, const vector<int>& B) {
    if (A.empty()) return B;
    if (B.empty()) return A;

    for (int x : A) bad[x] = 0;
    for (int x : B) bad[x] = 0;

    if ((long long)A.size() + (long long)B.size() <= C) {
        doReset();
        for (int x : A) ask(x);
        for (int x : B) {
            if (ask(x)) bad[x] = 1;
        }

        vector<int> result;
        for (int x : A) if (!bad[x]) result.push_back(x);
        for (int x : B) if (!bad[x]) result.push_back(x);
        return result;
    }

    Choice best;

    auto consider = [&](int p, int q, int x, bool swapped) {
        int y = C - x;
        int fullP = p / x;
        int fullQ = q / y;
        int remP = p % x;
        int remQ = q % y;

        long long queryCost = 0;
        long long resetCost = 0;

        if (fullP > 0 && fullQ > 0) {
            const auto& trails = getTrails(fullP, fullQ);
            resetCost += (long long)trails.size();
            for (const auto& trail : trails) {
                for (int v : trail) {
                    queryCost += (v < fullP ? x : y);
                }
            }
        }

        if (remP > 0 && fullQ > 0) {
            int cap = (C - remP) / y;
            int batches = (fullQ + cap - 1) / cap;
            queryCost += 1LL * batches * remP + 1LL * fullQ * y;
            resetCost += batches;
        }

        if (remQ > 0 && fullP > 0) {
            int cap = (C - remQ) / x;
            int batches = (fullP + cap - 1) / cap;
            queryCost += 1LL * batches * remQ + 1LL * fullP * x;
            resetCost += batches;
        }

        if (remP > 0 && remQ > 0) {
            queryCost += remP + remQ;
            ++resetCost;
        }

        bool better = false;
        if (queryCost != best.queries) {
            better = queryCost < best.queries;
        } else if (resetCost != best.resets) {
            better = resetCost < best.resets;
        } else {
            better = abs(2 * x - C) < abs(2 * best.x - C);
        }

        if (better) {
            best.queries = queryCost;
            best.resets = resetCost;
            best.x = x;
            best.swapped = swapped;
        }
    };

    for (int swapped = 0; swapped < 2; ++swapped) {
        int p = swapped ? (int)B.size() : (int)A.size();
        int q = swapped ? (int)A.size() : (int)B.size();
        for (int x = 1; x < C; ++x) {
            consider(p, q, x, swapped);
        }
    }

    const vector<int>& P = best.swapped ? B : A;
    const vector<int>& Q = best.swapped ? A : B;
    int x = best.x;
    int y = C - x;

    vector<vector<int>> fullP, fullQ;
    vector<int> remP, remQ;
    splitList(P, x, fullP, remP);
    splitList(Q, y, fullQ, remQ);

    if (!fullP.empty() && !fullQ.empty()) {
        const auto& trails = getTrails((int)fullP.size(), (int)fullQ.size());
        int r = (int)fullP.size();
        for (const auto& trail : trails) {
            doReset();
            for (int v : trail) {
                const vector<int>& block = (v < r ? fullP[v] : fullQ[v - r]);
                for (int idx : block) {
                    if (ask(idx)) bad[idx] = 1;
                }
            }
        }
    }

    if (!remP.empty() && !fullQ.empty()) {
        int cap = (C - (int)remP.size()) / y;
        for (size_t i = 0; i < fullQ.size(); i += cap) {
            vector<int> current;
            size_t end = min(fullQ.size(), i + cap);
            for (size_t j = i; j < end; ++j) {
                current.insert(current.end(), fullQ[j].begin(), fullQ[j].end());
            }
            testLists(remP, current);
        }
    }

    if (!remQ.empty() && !fullP.empty()) {
        int cap = (C - (int)remQ.size()) / x;
        for (size_t i = 0; i < fullP.size(); i += cap) {
            vector<int> current;
            size_t end = min(fullP.size(), i + cap);
            for (size_t j = i; j < end; ++j) {
                current.insert(current.end(), fullP[j].begin(), fullP[j].end());
            }
            testLists(remQ, current);
        }
    }

    testLists(remP, remQ);

    vector<int> result;
    for (int idx : P) if (!bad[idx]) result.push_back(idx);
    for (int idx : Q) if (!bad[idx]) result.push_back(idx);
    return result;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n >> k)) return 0;
    C = k + 1;
    bad.assign(n + 1, 0);

    vector<vector<int>> sets;

    for (int left = 1; left <= n; left += C) {
        int right = min(n, left + C - 1);
        doReset();

        vector<int> reps;
        for (int i = left; i <= right; ++i) {
            if (ask(i)) {
                bad[i] = 1;
            } else {
                reps.push_back(i);
            }
        }
        sets.push_back(std::move(reps));
    }

    while (sets.size() > 1) {
        int a = 0;
        for (int i = 1; i < (int)sets.size(); ++i) {
            if (sets[i].size() < sets[a].size()) a = i;
        }

        int b = -1;
        for (int i = 0; i < (int)sets.size(); ++i) {
            if (i == a) continue;
            if (b == -1 || sets[i].size() < sets[b].size()) b = i;
        }

        vector<int> merged = mergeVectors(sets[a], sets[b]);

        int hi = max(a, b);
        int lo = min(a, b);
        sets.erase(sets.begin() + hi);
        sets.erase(sets.begin() + lo);
        sets.push_back(std::move(merged));
    }

    cout << "! " << sets[0].size() << '\n' << flush;
    return 0;
}
