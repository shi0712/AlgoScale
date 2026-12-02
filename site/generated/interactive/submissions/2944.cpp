#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    deque<int> q;                 // current representatives (one per distinct color)
    int k = 0;                    // number of distinct colors currently on the belt
    vector<vector<int>> groups;   // groups of mineral ids for each color
    vector<int> group_of_item(N + 1, -1);

    for (int x = 1; x <= N; ++x) {
        // Enqueue x
        cout << "+ " << x << endl;
        int c;
        if (!(cin >> c)) return 0;
        if (c == -1) return 0;

        q.push_back(x);           // local simulation: x is now on the belt

        if (k == 0) {
            // first mineral: it creates a new color
            groups.push_back({x});
            group_of_item[x] = 0;
            k = 1;
            continue;
        }

        if (c == k + 1) {
            // x has a new color not seen before
            groups.push_back({x});
            group_of_item[x] = (int)groups.size() - 1;
            k++;
            continue;
        }

        // c == k, so x matches one of the existing representatives
        int prev_count = c;
        vector<int> popped_nonmatch;
        int match_item = -1;

        while (true) {
            int y = q.front();
            q.pop_front();
            cout << "-" << endl;
            int new_count;
            if (!(cin >> new_count)) return 0;
            if (new_count == -1) return 0;

            if (new_count == prev_count) {
                match_item = y;
                break;
            } else {
                popped_nonmatch.push_back(y);
                prev_count = new_count;
            }
        }

        // x joins the group of the matched representative
        int G = group_of_item[match_item];
        group_of_item[x] = G;
        groups[G].push_back(x);

        // Restore the non-matching representatives
        for (int y : popped_nonmatch) {
            q.push_back(y);
            cout << "+ " << y << endl;
            int new_count;
            if (!(cin >> new_count)) return 0;
            if (new_count == -1) return 0;
        }
    }

    // Output the partition
    cout << "! " << k << endl;
    for (const auto &g : groups) {
        cout << g.size();
        for (int id : g) {
            cout << " " << id;
        }
        cout << endl;
    }

    return 0;
}
