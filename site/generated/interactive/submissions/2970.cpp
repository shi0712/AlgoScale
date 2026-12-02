#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, k;
    if (!(cin >> n >> k)) return 0;

    // If memory can hold all elements, one pass is enough.
    if (k == n) {
        cout << "R\n"; cout.flush();
        int d = 0;
        for (int i = 1; i <= n; ++i) {
            cout << "? " << i << "\n"; cout.flush();
            string resp;
            cin >> resp;
            if (resp == "N") ++d;
            else if (resp != "Y") return 0;
        }
        cout << "! " << d << "\n"; cout.flush();
        return 0;
    }

    int s;
    if (k == 1) s = 1;
    else s = k / 2;

    vector<vector<int>> blocks;
    for (int i = 1; i <= n; i += s) {
        vector<int> blk;
        for (int j = i; j <= min(n, i + s - 1); ++j) blk.push_back(j);
        blocks.push_back(blk);
    }

    int m = blocks.size();
    vector<vector<int>> reps(m);

    // For s == 1 each block is a single element, so its representative is itself.
    if (s == 1) {
        for (int i = 0; i < m; ++i) {
            reps[i].push_back(blocks[i][0]);
        }
    } else {
        // Count distinct values inside each block and record first occurrences.
        for (int b = 0; b < m; ++b) {
            cout << "R\n"; cout.flush();
            for (int idx : blocks[b]) {
                cout << "? " << idx << "\n"; cout.flush();
                string resp;
                cin >> resp;
                if (resp == "Y") {
                    // duplicate inside the block
                } else if (resp == "N") {
                    reps[b].push_back(idx);
                } else {
                    return 0;
                }
            }
        }
    }

    int total = 0;
    // Process blocks in order. For each block, count how many of its
    // representatives do not appear in any earlier block.
    for (int i = 0; i < m; ++i) {
        vector<bool> seen(reps[i].size(), false);
        for (int j = 0; j < i; ++j) {
            cout << "R\n"; cout.flush();
            // Load all elements of block j into memory.
            for (int idx : blocks[j]) {
                cout << "? " << idx << "\n"; cout.flush();
                string resp;
                cin >> resp;
                if (resp != "Y" && resp != "N") return 0;
            }
            // Check every representative of block i against block j.
            for (int r = 0; r < (int)reps[i].size(); ++r) {
                int idx = reps[i][r];
                cout << "? " << idx << "\n"; cout.flush();
                string resp;
                cin >> resp;
                if (resp == "Y") {
                    seen[r] = true;
                } else if (resp == "N") {
                    // not in block j
                } else {
                    return 0;
                }
            }
        }
        for (bool v : seen) {
            if (!v) ++total;
        }
    }

    cout << "! " << total << "\n"; cout.flush();
    return 0;
}
