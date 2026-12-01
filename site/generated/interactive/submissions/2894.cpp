#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    for (int i = 1; i < n; ++i) {
        int u, v;
        cin >> u >> v;
    }

    auto ask = [&](const vector<int>& nodes) -> long long {
        cout << "? 1 " << nodes.size();
        for (int u : nodes) cout << ' ' << u;
        cout << '\n' << flush;

        long long response;
        if (!(cin >> response)) exit(0);
        return response;
    };

    auto toggle = [&](int u) {
        cout << "? 2 " << u << '\n' << flush;
    };

    int batchSize = 0;
    while ((1LL << (batchSize + 1)) - 1 <= n) {
        ++batchSize;
    }

    int initialLeaves = batchSize - 1;
    long long initialLeafWeight = (1LL << initialLeaves) - 1;
    int centerWeight = 1 << initialLeaves;

    vector<int> initialQuery;
    initialQuery.reserve(centerWeight + initialLeafWeight);

    for (int i = 0; i < centerWeight; ++i) {
        initialQuery.push_back(1);
    }
    for (int j = 0; j < initialLeaves; ++j) {
        for (int i = 0; i < (1 << j); ++i) {
            initialQuery.push_back(2 + j);
        }
    }

    long long firstResponse = ask(initialQuery);
    long long magnitude = llabs(firstResponse);

    vector<int> value(n + 1);
    vector<char> known(n + 1, false);

    bool rootIsCenter = false;
    bool zeroCenterPath = false;
    bool nonzeroCenterPath = false;
    int commonSign = 0;
    long long leafOffset = 0;

    if (magnitude <= initialLeafWeight) {
        zeroCenterPath = true;

        long long mask = (firstResponse + initialLeafWeight) / 2;
        for (int j = 0; j < initialLeaves; ++j) {
            int u = 2 + j;
            value[u] = ((mask >> j) & 1LL) ? 1 : -1;
            known[u] = true;
        }
    } else if (magnitude <= centerWeight + 2 * initialLeafWeight) {
        rootIsCenter = true;
        commonSign = (firstResponse > 0 ? 1 : -1);
        value[1] = commonSign;
        known[1] = true;
        leafOffset = commonSign;

        long long encoded =
            firstResponse -
            static_cast<long long>(centerWeight + initialLeafWeight) *
                commonSign;
        long long mask = (encoded + initialLeafWeight) / 2;

        for (int j = 0; j < initialLeaves; ++j) {
            int u = 2 + j;
            value[u] = ((mask >> j) & 1LL) ? 1 : -1;
            known[u] = true;
        }
    } else {
        nonzeroCenterPath = true;
        commonSign = (firstResponse > 0 ? 1 : -1);

        long long reduced =
            (magnitude - (2LL * centerWeight + initialLeafWeight)) / 2;

        for (int j = 0; j < initialLeaves; ++j) {
            if ((reduced >> j) & 1LL) {
                int u = 2 + j;
                value[u] = commonSign;
                known[u] = true;
            }
        }

        toggle(1);
        value[1] = -commonSign;
        known[1] = true;
    }

    auto decode = [&](const vector<int>& nodes, long long offset) {
        for (int first = 0; first < (int)nodes.size();
             first += batchSize) {
            int count = min(batchSize, (int)nodes.size() - first);
            vector<int> query;
            query.reserve((1 << count) - 1);

            for (int j = 0; j < count; ++j) {
                for (int repetition = 0; repetition < (1 << j);
                     ++repetition) {
                    query.push_back(nodes[first + j]);
                }
            }

            long long weightSum = (1LL << count) - 1;
            long long response = ask(query);
            long long encoded = response - offset * weightSum;
            long long mask = (encoded + weightSum) / 2;

            for (int j = 0; j < count; ++j) {
                int u = nodes[first + j];
                value[u] = ((mask >> j) & 1LL) ? 1 : -1;
                known[u] = true;
            }
        }
    };

    vector<int> unknownLeaves;
    for (int u = 2; u <= n; ++u) {
        if (!known[u]) unknownLeaves.push_back(u);
    }

    int reserved = -1;

    if (nonzeroCenterPath) {
        bool alreadyKnowMatchingLeaf = false;
        for (int u = 2; u <= n; ++u) {
            if (known[u] && value[u] == commonSign) {
                alreadyKnowMatchingLeaf = true;
                break;
            }
        }

        if (!alreadyKnowMatchingLeaf && !unknownLeaves.empty() &&
            (int)unknownLeaves.size() % batchSize == 1) {
            reserved = unknownLeaves.back();
            unknownLeaves.pop_back();
        }
    }

    decode(unknownLeaves, leafOffset);

    if (reserved != -1) {
        bool foundMatchingLeaf = false;
        for (int u = 2; u <= n; ++u) {
            if (u != reserved && known[u] && value[u] == commonSign) {
                foundMatchingLeaf = true;
                break;
            }
        }

        if (!foundMatchingLeaf) {
            value[reserved] = commonSign;
        } else {
            value[reserved] = static_cast<int>(ask({reserved}));
        }
        known[reserved] = true;
    }

    if (zeroCenterPath) {
        bool allLeavesEqual = true;
        for (int u = 3; u <= n; ++u) {
            if (value[u] != value[2]) {
                allLeavesEqual = false;
                break;
            }
        }

        if (allLeavesEqual) {
            value[1] = -value[2];
        } else {
            toggle(1);
            value[1] = static_cast<int>(ask({1}) / 2);
        }
    }

    cout << '!';
    for (int u = 1; u <= n; ++u) {
        cout << ' ' << value[u];
    }
    cout << '\n' << flush;

    return 0;
}
