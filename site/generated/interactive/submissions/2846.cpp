#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    vector<int> class_of(N + 1, 0);
    deque<int> belt;
    int next_class = 1;

    for (int i = 1; i <= N; ++i) {
        // Add mineral i to the belt
        cout << "+ " << i << endl;
        int d;
        cin >> d;
        if (d == -1) return 0;
        int curr_distinct = d;

        belt.push_back(i);
        int k = (int)belt.size() - 1; // number of old representatives

        for (int iter = 0; iter < k; ++iter) {
            int y = belt.front();
            belt.pop_front();

            cout << "-" << endl;
            cin >> d;
            if (d == -1) return 0;

            if (d == curr_distinct) {
                // y has the same class as i
                class_of[i] = class_of[y];
                curr_distinct = d;
                // y is discarded (not pushed back)
            } else {
                // y has a different class, must keep it
                cout << "+ " << y << endl;
                cin >> d;
                if (d == -1) return 0;
                curr_distinct = d;
                belt.push_back(y);
            }
        }

        if (class_of[i] == 0) {
            class_of[i] = next_class++;
        }
    }

    int K = next_class - 1;
    vector<vector<int>> classes(K + 1);
    for (int i = 1; i <= N; ++i) {
        classes[class_of[i]].push_back(i);
    }

    cout << "! " << K << endl;
    for (int c = 1; c <= K; ++c) {
        cout << classes[c].size();
        for (int id : classes[c]) {
            cout << " " << id;
        }
        cout << endl;
    }

    return 0;
}
