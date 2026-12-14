#include <bits/stdc++.h>
using namespace std;

using ll = long long;

int n;
vector<int> S;
vector<int> colorList_[2];
vector<int> insertionOrder;

vector<int> colorOf;
vector<int> orderIndex;
vector<int> parentCache;

ll edgesInS = 0;

void terminateNow() {
    exit(0);
}

ll queryVertices(const vector<int>& v) {
    cout << "? " << v.size() << '\n';
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) cout << ' ';
        cout << v[i];
    }
    cout << '\n';
    cout.flush();

    ll ans;
    if (!(cin >> ans)) terminateNow();
    if (ans < 0) terminateNow();
    return ans;
}

vector<int> uniteVectors(const vector<int>& a, const vector<int>& b) {
    vector<int> res;
    res.reserve(a.size() + b.size());
    res.insert(res.end(), a.begin(), a.end());
    res.insert(res.end(), b.begin(), b.end());
    return res;
}

ll querySWith(const vector<int>& t) {
    vector<int> res;
    res.reserve(S.size() + t.size());
    res.insert(res.end(), S.begin(), S.end());
    res.insert(res.end(), t.begin(), t.end());
    return queryVertices(res);
}

// T is disjoint from S and is guaranteed to contain a vertex adjacent to S.
pair<int, ll> findCandidate(vector<int> T) {
    while (true) {
        if (T.size() == 1) {
            int v = T[0];
            ll ans = querySWith(vector<int>{v});
            ll total = ans - edgesInS;
            return {v, total};
        }

        size_t mid = T.size() / 2;
        vector<int> first(T.begin(), T.begin() + mid);
        vector<int> second(T.begin() + mid, T.end());

        ll ansFirstUnion = querySWith(first);

        if (ansFirstUnion == edgesInS) {
            // Both E(first) and cut(S, first) are zero.
            T = move(second);
            continue;
        }

        if (first.size() == 1) {
            ll total = ansFirstUnion - edgesInS;
            return {first[0], total};
        }

        ll edgesFirst = queryVertices(first);
        ll cutFirst = ansFirstUnion - edgesInS - edgesFirst;

        if (cutFirst > 0) {
            T = move(first);
        } else {
            T = move(second);
        }
    }
}

// C is an independent set. At least one vertex of C is adjacent to v.
int findNeighbor(int v, const vector<int>& C) {
    vector<int> cur = C;

    while (cur.size() > 1) {
        size_t mid = cur.size() / 2;
        vector<int> first(cur.begin(), cur.begin() + mid);
        vector<int> second(cur.begin() + mid, cur.end());

        vector<int> q;
        q.reserve(first.size() + 1);
        q.push_back(v);
        q.insert(q.end(), first.begin(), first.end());

        ll cnt = queryVertices(q);
        if (cnt > 0) {
            cur = move(first);
        } else {
            cur = move(second);
        }
    }

    return cur[0];
}

int getParent(int v) {
    if (parentCache[v] != -2) return parentCache[v];

    int oppositeColor = 1 - colorOf[v];
    vector<int> eligible;
    for (int x : colorList_[oppositeColor]) {
        if (orderIndex[x] < orderIndex[v]) {
            eligible.push_back(x);
        }
    }

    int p = findNeighbor(v, eligible);
    parentCache[v] = p;
    return p;
}

