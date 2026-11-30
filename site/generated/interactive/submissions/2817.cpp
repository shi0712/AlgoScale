#include <bits/stdc++.h>
using namespace std;

int n;

int ask(int p) {
    cout << "? " << p << '\n';
    cout.flush();
    int res;
    cin >> res;
    if (res == -1) exit(0);
    return res;
}

void finish() {
    cout << "!" << '\n';
    cout.flush();
    exit(0);
}

// Merges cluster 'a' into cluster 'b'.
// Assumes 'a' and 'b' are the only two clusters (all other dials have been merged into them).
// This is true at the top level of recursion.
void merge_clusters(vector<int>& a, vector<int>& b) {
    // We shift cluster 'a' until it matches cluster 'b'.
    // Since there are only two clusters, the first time the first dial of a shift gives 1,
    // it means 'a' has matched 'b'. We then complete the shift and combine.
    while (true) {
        for (size_t i = 0; i < a.size(); ++i) {
            int res = ask(a[i]);
            // If this is the first dial of the shift and we get 1, merge happened.
            if (i == 0 && res == 1) {
                // Complete the shift for the rest of cluster 'a'
                for (size_t j = 1; j < a.size(); ++j) {
                    ask(a[j]); // responses will be 1 (matching b or already shifted part of a)
                }
                // Merge clusters
                b.insert(b.end(), a.begin(), a.end());
                a.clear();
                return;
            }
            // If i > 0 and we are in a shift that didn't merge, we just continue.
            // If i == 0 and res == 0, the shift completed without matching; continue shifting.
        }
    }
}

// Recursively makes all dials in 'dials' equal.
// After the call, all dials in 'dials' will have the same value (a single cluster).
void solve(vector<int>& dials) {
    if (dials.size() == 1) return;
    int mid = dials.size() / 2;
    vector<int> left(dials.begin(), dials.begin() + mid);
    vector<int> right(dials.begin() + mid, dials.end());

    solve(left);
    solve(right);

    // Merge the two resulting clusters.
    // To keep operations low, merge the smaller cluster into the larger one.
    if (left.size() < right.size()) {
        merge_clusters(left, right);
        dials.swap(right);
    } else {
        merge_clusters(right, left);
        dials.swap(left);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    vector<int> dials(n);
    iota(dials.begin(), dials.end(), 1);
    solve(dials);
    finish();
    return 0;
}
