#include <bits/stdc++.h>
using namespace std;

static int n;

static string ask(const vector<int>& d) {
    cout << '?';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << d[i];
    }
    cout << '\n' << flush;

    string result;
    if (!(cin >> result)) exit(0);
    if (result == "-1") exit(0);
    if ((int)result.size() != n) exit(0);

    for (char c : result) {
        if (c != '0' && c != '1') exit(0);
    }
    return result;
}

struct Interval {
    int lo, hi;
    bool expanding;
    vector<int> vertices;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (n == 2) {
        cout << "!\n";
        cout << "1 2\n" << flush;
        return 0;
    }

    vector<int> depth(n + 1, -1);
    vector<vector<int>> layer(n + 1);
    vector<char> knownLayer(n + 1, false);

    depth[1] = 0;
    layer[0].push_back(1);
    knownLayer[0] = true;

    vector<Interval> intervals(1);
    intervals[0].lo = 1;
    intervals[0].hi = n - 1;
    intervals[0].expanding = true;
    for (int v = 2; v <= n; ++v) {
        intervals[0].vertices.push_back(v);
    }

    while (true) {
        vector<Interval> unresolved;

        for (auto& in : intervals) {
            in.hi = min(in.hi, in.lo + (int)in.vertices.size() - 1);

            if (in.lo == in.hi) {
                knownLayer[in.lo] = true;
                for (int v : in.vertices) {
                    depth[v] = in.lo;
                    layer[in.lo].push_back(v);
                }
            } else {
                unresolved.push_back(move(in));
            }
        }

        intervals.swap(unresolved);
        if (intervals.empty()) break;

        sort(intervals.begin(), intervals.end(),
             [](const Interval& a, const Interval& b) {
                 return a.lo < b.lo;
             });

        struct Test {
            int intervalIndex;
            int anchorDepth;
            int threshold;
            int lo, hi;
        };

        set<int> lowerBounds;
        for (const auto& in : intervals) {
            lowerBounds.insert(in.lo);
        }

        vector<Test> tests;

        for (int i = 0; i < (int)intervals.size(); ++i) {
            const Interval& in = intervals[i];
            if (!knownLayer[in.lo - 1]) continue;

            int threshold;

            if (lowerBounds.count(in.hi + 1)) {
                threshold = in.hi - 1;
            } else if (in.expanding) {
                threshold = max(in.lo, 2 * in.lo - 2);
            } else {
                threshold = (in.lo + in.hi) / 2;
            }

            threshold = max(threshold, in.lo);
            threshold = min(threshold, in.hi - 1);

            tests.push_back({
                i,
                in.lo - 1,
                threshold,
                in.lo,
                in.hi
            });
        }

        if (tests.empty()) {
            const Interval& in = intervals[0];
            int threshold;

            if (in.expanding) {
                threshold = max(in.lo, 2 * in.lo - 2);
            } else {
                threshold = (in.lo + in.hi) / 2;
            }

            threshold = max(threshold, in.lo);
            threshold = min(threshold, in.hi - 1);

            tests.push_back({
                0,
                0,
                threshold,
                in.lo,
                in.hi
            });
        }

        vector<vector<int>> groups;
        multiset<pair<int, int>> groupEnds;

        for (int i = 0; i < (int)tests.size(); ++i) {
            int startLimit =
                2 * tests[i].anchorDepth - tests[i].threshold;

            auto it = groupEnds.lower_bound({startLimit, INT_MIN});
            int groupId;

            if (it == groupEnds.begin()) {
                groupId = (int)groups.size();
                groups.push_back({});
            } else {
                --it;
                groupId = it->second;
                groupEnds.erase(it);
            }

            groups[groupId].push_back(i);
            groupEnds.insert({tests[i].hi, groupId});
        }

        int intervalCount = intervals.size();
        vector<char> tested(intervalCount, false);
        vector<int> splitAt(intervalCount, -1);
        vector<vector<int>> upper(intervalCount), lower(intervalCount);

        for (const auto& group : groups) {
            vector<int> d(n + 1, 0);

            for (int testIndex : group) {
                const Test& test = tests[testIndex];
                int radius = test.threshold - test.anchorDepth;

                for (int u : layer[test.anchorDepth]) {
                    d[u] = radius;
                }
            }

            string result = ask(d);

            for (int testIndex : group) {
                const Test& test = tests[testIndex];
                int idx = test.intervalIndex;

                tested[idx] = true;
                splitAt[idx] = test.threshold;

                for (int v : intervals[idx].vertices) {
                    if (result[v - 1] == '1') {
                        upper[idx].push_back(v);
                    } else {
                        lower[idx].push_back(v);
                    }
                }
            }
        }

        vector<Interval> nextIntervals;

        for (int i = 0; i < intervalCount; ++i) {
            if (!tested[i]) {
                nextIntervals.push_back(move(intervals[i]));
                continue;
            }

            int middle = splitAt[i];

            if (!upper[i].empty()) {
                nextIntervals.push_back({
                    intervals[i].lo,
                    middle,
                    false,
                    move(upper[i])
                });
            }

            if (!lower[i].empty()) {
                nextIntervals.push_back({
                    middle + 1,
                    intervals[i].hi,
                    intervals[i].expanding,
                    move(lower[i])
                });
            }
        }

        intervals.swap(nextIntervals);
    }