void outputOddCycleAndExit(int violatingVertex) {
    int uA = findNeighbor(violatingVertex, colorList_[0]);
    int uB = findNeighbor(violatingVertex, colorList_[1]);

    vector<int> chainA, chainB;

    int x = uA;
    while (true) {
        chainA.push_back(x);
        if (x == 1) break;
        x = getParent(x);
    }

    x = uB;
    while (true) {
        chainB.push_back(x);
        if (x == 1) break;
        x = getParent(x);
    }

    vector<int> posInB(n + 1, -1);
    for (int i = 0; i < (int)chainB.size(); ++i) {
        posInB[chainB[i]] = i;
    }

    int lcaIndexA = -1;
    int lcaIndexB = -1;
    for (int i = 0; i < (int)chainA.size(); ++i) {
        if (posInB[chainA[i]] != -1) {
            lcaIndexA = i;
            lcaIndexB = posInB[chainA[i]];
            break;
        }
    }

    vector<int> cycle;
    cycle.push_back(violatingVertex);

    for (int i = 0; i <= lcaIndexA; ++i) {
        cycle.push_back(chainA[i]);
    }
    for (int i = lcaIndexB - 1; i >= 0; --i) {
        cycle.push_back(chainB[i]);
    }

    cout << "N " << cycle.size() << '\n';
    for (size_t i = 0; i < cycle.size(); ++i) {
        if (i) cout << ' ';
        cout << cycle[i];
    }
    cout << '\n';
    cout.flush();
    terminateNow();
}

void outputBipartitionAndExit() {
    const vector<int>& side = colorList_[0];
    cout << "Y " << side.size() << '\n';
    for (size_t i = 0; i < side.size(); ++i) {
        if (i) cout << ' ';
        cout << side[i];
    }
    cout << '\n';
    cout.flush();
    terminateNow();
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "Y 1\n";
        cout << "1\n";
        cout.flush();
        return 0;
    }

    colorOf.assign(n + 1, -1);
    orderIndex.assign(n + 1, -1);
    parentCache.assign(n + 1, -2);

    // Vertex 1 starts the known connected set, colored 0.
    S.push_back(1);
    insertionOrder.push_back(1);
    colorList_[0].push_back(1);
    colorOf[1] = 0;
    orderIndex[1] = 0;
    parentCache[1] = 0;

    vector<int> remaining;
    remaining.reserve(n - 1);
    for (int v = 2; v <= n; ++v) remaining.push_back(v);

    mt19937 rng((uint32_t)chrono::steady_clock::now().time_since_epoch().count());
    shuffle(remaining.begin(), remaining.end(), rng);

    bool lastProbeSucceeded = true;

    while (!remaining.empty()) {
        int chosen = -1;
        ll chosenTotal = 0;

        int probeLimit = lastProbeSucceeded ? 4 : 1;
        probeLimit = min<int>(probeLimit, remaining.size());

        int failedProbes = 0;

        for (int i = 0; i < probeLimit; ++i) {
            int candidate = remaining[remaining.size() - 1 - i];
            ll ans = querySWith(vector<int>{candidate});
            ll total = ans - edgesInS;

            if (total > 0) {
                chosen = candidate;
                chosenTotal = total;
                lastProbeSucceeded = true;
                break;
            }

            ++failedProbes;
        }

        if (chosen == -1) {
            lastProbeSucceeded = false;

            vector<int> searchSet(
                remaining.begin(),
                remaining.end() - failedProbes
            );

            auto [v, total] = findCandidate(move(searchSet));
            chosen = v;
            chosenTotal = total;
        }

        ll degA = 0;
        ll degB = 0;

        if (colorList_[1].empty()) {
            // All currently known vertices are in color class 0.
            degA = chosenTotal;
            degB = 0;
        } else {
            vector<int> q = colorList_[0];
            q.push_back(chosen);
            // Color class 0 is independent, so answer = neighbors in class 0.
            degA = queryVertices(q);
            degB = chosenTotal - degA;
        }

        if (degA > 0 && degB > 0) {
            outputOddCycleAndExit(chosen);
        }

        int newColor;
        if (degA > 0) {
            newColor = 1;
        } else {
            newColor = 0;
        }

        S.push_back(chosen);
        insertionOrder.push_back(chosen);
        colorList_[newColor].push_back(chosen);
        colorOf[chosen] = newColor;
        orderIndex[chosen] = (int)insertionOrder.size() - 1;
        edgesInS += chosenTotal;

        auto it = find(remaining.begin(), remaining.end(), chosen);
        if (it != remaining.end()) remaining.erase(it);
    }

    outputBipartitionAndExit();
    return 0;
}
