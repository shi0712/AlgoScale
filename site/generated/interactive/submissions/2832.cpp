#include <bits/stdc++.h>
using namespace std;

int n, k;

bool ask(int c) {
    cout << "? " << c << endl;
    cout.flush();
    string res;
    if (!(cin >> res)) exit(0);
    if (res == "E") exit(0);
    return res == "Y";
}

void reset() {
    cout << "R" << endl;
    cout.flush();
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n >> k;
    if (!cin) return 0;

    vector<int> global;
    // Process blocks of size k
    for (int start = 1; start <= n; start += k) {
        int end = min(n, start + k - 1);
        // Find distinct elements in this block
        reset();
        vector<int> reps;
        for (int i = start; i <= end; ++i) {
            if (!ask(i)) {
                reps.push_back(i);
            }
        }

        // Check each representative against global set
        for (int rep : reps) {
            bool found = false;
            if (!global.empty()) {
                for (size_t i = 0; i < global.size(); i += k) {
                    reset();
                    size_t chunk_end = min(global.size(), i + k);
                    for (size_t j = i; j < chunk_end; ++j) {
                        ask(global[j]);
                    }
                    if (ask(rep)) {
                        found = true;
                        break;
                    }
                }
            }
            if (!found) {
                global.push_back(rep);
            }
        }
    }

    cout << "! " << global.size() << endl;
    cout.flush();
    return 0;
}