    int maxDepth = 0;
    for (int v = 1; v <= n; ++v) {
        maxDepth = max(maxDepth, depth[v]);
    }

    vector<int> indexInLayer(n + 1, 0);
    for (int d = 0; d <= maxDepth; ++d) {
        for (int i = 0; i < (int)layer[d].size(); ++i) {
            indexInLayer[layer[d][i]] = i;
        }
    }

    auto bitsNeeded = [](int size) {
        int bits = 0;
        while ((1 << bits) < size) ++bits;
        return bits;
    };

    vector<int> requiredBits(maxDepth, 0);
    for (int d = 0; d < maxDepth; ++d) {
        requiredBits[d] = bitsNeeded((int)layer[d].size());
    }

    int queryCount = 0;

    for (int d = 0; d < maxDepth; ++d) {
        queryCount = max(queryCount, requiredBits[d]);
    }

    for (int d = 0; d + 2 < maxDepth; ++d) {
        queryCount = max(
            queryCount,
            requiredBits[d] + requiredBits[d + 2]
        );
    }

    vector<int> parentCode(n + 1, 0);

    for (int q = 0; q < queryCount; ++q) {
        vector<int> d(n + 1, 0);
        vector<int> bitUsed(maxDepth, -1);

        for (int level = 0; level < maxDepth; ++level) {
            int bits = requiredBits[level];
            if (bits == 0) continue;

            int bit = -1;

            if (((level / 2) & 1) == 0) {
                if (q < bits) bit = q;
            } else {
                int firstQuery = queryCount - bits;
                if (q >= firstQuery) bit = q - firstQuery;
            }

            if (bit == -1) continue;
            bitUsed[level] = bit;

            for (int u : layer[level]) {
                if ((indexInLayer[u] >> bit) & 1) {
                    d[u] = 1;
                }
            }
        }

        string result = ask(d);

        for (int level = 0; level < maxDepth; ++level) {
            int bit = bitUsed[level];
            if (bit == -1) continue;

            for (int v : layer[level + 1]) {
                if (result[v - 1] == '1') {
                    parentCode[v] |= 1 << bit;
                }
            }
        }
    }

    vector<int> parent(n + 1, 0);

    for (int level = 1; level <= maxDepth; ++level) {
        if (layer[level - 1].size() == 1) {
            for (int v : layer[level]) {
                parent[v] = layer[level - 1][0];
            }
        } else {
            for (int v : layer[level]) {
                int code = parentCode[v];
                if (code < 0 || code >= (int)layer[level - 1].size()) {
                    exit(0);
                }
                parent[v] = layer[level - 1][code];
            }
        }
    }

    cout << "!\n";
    for (int v = 2; v <= n; ++v) {
        cout << v << ' ' << parent[v] << '\n';
    }
    cout << flush;

    return 0;
}
