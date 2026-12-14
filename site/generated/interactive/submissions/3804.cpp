#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

int n;
vector<vector<int>> adj;
vector<vector<int>> children1;
vector<int> parent1, order1;
vector<int64> fval;

long long askType1(const vector<int>& nodes) {
    cout << "? 1 " << nodes.size();
    for (int v : nodes) cout << ' ' << v;
    cout << '\n' << flush;

    long long resp;
    if (!(cin >> resp)) exit(0);
    return resp;
}

void doToggle(int v) {
    cout << "? 2 " << v << '\n' << flush;
}

struct ToggleRecord {
    int vertex;
    int parentTowardRoot;
    int initialValue;
    int coefficientFactor; // -2 * initialValue
    vector<char> excluded; // component toward the actual root
};

pair<int,int> chooseCoding(int countPlus, int countMinus) {
    int total = countPlus + countMinus;
    int maxGroup = max(countPlus, countMinus);
    if (maxGroup == 0) return {1, 2};

    for (int q = 1; q <= 12; ++q) {
        int cap = max(3, (2 * n) / max(1, total) + 10);
        cap = min(cap, maxGroup + 1);

        for (int B = 2; B <= cap; ++B) {
            long long pw = 1;
            bool overflow = false;
            for (int i = 0; i < q; ++i) {
                pw *= B;
                if (pw > 1000000000LL) {
                    overflow = true;
                    break;
                }
            }
            if (overflow || pw <= maxGroup) continue;

            vector<long long> sums(q, 0);
            for (int rep = 0; rep < 2; ++rep) {
                int cnt = (rep == 0 ? countPlus : countMinus);
                for (int code = 1; code <= cnt; ++code) {
                    int x = code;
                    for (int p = 0; p < q; ++p) {
                        sums[p] += x % B;
                        x /= B;
                    }
                }
            }

            bool ok = true;
            for (int p = 0; p < q; ++p) {
                if (sums[p] > n) {
                    ok = false;
                    break;
                }
            }
            if (ok) return {q, B};
        }

        if (q == 1 && maxGroup + 1 > cap) {
            int B = maxGroup + 1;
            long long sum = 0;
            for (int rep = 0; rep < 2; ++rep) {
                int cnt = (rep == 0 ? countPlus : countMinus);
                for (int code = 1; code <= cnt; ++code) sum += code;
            }
            if (sum <= n) return {q, B};
        }
    }

    int q = 1;
    while ((1LL << q) <= maxGroup) ++q;
    return {q, 2};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    adj.assign(n + 1, {});
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // Root the tree arbitrarily at 1.
    parent1.assign(n + 1, 0);
    children1.assign(n + 1, {});
    order1.clear();
    order1.reserve(n);

    order1.push_back(1);
    parent1[1] = -1;
    for (int idx = 0; idx < (int)order1.size(); ++idx) {
        int u = order1[idx];
        for (int v : adj[u]) {
            if (v == parent1[u]) continue;
            parent1[v] = u;
            children1[u].push_back(v);
            order1.push_back(v);
        }
    }

    fval.assign(n + 1, 0);

    // First recover f(1).
    fval[1] = askType1(vector<int>{1});

    // Maximum number of signs recoverable by powers of two under budget n.
    int maxBatch = 0;
    long long usedBudget = 0;
    while (usedBudget + (1LL << maxBatch) <= n) {
        usedBudget += (1LL << maxBatch);
        ++maxBatch;
    }
    maxBatch = max(maxBatch, 1);

    deque<int> boundary;
    for (int v : children1[1]) boundary.push_back(v);

    while (!boundary.empty()) {
        int b = min<int>(maxBatch, boundary.size());
        vector<int> batch;
        batch.reserve(b);
        for (int i = 0; i < b; ++i) {
            batch.push_back(boundary.front());
            boundary.pop_front();
        }

        vector<int> queryNodes;
        long long offset = 0;
        long long sumWeights = 0;

        for (int i = 0; i < b; ++i) {
            int u = batch[i];
            int w = (1 << i);
            sumWeights += w;
            offset += 1LL * w * fval[parent1[u]];
            for (int j = 0; j < w; ++j) queryNodes.push_back(u);
        }

        long long resp = askType1(queryNodes);
        long long s = resp - offset;

        // s = sum_i w_i * y_i, y_i in {-1,+1}.
        // T = (s + sumWeights) / 2 gives the binary digits z_i = (y_i+1)/2.
        long long T = (s + sumWeights) / 2;

        for (int i = 0; i < b; ++i) {
            int u = batch[i];
            int bit = int((T >> i) & 1LL);
            int y = bit ? 1 : -1;
            fval[u] = fval[parent1[u]] + y;
            for (int v : children1[u]) boundary.push_back(v);
        }
    }

    // Candidate roots are exactly the vertices v with |f(v)| = 1.
    vector<char> inR(n + 1, 0);
    int candidates = 0;
    for (int v = 1; v <= n; ++v) {
        if (llabs(fval[v]) == 1) {
            inR[v] = 1;
            ++candidates;
        }
    }

    vector<ToggleRecord> records;
    vector<int> toggledVertices;
    int actualRoot = -1;

    auto componentFromNeighbor = [&](int start, int blocked) {
        vector<char> keep(n + 1, 0);
        vector<int> st;
        st.push_back(start);
        keep[start] = 1;

        while (!st.empty()) {
            int u = st.back();
            st.pop_back();
            for (int v : adj[u]) {
                if (v == blocked || keep[v]) continue;
                keep[v] = 1;
                st.push_back(v);
            }
        }
        return keep;
    };

    while (candidates > 1) {
        int totalCandidates = candidates;

        // Weighted centroid with respect to current candidate weights.
        vector<int> sub(n + 1, 0);
        for (int v = 1; v <= n; ++v) sub[v] = inR[v] ? 1 : 0;
        for (int i = n - 1; i >= 0; --i) {
            int u = order1[i];
            if (u != 1) sub[parent1[u]] += sub[u];
        }

        int centroid = 1;
        int bestMaxPart = totalCandidates + 1;

        for (int u = 1; u <= n; ++u) {
            int mx = totalCandidates - sub[u];
            for (int v : children1[u]) mx = max(mx, sub[v]);
            if (mx < bestMaxPart) {
                bestMaxPart = mx;
                centroid = u;
            }
        }

        int u = centroid;

        // Active neighbor components containing at least one candidate root.
        vector<int> activeNeighbors;
        for (int v : adj[u]) {
            int cnt = 0;
            if (parent1[v] == u) cnt = sub[v];
            else if (parent1[u] == v) cnt = totalCandidates - sub[u];
            if (cnt > 0) activeNeighbors.push_back(v);
        }

        int m = (int)activeNeighbors.size();
        if (m == 0) {
            // Only u itself can remain.
            actualRoot = u;
            break;
        }

        int countPlus = 0, countMinus = 0;
        for (int v : activeNeighbors) {
            int sign = int(fval[u] - fval[v]);
            if (sign > 0) ++countPlus;
            else ++countMinus;
        }

        auto [q, B] = chooseCoding(countPlus, countMinus);

        // Assign codes separately inside each sign group.
        vector<int> codes(m, 0);
        int ptrPlus = 0, ptrMinus = 0;
        for (int i = 0; i < m; ++i) {
            int v = activeNeighbors[i];
            int sign = int(fval[u] - fval[v]);
            if (sign > 0) codes[i] = ++ptrPlus;
            else codes[i] = ++ptrMinus;
        }

        vector<vector<int>> digit(m, vector<int>(q, 0));
        vector<int> sumDigits(q, 0), K(q, 0);

        for (int i = 0; i < m; ++i) {
            int x = codes[i];
            for (int p = 0; p < q; ++p) {
                digit[i][p] = x % B;
                x /= B;
                sumDigits[p] += digit[i][p];
            }
        }

        // Toggle the centroid once before all probing queries.
        doToggle(u);
        toggledVertices.push_back(u);

        vector<long long> deltas(q, 0);

        for (int p = 0; p < q; ++p) {
            vector<pair<int,int>> pairs;
            vector<int> queryNodes;

            for (int i = 0; i < m; ++i) {
                int cnt = digit[i][p];
                if (cnt > 0) {
                    pairs.push_back({activeNeighbors[i], cnt});
                    for (int t = 0; t < cnt; ++t) {
                        queryNodes.push_back(activeNeighbors[i]);
                    }
                }
            }

            if (queryNodes.empty()) {
                // k must be at least 1; target u itself contributes equally
                // to every category.
                pairs.push_back({u, 1});
                queryNodes.push_back(u);
            }

            K[p] = (int)queryNodes.size();

            long long resp = askType1(queryNodes);

            long long base = 0;
            for (auto [v, cnt] : pairs) {
                base += 1LL * cnt * fval[v];
            }

            for (const auto& rec : records) {
                long long coeff = 0;
                for (auto [v, cnt] : pairs) {
                    if (!rec.excluded[v]) coeff += cnt;
                }
                base += 1LL * rec.coefficientFactor * coeff;
            }

            deltas[p] = resp - base;
        }

        int chosenBranchIndex = -1;
        bool chosenRootU = false;
        int matches = 0;

        // Category root == u.
        if (inR[u]) {
            bool ok = true;
            for (int p = 0; p < q; ++p) {
                long long expected = -2LL * fval[u] * K[p];
                if (deltas[p] != expected) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                chosenRootU = true;
                ++matches;
            }
        }

        // Categories root in one of the active neighbor components.
        for (int i = 0; i < m; ++i) {
            int v = activeNeighbors[i];
            long long initialXu = fval[u] - fval[v];

            bool ok = true;
            for (int p = 0; p < q; ++p) {
                long long C = K[p] - digit[i][p];
                long long expected = -2LL * initialXu * C;
                if (deltas[p] != expected) {
                    ok = false;
                    break;
                }
            }

            if (ok) {
                chosenBranchIndex = i;
                ++matches;
            }
        }

        if (matches != 1) {
            // This should never happen on a valid instance.
            return 0;
        }

        if (chosenRootU) {
            actualRoot = u;
            break;
        }

        int v = activeNeighbors[chosenBranchIndex];

        ToggleRecord rec;
        rec.vertex = u;
        rec.parentTowardRoot = v;
        rec.initialValue = int(fval[u] - fval[v]);
        rec.coefficientFactor = -2 * rec.initialValue;
        rec.excluded = componentFromNeighbor(v, u);
        records.push_back(std::move(rec));

        vector<char> keep = componentFromNeighbor(v, u);
        for (int w = 1; w <= n; ++w) {
            if (inR[w] && !keep[w]) {
                inR[w] = 0;
                --candidates;
            }
        }
    }

    if (actualRoot == -1) {
        for (int v = 1; v <= n; ++v) {
            if (inR[v]) {
                actualRoot = v;
                break;
            }
        }
    }

    // Recover initial node values from f, using the actual root.
    vector<int> rootParent(n + 1, 0);
    vector<int> finalVal(n + 1, 0);
    queue<int> qu;
    qu.push(actualRoot);
    rootParent[actualRoot] = -1;
    finalVal[actualRoot] = int(fval[actualRoot]);

    while (!qu.empty()) {
        int u = qu.front();
        qu.pop();

        for (int v : adj[u]) {
            if (v == rootParent[u]) continue;
            rootParent[v] = u;
            finalVal[v] = int(fval[v] - fval[u]);
            qu.push(v);
        }
    }

    // Every performed toggle changes the final value of that vertex.
    for (int v : toggledVertices) {
        finalVal[v] = -finalVal[v];
    }

    cout << '!';
    for (int v = 1; v <= n; ++v) {
        cout << ' ' << finalVal[v];
    }
    cout << '\n' << flush;

    return 0;
}
