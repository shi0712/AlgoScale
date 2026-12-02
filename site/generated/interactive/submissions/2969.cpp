#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int M;
    cin >> M;

    // Phase 1: probe with value 0 until every leaf fails (all vertices occupied)
    vector<int> attempts;
    vector<bool> success;
    vector<int> freeLeaves;
    for (int i = 0; i < M; ++i) freeLeaves.push_back(i);

    while (!freeLeaves.empty()) {
        int U = freeLeaves[0];
        cout << "? 1 " << U << " 0" << endl;
        int resp;
        cin >> resp;
        if (resp == -1) return 0;
        attempts.push_back(U);
        if (resp == 1) {
            success.push_back(true);
        } else {
            success.push_back(false);
            freeLeaves.erase(freeLeaves.begin());
        }
    }

    int N = 0;
    for (bool s : success) if (s) ++N;

    // Clear the machine with a collection
    cout << "? 2" << endl;
    int s;
    cin >> s;
    if (s == -1) return 0;
    for (int i = 0; i < s; ++i) {
        int dummy;
        cin >> dummy;
    }

    // Phase 2: repeat the same sequence, assign unique decreasing values to successes
    vector<int> leafForValue(N, -1);
    int nextVal = N - 1;
    for (int i = 0; i < (int)attempts.size(); ++i) {
        int U = attempts[i];
        if (success[i]) {
            int val = nextVal--;
            leafForValue[val] = U;
            cout << "? 1 " << U << " " << val << endl;
            int resp;
            cin >> resp;
            if (resp == -1) return 0;
        } else {
            cout << "? 1 " << U << " 0" << endl;
            int resp;
            cin >> resp;
            if (resp == -1) return 0;
        }
    }

    // Final collection
    cout << "? 2" << endl;
    cin >> s;
    if (s == -1) return 0;
    vector<int> seq(s);
    for (int i = 0; i < s; ++i) {
        cin >> seq[i];
    }

    // Reconstruct the tree from the preorder sequence
    vector<int> parent(N, -1);
    stack<int> st;
    for (int v : seq) {
        int t = N - v;
        while (!st.empty() && (N - st.top()) > t) {
            st.pop();
        }
        if (!st.empty()) {
            parent[v] = st.top();
        }
        st.push(v);
    }

    vector<bool> hasChild(N, false);
    for (int v = 0; v < N; ++v) {
        if (parent[v] != -1) hasChild[parent[v]] = true;
    }

    vector<int> label(N, -1);
    // Leaves keep their hidden labels
    for (int v = 0; v < N; ++v) {
        if (!hasChild[v]) {
            label[v] = leafForValue[v];
        }
    }

    // Root gets N-1
    int rootVal = -1;
    for (int v = 0; v < N; ++v) {
        if (parent[v] == -1) rootVal = v;
    }
    label[rootVal] = N - 1;

    // Other internal nodes get M .. N-2
    int nextInternal = M;
    for (int v = 0; v < N; ++v) {
        if (label[v] == -1) {
            label[v] = nextInternal++;
        }
    }

    // Build the parent array R
    vector<int> R(N, -1);
    for (int v = 0; v < N; ++v) {
        if (parent[v] != -1) {
            R[label[v]] = label[parent[v]];
        }
    }

    // Output the answer
    cout << "! " << N;
    for (int i = 0; i < N - 1; ++i) {
        cout << " " << R[i];
    }
    cout << endl;

    return 0;
}
