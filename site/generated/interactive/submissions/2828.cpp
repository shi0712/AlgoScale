#include <bits/stdc++.h>
using namespace std;

int n, k;
string resp;

bool ask(int c) {
    cout << "? " << c << endl;
    if (!(cin >> resp)) {
        exit(0); // judge closed stream
    }
    if (resp == "E") exit(0); // error
    return resp == "Y";
}

void reset() {
    cout << "R" << endl;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    if (!(cin >> n >> k)) return 0;
    
    // Special handling for k = 1
    if (k == 1) {
        vector<int> reps;
        for (int i = 1; i <= n; ++i) {
            bool found = false;
            for (int r : reps) {
                reset();
                ask(r);
                if (ask(i)) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                reps.push_back(i);
            }
        }
        cout << "! " << reps.size() << endl;
        return 0;
    }
    
    int B = k / 2; // block size
    vector<vector<int>> blocks;
    for (int i = 1; i <= n; i += B) {
        vector<int> block;
        for (int j = i; j <= min(n, i + B - 1); ++j) {
            block.push_back(j);
        }
        blocks.push_back(block);
    }
    int M = blocks.size();
    
    vector<vector<int>> reps(M);
    // Find distinct representatives within each block
    for (int i = 0; i < M; ++i) {
        reset();
        for (int idx : blocks[i]) {
            if (!ask(idx)) { // answer 'N'
                reps[i].push_back(idx);
            }
        }
    }
    
    // is_dup[i][j] = true if reps[i][j] duplicates an earlier block
    vector<vector<char>> is_dup(M);
    for (int i = 0; i < M; ++i) {
        is_dup[i].assign(reps[i].size(), 0);
    }
    
    // Compare all pairs of blocks (i < j)
    for (int i = 0; i < M; ++i) {
        for (int j = i + 1; j < M; ++j) {
            reset();
            // Load all representatives of block i into memory
            for (int idx : reps[i]) {
                ask(idx); // answers ignored
            }
            // Check representatives of block j that are not yet known duplicates
            for (int k_idx = 0; k_idx < (int)reps[j].size(); ++k_idx) {
                if (is_dup[j][k_idx]) continue;
                if (ask(reps[j][k_idx])) {
                    is_dup[j][k_idx] = 1;
                }
            }
        }
    }
    
    int d = 0;
    for (int i = 0; i < M; ++i) {
        for (int k_idx = 0; k_idx < (int)reps[i].size(); ++k_idx) {
            if (!is_dup[i][k_idx]) ++d;
        }
    }
    
    cout << "! " << d << endl;
    return 0;
}
