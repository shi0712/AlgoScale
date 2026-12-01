#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

struct WeightedDSU {
    vector<int> parent, sz;
    vector<int64> diff; // value[x] - value[parent[x]]

    explicit WeightedDSU(int n) : parent(n), sz(n, 1), diff(n, 0) {
        iota(parent.begin(), parent.end(), 0);
    }

    int find(int x) {
        if (parent[x] == x) return x;
        int p = parent[x];
        parent[x] = find(p);
        diff[x] += diff[p];
        return parent[x];
    }

    int64 potential(int x) {
        find(x);
        return diff[x];
    }

    // Enforces value[b] - value[a] = w.
    void unite(int a, int b, int64 w) {
        int ra = find(a);
        int rb = find(b);
        int64 da = diff[a];
        int64 db = diff[b];

        if (ra == rb) return;

        if (sz[ra] < sz[rb]) {
            parent[ra] = rb;
            diff[ra] = db - da - w;
            sz[rb] += sz[ra];
        } else {
            parent[rb] = ra;
            diff[rb] = w + da - db;
            sz[ra] += sz[rb];
        }
    }
};

struct Edge {
    int to;
    int64 weight;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto query = [&](int l, int r) -> int64 {
        cout << "? " << l << ' ' << r << '\n' << flush;

        int64 response;
        if (!(cin >> response)) exit(0);
        if (response == -1) exit(0);
        return response;
    };

    vector<int64> answer(n, 0);
    vector<int> position;
    vector<int64> value;

    for (int i = 0; i < n; ++i) {
        int64 x = query(i + 1, i + 1);
        if (x > 0) {
            answer[i] = x;
            position.push_back(i);
            value.push_back(x);
        }
    }

    const int k = static_cast<int>(position.size());

    if (k == 0) {
        cout << '!';
        for (int i = 0; i < n; ++i) cout << " 0";
        cout << '\n' << flush;
        return 0;
    }

    vector<int64> positivePrefix(k + 1, 0);
    for (int i = 0; i < k; ++i) {
        positivePrefix[i + 1] = positivePrefix[i] + value[i];
    }

    auto positiveSum = [&](int l, int r) -> int64 {
        return positivePrefix[r + 1] - positivePrefix[l];
    };

    vector<vector<int64>> mss(k, vector<int64>(k, 0));
    vector<vector<int64>> upper(k, vector<int64>(k, 0));
    vector<int64> adjacentUpper(max(0, k - 1), 0);

    for (int i = 0; i < k; ++i) {
        mss[i][i] = value[i];
    }

    WeightedDSU dsu(k);

    for (int i = 0; i + 1 < k; ++i) {
        int64 result;

        if (position[i + 1] == position[i] + 1) {
            result = value[i] + value[i + 1];
        } else {
            result = query(position[i] + 1, position[i + 1] + 1);
        }

        mss[i][i + 1] = result;

        int64 bound = result - value[i] - value[i + 1];
        adjacentUpper[i] = bound;
        upper[i][i + 1] = bound;

        int64 proper = max(value[i], value[i + 1]);
        if (result > proper) {
            dsu.unite(i, i + 1, bound);
        }
    }

    for (int len = 3; len <= k; ++len) {
        for (int l = 0; l + len <= k; ++l) {
            int r = l + len - 1;
            int64 proper = max(mss[l + 1][r], mss[l][r - 1]);
            int64 sumPositive = positiveSum(l, r);

            int64 composedUpper = min(
                upper[l][r - 1] + adjacentUpper[r - 1],
                adjacentUpper[l] + upper[l + 1][r]
            );

            int64 result;

            if (dsu.find(l) == dsu.find(r)) {
                int64 exactGapSum =
                    dsu.potential(r) - dsu.potential(l);
                result = max(proper, sumPositive + exactGapSum);
                upper[l][r] = exactGapSum;
            } else if (sumPositive + composedUpper <= proper) {
                result = proper;
                upper[l][r] =
                    min(composedUpper, result - sumPositive);
            } else {
                result = query(position[l] + 1, position[r] + 1);
                int64 directUpper = result - sumPositive;
                upper[l][r] = min(composedUpper, directUpper);

                if (result > proper) {
                    dsu.unite(l, r, directUpper);
                    upper[l][r] = directUpper;
                }
            }

            mss[l][r] = result;
        }
    }

    vector<int> root(k), component(k);
    vector<int64> offset(k);
    unordered_map<int, int> componentId;
    componentId.reserve(2 * k + 1);

    int componentCount = 0;

    for (int i = 0; i < k; ++i) {
        root[i] = dsu.find(i);
        offset[i] = dsu.potential(i);

        auto [it, inserted] =
            componentId.emplace(root[i], componentCount);
        if (inserted) ++componentCount;

        component[i] = it->second;
    }

    vector<vector<Edge>> graph(componentCount);

    auto addConstraint = [&](int from, int to, int64 bound) {
        int fromComponent = component[from];
        int toComponent = component[to];

        if (fromComponent == toComponent) return;

        // z[to] - z[from] <= bound
        // V[to] + offset[to] <= V[from] + offset[from] + bound
        int64 weight = bound + offset[from] - offset[to];
        graph[fromComponent].push_back({toComponent, weight});
    };

    for (int l = 0; l < k; ++l) {
        for (int r = l + 1; r < k; ++r) {
            addConstraint(l, r, upper[l][r]);
        }
    }

    for (int i = 0; i + 1 < k; ++i) {
        int gapLength = position[i + 1] - position[i] - 1;
        int64 maximumMagnitude = 1000000000LL * gapLength;

        addConstraint(i, i + 1, 0);
        addConstraint(i + 1, i, maximumMagnitude);
    }

    vector<int64> distance(componentCount, 0);
    vector<char> inQueue(componentCount, true);
    deque<int> queue;

    for (int i = 0; i < componentCount; ++i) {
        queue.push_back(i);
    }

    while (!queue.empty()) {
        int u = queue.front();
        queue.pop_front();
        inQueue[u] = false;

        for (const Edge &edge : graph[u]) {
            int64 candidate = distance[u] + edge.weight;

            if (distance[edge.to] > candidate) {
                distance[edge.to] = candidate;

                if (!inQueue[edge.to]) {
                    if (!queue.empty() &&
                        distance[edge.to] < distance[queue.front()]) {
                        queue.push_front(edge.to);
                    } else {
                        queue.push_back(edge.to);
                    }
                    inQueue[edge.to] = true;
                }
            }
        }
    }

    vector<int64> prefixPotential(k);

    for (int i = 0; i < k; ++i) {
        prefixPotential[i] =
            distance[component[i]] + offset[i];
    }

    for (int i = 0; i + 1 < k; ++i) {
        int gapLength = position[i + 1] - position[i] - 1;

        if (gapLength > 0) {
            int64 gapSum =
                prefixPotential[i + 1] - prefixPotential[i];
            answer[position[i] + 1] = gapSum;
        }
    }

    cout << '!';
    for (int i = 0; i < n; ++i) {
        cout << ' ' << answer[i];
    }
    cout << '\n' << flush;

    return 0;
}
