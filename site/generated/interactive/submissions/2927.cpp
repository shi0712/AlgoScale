#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    const int m = n - 1;

    auto ask = [&](int v, const string& b) -> int {
        cout << "? " << v << ' ' << b << endl;
        int response;
        if (!(cin >> response) || response < 0) exit(0);
        return response;
    };

    // x[i] is the bit that directs edge i towards vertex 1.
    vector<int> x(m, 0);
    const string zero(m, '0');
    const int zeroResponse = ask(1, zero);
    const int totalOnes = m - zeroResponse;

    struct Segment {
        int left, right, ones;
    };

    vector<Segment> stack;
    stack.push_back({0, m, totalOnes});

    while (!stack.empty()) {
        Segment current = stack.back();
        stack.pop_back();

        const int length = current.right - current.left;
        if (current.ones == 0) continue;

        if (current.ones == length) {
            for (int i = current.left; i < current.right; ++i) {
                x[i] = 1;
            }
            continue;
        }

        const int middle = (current.left + current.right) / 2;
        const int leftLength = middle - current.left;

        string query(m, '0');
        for (int i = current.left; i < middle; ++i) {
            query[i] = '1';
        }

        const int response = ask(1, query);
        const int leftOnes =
            (response - m + leftLength + totalOnes) / 2;
        const int rightOnes = current.ones - leftOnes;

        stack.push_back({middle, current.right, rightOnes});
        stack.push_back({current.left, middle, leftOnes});
    }

    string base(m, '0');
    for (int i = 0; i < m; ++i) {
        base[i] = char('0' + x[i]);
    }

    if (n == 2) {
        if (x[0] == 1) {
            cout << "! 2 1" << endl;
        } else {
            cout << "! 1 2" << endl;
        }
        return 0;
    }

    // Querying vertex v with base gives m - depth[v].
    vector<int> depth(n + 1, 0);
    int maximumDepth = 0;

    for (int v = 2; v <= n; ++v) {
        const int response = ask(v, base);
        depth[v] = m - response;
        maximumDepth = max(maximumDepth, depth[v]);
    }

    vector<vector<int>> levels(maximumDepth + 1);
    for (int v = 2; v <= n; ++v) {
        levels[depth[v]].push_back(v);
    }

    vector<int> parent(n + 1, 0);
    vector<int> incomingEdge(n + 1, -1);

    vector<int> unusedEdges(m);
    iota(unusedEdges.begin(), unusedEdges.end(), 0);

    auto intersectionQuery =
        [&](int v, const vector<int>& selectedEdges) -> int {
            string query = base;
            for (int edge : selectedEdges) {
                query[edge] = (query[edge] == '0' ? '1' : '0');
            }

            const int response = ask(v, query);
            return (response - m
                    + static_cast<int>(selectedEdges.size())
                    + depth[v]) / 2;
        };

    auto prefix = [](const vector<int>& values, int count) {
        return vector<int>(values.begin(), values.begin() + count);
    };

    auto suffix = [](const vector<int>& values, int count) {
        return vector<int>(values.begin() + count, values.end());
    };

    for (int d = 1; d <= maximumDepth; ++d) {
        vector<int> allParents;
        if (d == 1) {
            allParents.push_back(1);
        } else {
            allParents = levels[d - 1];
        }

        for (int v : levels[d]) {
            vector<int> possibleParents = allParents;
            vector<int> possibleEdges = unusedEdges;

            // Simultaneously halve both candidate sets. A result of 0 or 2
            // determines both halves in one query. A result of 1 needs one
            // additional query to distinguish the two opposite combinations.
            while (possibleParents.size() > 1 &&
                   possibleEdges.size() > 1) {
                const int parentHalf =
                    static_cast<int>(possibleParents.size()) / 2;
                const int edgeHalf =
                    static_cast<int>(possibleEdges.size()) / 2;

                vector<int> selected;
                selected.reserve(parentHalf + edgeHalf);

                for (int i = 0; i < parentHalf; ++i) {
                    selected.push_back(
                        incomingEdge[possibleParents[i]]
                    );
                }
                for (int i = 0; i < edgeHalf; ++i) {
                    selected.push_back(possibleEdges[i]);
                }

                const int value = intersectionQuery(v, selected);

                if (value == 0) {
                    possibleParents =
                        suffix(possibleParents, parentHalf);
                    possibleEdges =
                        suffix(possibleEdges, edgeHalf);
                } else if (value == 2) {
                    possibleParents =
                        prefix(possibleParents, parentHalf);
                    possibleEdges =
                        prefix(possibleEdges, edgeHalf);
                } else if (value == 1) {
                    vector<int> selectedParents;
                    selectedParents.reserve(parentHalf);
                    for (int i = 0; i < parentHalf; ++i) {
                        selectedParents.push_back(
                            incomingEdge[possibleParents[i]]
                        );
                    }

                    const int parentIsSelected =
                        intersectionQuery(v, selectedParents);

                    if (parentIsSelected == 1) {
                        possibleParents =
                            prefix(possibleParents, parentHalf);
                        possibleEdges =
                            suffix(possibleEdges, edgeHalf);
                    } else {
                        possibleParents =
                            suffix(possibleParents, parentHalf);
                        possibleEdges =
                            prefix(possibleEdges, edgeHalf);
                    }
                } else {
                    return 0;
                }
            }

            while (possibleParents.size() > 1) {
                const int half =
                    static_cast<int>(possibleParents.size()) / 2;

                vector<int> selected;
                selected.reserve(half);
                for (int i = 0; i < half; ++i) {
                    selected.push_back(
                        incomingEdge[possibleParents[i]]
                    );
                }

                const int value = intersectionQuery(v, selected);
                if (value == 1) {
                    possibleParents =
                        prefix(possibleParents, half);
                } else if (value == 0) {
                    possibleParents =
                        suffix(possibleParents, half);
                } else {
                    return 0;
                }
            }

            while (possibleEdges.size() > 1) {
                const int half =
                    static_cast<int>(possibleEdges.size()) / 2;

                vector<int> selected =
                    prefix(possibleEdges, half);
                const int value = intersectionQuery(v, selected);

                if (value == 1) {
                    possibleEdges =
                        prefix(possibleEdges, half);
                } else if (value == 0) {
                    possibleEdges =
                        suffix(possibleEdges, half);
                } else {
                    return 0;
                }
            }

            parent[v] = possibleParents[0];
            incomingEdge[v] = possibleEdges[0];

            auto it = find(
                unusedEdges.begin(),
                unusedEdges.end(),
                incomingEdge[v]
            );
            unusedEdges.erase(it);
        }
    }

    vector<int> s(m), f(m);

    for (int v = 2; v <= n; ++v) {
        const int edge = incomingEdge[v];
        const int p = parent[v];

        if (x[edge] == 1) {
            s[edge] = v;
            f[edge] = p;
        } else {
            s[edge] = p;
            f[edge] = v;
        }
    }

    cout << '!';
    for (int i = 0; i < m; ++i) {
        cout << ' ' << s[i] << ' ' << f[i];
    }
    cout << endl;

    return 0;
}
