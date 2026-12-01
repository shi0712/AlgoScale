#include <bits/stdc++.h>
using namespace std;

struct DecisionTree {
    struct Node {
        int greaterChild = -1;
        int lessChild = -1;
        int candidate = -1;
        unsigned char a = 0;
        unsigned char b = 0;
    };

    int length;
    int labels;
    int candidateCount;
    vector<unsigned char> ranks;
    vector<Node> nodes;

    DecisionTree(int len, bool unknownInitialOrder)
        : length(len), labels(len + 2) {
        int powerOfThree = 1;
        for (int i = 0; i < length; ++i) powerOfThree *= 3;

        candidateCount = powerOfThree * (unknownInitialOrder ? 2 : 1);
        ranks.resize(static_cast<size_t>(candidateCount) * labels);

        for (int id = 0; id < candidateCount; ++id) {
            int initialVariant = unknownInitialOrder ? id / powerOfThree : 0;
            int code = unknownInitialOrder ? id % powerOfThree : id;

            vector<int> active;
            if (initialVariant == 0) {
                active = {0, 1};
            } else {
                active = {1, 0};
            }

            vector<int> descending;
            descending.reserve(labels);

            for (int step = 0; step < length; ++step) {
                int insertionRank = code % 3;
                code /= 3;

                int newLabel = step + 2;
                active.insert(active.begin() + insertionRank, newLabel);

                descending.push_back(active.front());
                active.erase(active.begin());
            }

            descending.push_back(active[0]);
            descending.push_back(active[1]);

            for (int rank = 0; rank < labels; ++rank) {
                ranks[static_cast<size_t>(id) * labels +
                      descending[rank]] = static_cast<unsigned char>(rank);
            }
        }

        vector<int> candidates(candidateCount);
        iota(candidates.begin(), candidates.end(), 0);

        nodes.reserve(2 * candidateCount);
        build(candidates);
    }

    int build(const vector<int>& candidates) {
        int nodeIndex = static_cast<int>(nodes.size());
        nodes.push_back(Node());

        if (candidates.size() == 1) {
            nodes[nodeIndex].candidate = candidates[0];
            return nodeIndex;
        }

        int bestA = -1;
        int bestB = -1;
        int bestScore = -1;

        for (int a = 0; a < labels; ++a) {
            for (int b = a + 1; b < labels; ++b) {
                int greaterCount = 0;

                for (int id : candidates) {
                    greaterCount +=
                        ranks[static_cast<size_t>(id) * labels + a] <
                        ranks[static_cast<size_t>(id) * labels + b];
                }

                int score = min(
                    greaterCount,
                    static_cast<int>(candidates.size()) - greaterCount
                );

                if (score > bestScore) {
                    bestScore = score;
                    bestA = a;
                    bestB = b;
                }
            }
        }

        if (bestScore <= 0) exit(0);

        vector<int> greaterCandidates;
        vector<int> lessCandidates;
        greaterCandidates.reserve(candidates.size());
        lessCandidates.reserve(candidates.size());

        for (int id : candidates) {
            if (ranks[static_cast<size_t>(id) * labels + bestA] <
                ranks[static_cast<size_t>(id) * labels + bestB]) {
                greaterCandidates.push_back(id);
            } else {
                lessCandidates.push_back(id);
            }
        }

        nodes[nodeIndex].a = static_cast<unsigned char>(bestA);
        nodes[nodeIndex].b = static_cast<unsigned char>(bestB);
        nodes[nodeIndex].greaterChild = build(greaterCandidates);
        nodes[nodeIndex].lessChild = build(lessCandidates);

        return nodeIndex;
    }

    vector<int> descendingOrder(int candidate) const {
        vector<int> order(labels);

        for (int label = 0; label < labels; ++label) {
            order[ranks[static_cast<size_t>(candidate) * labels + label]] =
                label;
        }

        return order;
    }
};

static bool askGreater(int i, int j) {
    cout << "? " << i << ' ' << j << '\n' << flush;

    string response;
    if (!(cin >> response)) exit(0);
    if (response == "-1") exit(0);
    if (response == ">") return true;
    if (response == "<") return false;

    exit(0);
}

static int identifyCandidate(
    const DecisionTree& tree,
    const vector<int>& physicalPosition
) {
    int node = 0;

    while (tree.nodes[node].candidate == -1) {
        const auto& current = tree.nodes[node];

        bool greater = askGreater(
            physicalPosition[current.a],
            physicalPosition[current.b]
        );

        node = greater
            ? current.greaterChild
            : current.lessChild;
    }

    return tree.nodes[node].candidate;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> answer(n + 1);

    if (n == 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    constexpr int BLOCK_SIZE = 9;

    int firstLength = min(BLOCK_SIZE, n - 2);
    DecisionTree firstTree(firstLength, true);

    vector<int> mapping(firstLength + 2);
    mapping[0] = n - 1;
    mapping[1] = n;

    for (int i = 0; i < firstLength; ++i) {
        mapping[i + 2] = n - 2 - i;
    }

    int candidate = identifyCandidate(firstTree, mapping);
    vector<int> order = firstTree.descendingOrder(candidate);

    int currentValue = n;

    for (int i = 0; i < firstLength; ++i) {
        answer[mapping[order[i]]] = currentValue--;
    }

    array<int, 2> active = {
        mapping[order[firstLength]],
        mapping[order[firstLength + 1]]
    };

    int nextPosition = n - 2 - firstLength;
    map<int, unique_ptr<DecisionTree>> fixedTrees;

    while (nextPosition >= 1) {
        int length = min(BLOCK_SIZE, nextPosition);

        if (!fixedTrees.count(length)) {
            fixedTrees[length] =
                make_unique<DecisionTree>(length, false);
        }

        const DecisionTree& tree = *fixedTrees[length];

        vector<int> blockMapping(length + 2);
        blockMapping[0] = active[0];
        blockMapping[1] = active[1];

        for (int i = 0; i < length; ++i) {
            blockMapping[i + 2] = nextPosition - i;
        }

        int blockCandidate = identifyCandidate(tree, blockMapping);
        vector<int> blockOrder =
            tree.descendingOrder(blockCandidate);

        for (int i = 0; i < length; ++i) {
            answer[blockMapping[blockOrder[i]]] = currentValue--;
        }

        active = {
            blockMapping[blockOrder[length]],
            blockMapping[blockOrder[length + 1]]
        };

        nextPosition -= length;
    }

    answer[active[0]] = currentValue--;
    answer[active[1]] = currentValue--;

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << answer[i];
    }
    cout << '\n' << flush;

    return 0;
}
