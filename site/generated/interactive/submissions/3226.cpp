#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
    }

    auto ask = [&](const vector<int>& vertices) -> long long {
        cout << "? 1 " << vertices.size();
        for (int u : vertices) cout << ' ' << u;
        cout << '\n' << flush;

        long long response;
        if (!(cin >> response)) exit(0);
        return response;
    };

    auto toggle = [&](int u) {
        cout << "? 2 " << u << '\n' << flush;
    };

    vector<int> leaves(n - 1);
    iota(leaves.begin(), leaves.end(), 2);

    int groupSize = 0;
    while ((1LL << (groupSize + 1)) - 1 <= n) ++groupSize;

    // Decodes groups independently. In every group:
    // f(leaf) = baseline + 2 * bit.
    auto decodeLeaves = [&](int baseline, vector<int>& value) {
        int m = n - 1;
        for (int start = 0; start < m; start += groupSize) {
            int g = min(groupSize, m - start);
            int weightSum = (1 << g) - 1;

            vector<int> vertices;
            vertices.reserve(weightSum);
            for (int j = 0; j < g; ++j) {
                int u = leaves[start + j];
                int repetitions = 1 << j;
                for (int t = 0; t < repetitions; ++t) {
                    vertices.push_back(u);
                }
            }

            long long response = ask(vertices);
            long long encoded = (response - 1LL * baseline * weightSum) / 2;

            for (int j = 0; j < g; ++j) {
                int bit = static_cast<int>((encoded >> j) & 1LL);
                value[leaves[start + j]] = 2 * bit - 1;
            }
        }
    };

    vector<int> value(n + 1);
    long long rootPathOne = ask(vector<int>{1});

    if (rootPathOne == 1 || rootPathOne == -1) {
        // The root is node 1.
        value[1] = static_cast<int>(rootPathOne);
        decodeLeaves(static_cast<int>(rootPathOne) - 1, value);
    } else if (rootPathOne == 2 || rootPathOne == -2) {
        // The root is a leaf and initially all values on its path to 1
        // have the same sign. Toggling node 1 makes every leaf's root-path
        // sum equal to that leaf's current value.
        if (n == 2) {
            value[1] = value[2] = static_cast<int>(rootPathOne / 2);
        } else {
            toggle(1);
            value[1] = static_cast<int>(-rootPathOne / 2);
            decodeLeaves(-1, value);
        }
    } else {
        // The root is a leaf and its value is opposite to node 1's value.
        // Initially, every leaf's root-path sum equals its node value.
        decodeLeaves(-1, value);

        bool allPlus = true;
        bool allMinus = true;
        for (int u : leaves) {
            if (value[u] != 1) allPlus = false;
            if (value[u] != -1) allMinus = false;
        }

        if (allPlus || allMinus) {
            int rootValue = value[2];
            value[1] = -rootValue;
        } else {
            // The static path sums do not reveal the root's value.
            // After toggling node 1, f(1) becomes twice the root value.
            toggle(1);
            long long newRootPathOne = ask(vector<int>{1});
            value[1] = static_cast<int>(newRootPathOne / 2);
        }
    }

    cout << '!';
    for (int u = 1; u <= n; ++u) cout << ' ' << value[u];
    cout << '\n' << flush;
    return 0;
}
