#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N, K;
    if (!(cin >> N >> K)) return 0;

    if (K == N) {
        cout << '!';
        for (int i = 1; i <= N; ++i) cout << ' ' << i;
        cout << '\n' << flush;
        return 0;
    }

    const bool findWeakest = (N - K < K);
    const int need = findWeakest ? N - K : K;

    auto compareApplicants = [&](int a, int b) -> int {
        cout << "? " << a << ' ' << b << '\n' << flush;

        int winner;
        if (!(cin >> winner)) exit(0);
        if (winner == -1 || (winner != a && winner != b)) exit(0);

        if (!findWeakest) return winner;
        return winner == a ? b : a;
    };

    vector<int> leftChild(2 * N, -1);
    vector<int> rightChild(2 * N, -1);
    vector<int> parent(2 * N, -1);
    vector<int> value(2 * N, 0);

    for (int i = 0; i < N; ++i) value[i] = i + 1;

    int nodeCount = N;

    function<int(int, int)> build = [&](int left, int right) -> int {
        if (right - left == 1) return left;

        int middle = left + (right - left) / 2;
        int leftRoot = build(left, middle);
        int rightRoot = build(middle, right);

        int node = nodeCount++;
        leftChild[node] = leftRoot;
        rightChild[node] = rightRoot;
        parent[leftRoot] = node;
        parent[rightRoot] = node;
        return node;
    };

    int root = build(0, N);

    for (int node = N; node < nodeCount; ++node) {
        value[node] = compareApplicants(
            value[leftChild[node]],
            value[rightChild[node]]
        );
    }

    vector<int> selected;
    selected.reserve(need);

    for (int count = 0; count < need; ++count) {
        int applicant = value[root];
        selected.push_back(applicant);

        if (count + 1 == need) break;

        int node = applicant - 1;
        value[node] = 0;

        for (int p = parent[node]; p != -1; p = parent[p]) {
            int a = value[leftChild[p]];
            int b = value[rightChild[p]];

            if (a == 0) {
                value[p] = b;
            } else if (b == 0) {
                value[p] = a;
            } else {
                value[p] = compareApplicants(a, b);
            }
        }
    }

    cout << '!';

    if (!findWeakest) {
        for (int applicant : selected) cout << ' ' << applicant;
    } else {
        vector<bool> excluded(N + 1, false);
        for (int applicant : selected) excluded[applicant] = true;

        for (int applicant = 1; applicant <= N; ++applicant) {
            if (!excluded[applicant]) cout << ' ' << applicant;
        }
    }

    cout << '\n' << flush;
    return 0;
}
