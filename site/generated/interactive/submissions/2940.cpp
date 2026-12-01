#include <bits/stdc++.h>
using namespace std;

[[noreturn]] void terminate_now() {
    exit(0);
}

int fill_leaf(int leaf, int value) {
    int successful = 0;

    while (true) {
        cout << "? 1 " << leaf << ' ' << value << endl;

        int response;
        if (!(cin >> response) || response == -1) terminate_now();
        if (response == 0) break;
        if (response != 1) terminate_now();

        ++successful;
    }

    return successful;
}

vector<int> collect_balls() {
    cout << "? 2" << endl;

    int size;
    if (!(cin >> size) || size == -1) terminate_now();
    if (size < 0) terminate_now();

    vector<int> sequence(size);
    for (int &value : sequence) {
        if (!(cin >> value)) terminate_now();
    }

    return sequence;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int M;
    if (!(cin >> M) || M == -1) return 0;

    vector<int> opening_count(M, 0);
    for (int leaf = 0; leaf < M; ++leaf) {
        int value = (M >= 3 ? leaf : 0);
        opening_count[leaf] = fill_leaf(leaf, value);
    }

    vector<int> first_sequence = collect_balls();
    int N = static_cast<int>(first_sequence.size());

    if (N < M + 1 ||
        accumulate(opening_count.begin(), opening_count.end(), 0) != N) {
        terminate_now();
    }

    vector<int> leaf_order;
    leaf_order.reserve(M);

    if (M <= 2) {
        for (int leaf = 0; leaf < M; ++leaf) {
            leaf_order.push_back(leaf);
        }
    } else {
        vector<bool> seen(M, false);

        for (int value : first_sequence) {
            if (value < 0 || value >= M) terminate_now();

            if (!seen[value]) {
                seen[value] = true;
                leaf_order.push_back(value);
            }
        }

        if (static_cast<int>(leaf_order.size()) != M) terminate_now();
    }

    vector<int> position(M, -1);
    for (int i = 0; i < M; ++i) {
        position[leaf_order[i]] = i;
    }

    vector<int> opens(M, 0), closes(M, 0);
    for (int leaf = 0; leaf < M; ++leaf) {
        opens[position[leaf]] = opening_count[leaf];
    }

    if (M == 1) {
        closes[0] = opens[0];
    } else {
        vector<int> closing_count(M, 0);

        for (int i = M - 1; i >= 0; --i) {
            int leaf = leaf_order[i];
            closing_count[leaf] = fill_leaf(leaf, 0);
        }

        vector<int> second_sequence = collect_balls();
        if (static_cast<int>(second_sequence.size()) != N ||
            accumulate(closing_count.begin(), closing_count.end(), 0) != N) {
            terminate_now();
        }

        for (int leaf = 0; leaf < M; ++leaf) {
            closes[position[leaf]] = closing_count[leaf];
        }
    }

    vector<int> parent_node;
    parent_node.reserve(N);

    vector<int> stack;
    stack.reserve(N);

    vector<int> leaf_node(M, -1);

    for (int i = 0; i < M; ++i) {
        if (opens[i] <= 0 || closes[i] <= 0) terminate_now();

        for (int j = 0; j < opens[i]; ++j) {
            int id = static_cast<int>(parent_node.size());
            int parent = stack.empty() ? -1 : stack.back();

            parent_node.push_back(parent);
            stack.push_back(id);
        }

        leaf_node[leaf_order[i]] = stack.back();

        if (closes[i] > static_cast<int>(stack.size())) terminate_now();
        for (int j = 0; j < closes[i]; ++j) {
            stack.pop_back();
        }
    }

    if (!stack.empty() || static_cast<int>(parent_node.size()) != N) {
        terminate_now();
    }

    int root_node = -1;
    for (int node = 0; node < N; ++node) {
        if (parent_node[node] == -1) {
            if (root_node != -1) terminate_now();
            root_node = node;
        }
    }

    if (root_node == -1) terminate_now();

    vector<int> label(N, -1);
    label[root_node] = N - 1;

    for (int leaf = 0; leaf < M; ++leaf) {
        if (leaf_node[leaf] < 0 || leaf_node[leaf] == root_node ||
            label[leaf_node[leaf]] != -1) {
            terminate_now();
        }
        label[leaf_node[leaf]] = leaf;
    }

    int next_internal_label = M;
    for (int node = 0; node < N; ++node) {
        if (label[node] == -1) {
            if (next_internal_label >= N - 1) terminate_now();
            label[node] = next_internal_label++;
        }
    }

    if (next_internal_label != N - 1) terminate_now();

    vector<int> answer(N - 1, -1);

    for (int node = 0; node < N; ++node) {
        if (node == root_node) continue;

        int parent = parent_node[node];
        if (parent < 0) terminate_now();

        int child_label = label[node];
        int parent_label = label[parent];

        if (child_label < 0 || child_label >= N - 1 ||
            parent_label < 0 || parent_label >= N) {
            terminate_now();
        }

        answer[child_label] = parent_label;
    }

    for (int parent : answer) {
        if (parent < 0) terminate_now();
    }

    cout << "! " << N;
    for (int parent : answer) {
        cout << ' ' << parent;
    }
    cout << endl;

    return 0;
}
