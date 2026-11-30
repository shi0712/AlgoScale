#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int M;
    if (!(cin >> M)) return 0;

    vector<int> candidates(M);
    iota(candidates.begin(), candidates.end(), 0);
    vector<pair<int, int>> insertions; // (leaf, value)
    int next_val = 0;

    while (!candidates.empty()) {
        vector<int> next_candidates;
        bool any_success = false;
        for (int u : candidates) {
            cout << "? 1 " << u << " " << next_val << "\n";
            cout.flush();
            int resp;
            cin >> resp;
            if (resp == -1) return 0;
            if (resp == 1) {
                insertions.emplace_back(u, next_val);
                next_val++;
                any_success = true;
                next_candidates.push_back(u);
            } else { // resp == 0
                // leaf u is occupied, do not keep it for next round
            }
        }
        candidates.swap(next_candidates);
        if (!any_success) break; // no successful insertion in this pass (should not happen if candidates not empty)
    }

    int N = insertions.size();

    // Collect the final sequence
    cout << "? 2\n";
    cout.flush();
    int s;
    cin >> s;
    if (s == -1) return 0;
    vector<int> S(s);
    for (int i = 0; i < s; i++) cin >> S[i];

    // Determine which values are the hidden leaves (last insertion at each leaf)
    vector<int> max_val(M, -1);
    for (auto [leaf, val] : insertions) {
        max_val[leaf] = max(max_val[leaf], val);
    }
    vector<bool> is_leaf(N, false);
    for (int u = 0; u < M; u++) {
        is_leaf[max_val[u]] = true;
    }

    // Reconstruct tree from preorder S using stack
    vector<int> parent_val(N, -2);
    vector<pair<int, int>> st; // (node, last_child_val)
    for (int x : S) {
        while (!st.empty() && x < st.back().second) {
            st.pop_back();
        }
        if (!st.empty()) {
            parent_val[x] = st.back().first;
            st.back().second = x;
        } else {
            parent_val[x] = -1;
        }
        if (!is_leaf[x]) {
            st.emplace_back(x, -1);
        }
    }

    // Find root (should be value 0)
    int root = -1;
    for (int i = 0; i < N; i++) {
        if (parent_val[i] == -1) {
            root = i;
            break;
        }
    }

    // Relabel nodes to satisfy output requirements
    vector<int> new_label(N, -1);
    for (int u = 0; u < M; u++) {
        new_label[max_val[u]] = u; // hidden leaves keep their labels
    }
    new_label[root] = N - 1; // root becomes N-1
    int next_internal = M;
    for (int v = 0; v < N; v++) {
        if (new_label[v] == -1) {
            new_label[v] = next_internal++;
        }
    }

    // Build parent array for output
    vector<int> ans(N - 1, -1);
    for (int v = 0; v < N; v++) {
        if (v == root) continue;
        ans[new_label[v]] = new_label[parent_val[v]];
    }

    // Output final answer
    cout << "! " << N;
    for (int x : ans) cout << " " << x;
    cout << "\n";
    cout.flush();

    return 0;
}
